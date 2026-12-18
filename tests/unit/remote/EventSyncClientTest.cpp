#include "app/EventSyncClient.h"

#include <QHostAddress>
#include <QSharedPointer>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

namespace churchpresenter {
namespace {
class SyncEndpoint : public QTcpServer {
public:
    bool holdLogin = false;
    bool holdBundle = false;
    int logins = 0;
    int bundles = 0;
    int logouts = 0;
    QUrl redirect;
    int redirectPhase = -1;
    SyncEndpoint()
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (hasPendingConnections()) {
                auto *socket = nextPendingConnection();
                auto buffer = QSharedPointer<QByteArray>::create();
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
                    buffer->append(socket->readAll());
                    auto end = buffer->indexOf("\r\n\r\n");
                    if (end < 0) return;
                    qsizetype length = 0;
                    for (const auto &header : buffer->left(end).split('\n'))
                        if (header.toLower().startsWith("content-length:"))
                            length = header.mid(15).trimmed().toLongLong();
                    if (buffer->size() < end + 4 + length) return;
                    const bool login = buffer->startsWith("POST /api/v1/session ");
                    const bool bundle = buffer->startsWith("POST /api/v1/sync/events ");
                    if (login) ++logins;
                    else if (bundle) ++bundles;
                    else if (buffer->startsWith("DELETE /api/v1/session ")) ++logouts;
                    if ((login && holdLogin) || (bundle && holdBundle)) return;
                    const QByteArray response = login ? QByteArrayLiteral("{\"token\":\"fixture\"}")
                        : QByteArrayLiteral("{\"accepted\":true,\"message\":\"fixture accepted\"}");
                    const int phase = login ? 0 : bundle ? 1 : 2;
                    if (redirectPhase == phase && redirect.isValid()) {
                        QUrl location = redirect;
                        location.setPath(login || !bundle ? QStringLiteral("/api/v1/session") : QStringLiteral("/api/v1/sync/events"));
                        socket->write("HTTP/1.1 307 Temporary Redirect\r\nLocation: " + location.toEncoded()
                            + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                            + QByteArray::number(response.size()) + "\r\n\r\n" + response);
                        socket->disconnectFromHost();
                        return;
                    }
                    socket->write(QByteArrayLiteral("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: ")
                        + QByteArray::number(response.size()) + "\r\n\r\n" + response);
                    socket->disconnectFromHost();
                });
            }
        });
    }
    QUrl url() const { return QUrl(QStringLiteral("http://127.0.0.1:%1").arg(serverPort())); }
};
}

class EventSyncClientTest : public QObject {
    Q_OBJECT
private slots:
    void neverRedirectCredentialsOrBundle_data()
    {
        QTest::addColumn<int>("phase");
        QTest::newRow("login") << 0;
        QTest::newRow("bundle") << 1;
        QTest::newRow("logout") << 2;
    }
    void neverRedirectCredentialsOrBundle()
    {
        QFETCH(int, phase);
        SyncEndpoint expected, unexpected;
        QVERIFY(expected.listen(QHostAddress::LocalHost));
        QVERIFY(unexpected.listen(QHostAddress::LocalHost));
        expected.redirect = unexpected.url();
        expected.redirectPhase = phase;
        EventSyncClient client;
        QSignalSpy finished(&client, &EventSyncClient::finished);
        QVERIFY(client.sendEvent(expected.url(), QStringLiteral("synthetic-fixture"), QJsonObject{{QStringLiteral("fixture"), 1}}));
        QTRY_COMPARE(finished.count(), 1);
        QTest::qWait(300);
        // Both the redirected request and a misleading 307 JSON body are forbidden.
        QCOMPARE(unexpected.logins + unexpected.bundles + unexpected.logouts, 0);
        QCOMPARE(finished.at(0).at(0).toBool(), phase == 2);
        QCOMPARE(expected.bundles, phase == 0 ? 0 : 1);
        QCOMPARE(expected.logouts, phase == 0 ? 0 : 1);
        QVERIFY(!client.busy());
    }
    void timeoutCanRestart_data()
    {
        QTest::addColumn<bool>("atBundle");
        QTest::newRow("login-timeout") << false;
        QTest::newRow("bundle-timeout") << true;
    }
    void timeoutCanRestart()
    {
        QFETCH(bool, atBundle);
        SyncEndpoint oldServer, newServer;
        oldServer.holdLogin = !atBundle;
        oldServer.holdBundle = atBundle;
        QVERIFY(oldServer.listen(QHostAddress::LocalHost));
        QVERIFY(newServer.listen(QHostAddress::LocalHost));
        EventSyncClient client;
        client.m_timeout.setInterval(300);
        QSignalSpy finished(&client, &EventSyncClient::finished);
        const QJsonObject bundle{{QStringLiteral("fixture"), 1}};
        bool restarted = false;
        bool secondStarted = false;
        connect(&client, &EventSyncClient::finished, &client, [&](bool success, const QString &) {
            if (!success && !restarted) {
                restarted = true;
                client.m_timeout.setInterval(2000);
                secondStarted = client.sendEvent(newServer.url(), QStringLiteral("synthetic"), bundle);
            }
        });
        QVERIFY(client.sendEvent(oldServer.url(), QStringLiteral("synthetic"), bundle));
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 2, 4000);
        QVERIFY(secondStarted);
        QVERIFY(!finished.at(0).at(0).toBool());
        qInfo() << "First result:" << finished.at(0).at(0).toBool() << "Retry result:" << finished.at(1).at(0).toBool();
        QVERIFY(finished.at(1).at(0).toBool());
        QVERIFY(finished.at(0).at(1).toString().contains(QStringLiteral("expirou")));
        QCOMPARE(newServer.logins, 1);
        QCOMPARE(newServer.bundles, 1);
        QTRY_COMPARE(newServer.logouts, 1);
        QCOMPARE(oldServer.logins, 1);
        QCOMPARE(oldServer.bundles, int(atBundle));
        if (atBundle) QTRY_COMPARE(oldServer.logouts, 1);
        QVERIFY(!client.busy());
        QTest::qWait(100);
        QCOMPARE(finished.count(), 2);
    }
};
}
QTEST_GUILESS_MAIN(churchpresenter::EventSyncClientTest)
#include "EventSyncClientTest.moc"
