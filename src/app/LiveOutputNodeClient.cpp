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
    ++m_generation;
    m_pollTimer.stop();
    // abort() may emit finished synchronously. Detach before cancelling so
    // the old reply cannot schedule work for the new coordinator.
    auto *previous = m_reply.data();
    m_reply = nullptr;
    if (previous) {
        disconnect(previous, nullptr, this, nullptr);
        previous->abort();
        previous->deleteLater();
    }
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
    if (!m_enabled || !m_token.isEmpty() || m_reply) return;
    auto endpoint = m_server;
    endpoint.setPath(QStringLiteral("/api/v1/session"));
    QNetworkRequest request(endpoint);
    // Never forward credentials or state requests to a different URL.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(5000);
    m_reply = m_network.post(request, QJsonDocument(QJsonObject{
        {QStringLiteral("password"), m_password}}).toJson(QJsonDocument::Compact));
    const QPointer<QNetworkReply> tracked = m_reply;
    const auto generation = m_generation;
    connect(tracked.data(), &QNetworkReply::finished, this, [this, tracked, generation] {
        auto *reply = tracked.data();
        if (!reply) return;
        if (generation != m_generation || m_reply != reply) {
            reply->deleteLater();
            return;
        }
        m_reply = nullptr;
        const auto body = reply->readAll();
        const auto statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto ok = reply->error() == QNetworkReply::NoError && statusCode >= 200 && statusCode < 300;
        reply->deleteLater();
        QJsonParseError error;
        const auto doc = QJsonDocument::fromJson(body, &error);
        m_token = ok && error.error == QJsonParseError::NoError && doc.isObject()
            ? doc.object().value(QStringLiteral("token")).toString() : QString{};
        if (m_token.isEmpty()) {
            setDisconnected();
            QTimer::singleShot(3000, this, [this, generation] {
                if (generation == m_generation) login();
            });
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
    // Never forward credentials or state requests to a different URL.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setRawHeader(QByteArrayLiteral("Authorization"),
                         QByteArrayLiteral("Bearer ") + m_token.toUtf8());
    request.setTransferTimeout(4000);
    m_reply = m_network.get(request);
    const QPointer<QNetworkReply> tracked = m_reply;
    const auto generation = m_generation;
    connect(tracked.data(), &QNetworkReply::finished, this, [this, tracked, generation] {
        auto *reply = tracked.data();
        if (!reply) return;
        if (generation != m_generation || m_reply != reply) {
            reply->deleteLater();
            return;
        }
        m_reply = nullptr;
        const auto body = reply->readAll();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto ok = reply->error() == QNetworkReply::NoError && status >= 200 && status < 300;
        reply->deleteLater();
        if (!ok) {
            setDisconnected();
            if (generation != m_generation) return;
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
