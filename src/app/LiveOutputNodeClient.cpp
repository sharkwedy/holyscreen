#include "app/LiveOutputNodeClient.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace churchpresenter {

LiveOutputNodeClient::LiveOutputNodeClient(QObject *parent) : QObject(parent)
{
    m_pollTimer.setInterval(500);
    connect(&m_pollTimer, &QTimer::timeout, this, &LiveOutputNodeClient::poll);
}

bool LiveOutputNodeClient::connected() const { return m_connected; }
QJsonObject LiveOutputNodeClient::snapshot() const { return m_snapshot; }

void LiveOutputNodeClient::configure(const QUrl &server, const QString &password,
                                     bool enabled)
{
    const auto normalized = server.adjusted(QUrl::StripTrailingSlash);
    const bool valid = normalized.isValid() && !normalized.host().isEmpty()
        && normalized.userInfo().isEmpty() && normalized.query().isEmpty()
        && normalized.fragment().isEmpty()
        && (normalized.scheme() == QStringLiteral("http")
            || normalized.scheme() == QStringLiteral("https"));
    const bool shouldEnable = enabled && valid && !password.isEmpty();
    if (m_server == normalized && m_password == password && m_enabled == shouldEnable) return;
    m_pollTimer.stop();
    if (m_reply) m_reply->abort();
    m_reply = nullptr;
    m_server = normalized;
    m_password = password;
    m_token.clear();
    m_enabled = shouldEnable;
    m_snapshot = {};
    setDisconnected();
    if (m_enabled) login();
}

void LiveOutputNodeClient::login()
{
    if (!m_enabled || m_reply) return;
    auto endpoint = m_server;
    endpoint.setPath(QStringLiteral("/api/v1/session"));
    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(5000);
    m_reply = m_network.post(request, QJsonDocument(QJsonObject{
        {QStringLiteral("password"), m_password}}).toJson(QJsonDocument::Compact));
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        const auto reply = m_reply;
        m_reply = nullptr;
        if (!reply) return;
        const auto body = reply->readAll();
        const auto ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        QJsonParseError error;
        const auto doc = QJsonDocument::fromJson(body, &error);
        m_token = ok && error.error == QJsonParseError::NoError && doc.isObject()
            ? doc.object().value(QStringLiteral("token")).toString() : QString{};
        if (m_token.isEmpty()) {
            setDisconnected();
            QTimer::singleShot(3000, this, &LiveOutputNodeClient::login);
            return;
        }
        m_pollTimer.start();
        poll();
    });
}

void LiveOutputNodeClient::poll()
{
    if (!m_enabled || m_token.isEmpty() || m_reply) return;
    auto endpoint = m_server;
    endpoint.setPath(QStringLiteral("/api/v1/state"));
    QNetworkRequest request(endpoint);
    request.setRawHeader(QByteArrayLiteral("Authorization"),
                         QByteArrayLiteral("Bearer ") + m_token.toUtf8());
    request.setTransferTimeout(4000);
    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        const auto reply = m_reply;
        m_reply = nullptr;
        if (!reply) return;
        const auto body = reply->readAll();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (!ok) {
            setDisconnected();
            if (status == 401) {
                m_token.clear();
                m_pollTimer.stop();
                login();
            }
            return;
        }
        QJsonParseError error;
        const auto doc = QJsonDocument::fromJson(body, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) {
            setDisconnected();
            return;
        }
        const bool wasConnected = m_connected;
        m_connected = true;
        m_snapshot = doc.object();
        if (!wasConnected || !m_snapshot.isEmpty()) emit stateChanged();
    });
}

void LiveOutputNodeClient::setDisconnected()
{
    const bool hadState = m_connected || !m_snapshot.isEmpty();
    m_connected = false;
    m_snapshot = {};
    if (hadState) emit stateChanged();
}

} // namespace churchpresenter
