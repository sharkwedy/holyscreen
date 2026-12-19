#include "app/LiveOutputNodeClient.h"

#include <QHostAddress>
#include <QSharedPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

using churchpresenter::LiveOutputNodeClient;

namespace {
class LoopbackEndpoint : public QTcpServer {
public:
    int logins = 0;
    int polls = 0;
    bool rejectLogin = false;
    bool holdLogin = false;
    bool rejectNextPoll = false;
    QUrl redirect;
    bool redirectLogin = false;
    bool redirectPoll = false;

    explicit LoopbackEndpoint(QObject *parent = nullptr) : QTcpServer(parent)
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (hasPendingConnections()) {
                auto *socket = nextPendingConnection();
                const auto buffer = QSharedPointer<QByteArray>::create();
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
                    buffer->append(socket->readAll());
                    const auto end = buffer->indexOf("\r\n\r\n");
                    if (end < 0) return;
                    qsizetype bodyLength = 0;
                    const auto headers = buffer->left(end).split('\n');
                    for (const auto &header : headers) {
                        if (header.toLower().startsWith("content-length:"))
                            bodyLength = header.mid(15).trimmed().toLongLong();
                    }
                    if (buffer->size() < end + 4 + bodyLength) return;
                    const bool login = buffer->startsWith("POST /api/v1/session ");
                    const bool poll = buffer->startsWith("GET /api/v1/state ");
                    if (login) ++logins;
                    if (poll) ++polls;
                    if (login && holdLogin) return;
                    const bool expired = poll && rejectNextPoll;
                    if (expired) rejectNextPoll = false;
                    const QByteArray response = login
                        ? (rejectLogin ? QByteArrayLiteral("{}") : QByteArrayLiteral("{\"token\":\"fixture-token\"}"))
                        : QByteArrayLiteral("{\"stateRevision\":1}");
                    if (redirect.isValid() && ((login && redirectLogin) || (poll && redirectPoll))) {
                        QUrl location = redirect;
                        location.setPath(login ? QStringLiteral("/api/v1/session") : QStringLiteral("/api/v1/state"));
                        socket->write("HTTP/1.1 307 Temporary Redirect\r\nLocation: " + location.toEncoded()
                            + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                            + QByteArray::number(response.size()) + "\r\n\r\n" + response);
                        socket->disconnectFromHost();
                        return;
                    }
                    socket->write((expired ? QByteArrayLiteral("HTTP/1.1 401 Unauthorized\r\n") : QByteArrayLiteral("HTTP/1.1 200 OK\r\n"))
                        + QByteArrayLiteral("Content-Type: application/json\r\nConnection: close\r\nContent-Length: ")
                        + QByteArray::number(response.size()) + "\r\n\r\n" + response);
                    socket->disconnectFromHost();
                });
            }
        });
    }
    QUrl url() const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1").arg(serverPort()));
    }
};
}

class LiveOutputNodeClientTest : public QObject {
    Q_OBJECT
private slots:
    void neverRedirectLoginOrPoll_data()
    {
        QTest::addColumn<bool>("atLogin");
        QTest::newRow("login") << true;
        QTest::newRow("poll") << false;
    }
    void neverRedirectLoginOrPoll()
    {
        QFETCH(bool, atLogin);
        LoopbackEndpoint expected, unexpected;
        QVERIFY(expected.listen(QHostAddress::LocalHost));
        QVERIFY(unexpected.listen(QHostAddress::LocalHost));
        expected.redirect = unexpected.url();
        expected.redirectLogin = atLogin;
        expected.redirectPoll = !atLogin;
        LiveOutputNodeClient client;
        client.configure(expected.url(), QStringLiteral("synthetic-fixture"), true);
        QTRY_COMPARE(expected.logins, 1);
        if (!atLogin) QTRY_VERIFY(expected.polls > 0);
        QTest::qWait(700);
        QCOMPARE(unexpected.logins + unexpected.polls, 0);
        QVERIFY(!client.connected());
        QVERIFY(client.snapshot().isEmpty());
        client.configure(expected.url(), QStringLiteral("synthetic-fixture"), false);
    }
    void failedOldLoginDoesNotRetryNewCoordinator()
    {
        LoopbackEndpoint oldServer, newServer;
        oldServer.rejectLogin = true;
        QVERIFY(oldServer.listen(QHostAddress::LocalHost));
        QVERIFY(newServer.listen(QHostAddress::LocalHost));
        LiveOutputNodeClient client;
        client.configure(oldServer.url(), QStringLiteral("fixture-a"), true);
        QTRY_COMPARE(oldServer.logins, 1);
        QTest::qWait(200); // wait for the rejected response and its retry timer
        client.configure(newServer.url(), QStringLiteral("fixture-b"), true);
        QTRY_VERIFY(client.connected());
        QCOMPARE(newServer.logins, 1);
        QTest::qWait(3500);
        QVERIFY(client.connected());
        QCOMPARE(oldServer.logins, 1);
        QCOMPARE(newServer.logins, 1);
        QVERIFY(newServer.polls > 1);
    }

    void currentCoordinatorRetriesFailedLogin()
    {
        LoopbackEndpoint server;
        server.rejectLogin = true;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        LiveOutputNodeClient client;
        client.configure(server.url(), QStringLiteral("fixture"), true);
        QTRY_COMPARE(server.logins, 1);
        server.rejectLogin = false;
        QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 5000);
        QCOMPARE(server.logins, 2);
    }

    void expiredSessionRelogsCurrentCoordinator()
    {
        LoopbackEndpoint server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        LiveOutputNodeClient client;
        client.configure(server.url(), QStringLiteral("fixture"), true);
        QTRY_VERIFY(client.connected());
        server.rejectNextPoll = true;
        QTRY_COMPARE(server.logins, 2);
        QTRY_VERIFY(client.connected());
        QCOMPARE(server.logins, 2);
    }

    void switchWhileLoginPending()
    {
        LoopbackEndpoint oldServer, newServer;
        oldServer.holdLogin = true;
        QVERIFY(oldServer.listen(QHostAddress::LocalHost));
        QVERIFY(newServer.listen(QHostAddress::LocalHost));
        LiveOutputNodeClient client;
        client.configure(oldServer.url(), QStringLiteral("fixture-a"), true);
        QTRY_COMPARE(oldServer.logins, 1);
        client.configure(newServer.url(), QStringLiteral("fixture-b"), true);
        QTRY_VERIFY(client.connected());
        QTest::qWait(3500);
        QCOMPARE(oldServer.logins, 1);
        QCOMPARE(newServer.logins, 1);
        QVERIFY(client.connected());
        client.configure(newServer.url(), QStringLiteral("fixture-b"), false);
        QVERIFY(!client.connected());
        QVERIFY(client.snapshot().isEmpty());
        const auto polls = newServer.polls;
        QTest::qWait(650);
        QCOMPARE(newServer.polls, polls);
    }
};
QTEST_GUILESS_MAIN(LiveOutputNodeClientTest)
#include "LiveOutputNodeClientTest.moc"
