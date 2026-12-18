#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

QT_FORWARD_DECLARE_CLASS(QNetworkReply)

namespace churchpresenter {

class EventSyncClient final : public QObject {
    Q_OBJECT
    static constexpr qsizetype MaximumPayloadBytes = 8 * 1024 * 1024;
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit EventSyncClient(QObject *parent = nullptr);
    [[nodiscard]] bool busy() const;
    Q_INVOKABLE bool sendEvent(const QUrl &server, const QString &password,
                               const QJsonObject &bundle);

signals:
    void busyChanged();
    void finished(bool success, const QString &message);

private:
    friend class EventSyncClientTest; // deterministic timeout regression
    void sendBundle();
    void finish(bool success, const QString &message);
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QTimer m_timeout;
    QUrl m_server;
    QString m_password;
    QString m_token;
    QJsonObject m_bundle;
    bool m_busy = false;
};

} // namespace churchpresenter
