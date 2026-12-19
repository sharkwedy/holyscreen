#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

QT_FORWARD_DECLARE_CLASS(QNetworkReply)

namespace churchpresenter {

//! Authenticated, read-only state client used by a computer acting as an
//! additional output node on the local network.
class LiveOutputNodeClient final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(QJsonObject snapshot READ snapshot NOTIFY stateChanged)
public:
    explicit LiveOutputNodeClient(QObject *parent = nullptr);
    [[nodiscard]] bool connected() const;
    [[nodiscard]] QJsonObject snapshot() const;
    void configure(const QUrl &server, const QString &password, bool enabled);

signals:
    void stateChanged();

private:
    void login();
    void poll();
    void setDisconnected();
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QTimer m_pollTimer;
    QUrl m_server;
    QString m_password;
    QString m_token;
    QJsonObject m_snapshot;
    quint64 m_generation = 0;
    bool m_enabled = false;
    bool m_connected = false;
};

} // namespace churchpresenter
