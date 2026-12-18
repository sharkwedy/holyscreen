#include "app/EventSyncClient.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

namespace churchpresenter {

EventSyncClient::EventSyncClient(QObject *parent) : QObject(parent)
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(30000);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        // finish detaches the old reply before aborting; abort may emit finished synchronously.
        finish(false, tr("A sincronização expirou. Confira o endereço e a conexão."));
    });
}

bool EventSyncClient::busy() const { return m_busy; }

bool EventSyncClient::sendEvent(const QUrl &server, const QString &password,
                                const QJsonObject &bundle)
{
    if (m_busy || password.isEmpty() || !server.isValid() || server.host().isEmpty()
        || (server.scheme() != QStringLiteral("http") && server.scheme() != QStringLiteral("https"))
        || !server.userInfo().isEmpty() || !server.query().isEmpty() || !server.fragment().isEmpty()
        || bundle.isEmpty()) {
        emit finished(false, tr("Informe o endereço do HolyScreen e a senha do computador de destino."));
        return false;
    }
    if (QJsonDocument(bundle).toJson(QJsonDocument::Compact).size() > MaximumPayloadBytes) {
        emit finished(false, tr("O culto excede o limite de 8 MiB para sincronização."));
        return false;
    }
    m_server = server;
    auto path = m_server.path();
    while (path.endsWith(QLatin1Char('/'))) path.chop(1);
    m_server.setPath(path);
    m_password = password;
    m_bundle = bundle;
    m_token.clear();
    m_busy = true;
    emit busyChanged();

    QNetworkRequest request(m_server.resolved(QUrl(QStringLiteral("/api/v1/session"))));
    // The user chose this coordinator, not a redirect destination.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(30000);
    const auto payload = QJsonDocument(QJsonObject{{QStringLiteral("password"), m_password}})
                             .toJson(QJsonDocument::Compact);
    m_reply = m_network.post(request, payload);
    m_timeout.start();
    const auto expectedReply = m_reply;
    connect(m_reply, &QNetworkReply::finished, this, [this, expectedReply] {
        if (!expectedReply || m_reply != expectedReply || !m_busy) return;
        const auto reply = expectedReply;
        m_reply = nullptr;
        m_timeout.stop();
        const auto body = reply->readAll();
        const auto networkError = reply->error();
        const auto statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (networkError != QNetworkReply::NoError || statusCode < 200 || statusCode >= 300) {
            finish(false, tr("Não foi possível conectar ao computador de destino. Confira o servidor remoto e a rede local."));
            return;
        }
        QJsonParseError parseError;
        const auto document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            finish(false, tr("O computador de destino retornou uma resposta inválida."));
            return;
        }
        m_token = document.object().value(QStringLiteral("token")).toString();
        m_password.clear();
        if (m_token.isEmpty()) {
            finish(false, tr("Senha incorreta ou servidor remoto indisponível."));
            return;
        }
        sendBundle();
    });
    return true;
}

void EventSyncClient::sendBundle()
{
    auto destination = m_server;
    destination.setPath(QStringLiteral("/api/v1/sync/events"));
    destination.setQuery(QString{});
    QNetworkRequest request(destination);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader(QByteArrayLiteral("Authorization"),
                         QByteArrayLiteral("Bearer ") + m_token.toUtf8());
    request.setTransferTimeout(30000);
    m_reply = m_network.post(request,
        QJsonDocument(m_bundle).toJson(QJsonDocument::Compact));
    m_timeout.start();
    const auto expectedReply = m_reply;
    connect(m_reply, &QNetworkReply::finished, this, [this, expectedReply] {
        if (!expectedReply || m_reply != expectedReply || !m_busy) return;
        const auto reply = expectedReply;
        m_reply = nullptr;
        m_timeout.stop();
        const auto body = reply->readAll();
        const auto networkError = reply->error();
        const auto statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (networkError != QNetworkReply::NoError || statusCode < 200 || statusCode >= 300) {
            finish(false, tr("A transferência falhou. Confira se o destino aceita sincronização de cultos."));
            return;
        }
        QJsonParseError parseError;
        const auto document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            finish(false, tr("O computador de destino retornou uma resposta inválida."));
            return;
        }
        const auto result = document.object();
        finish(result.value(QStringLiteral("accepted")).toBool(),
               result.value(QStringLiteral("message")).toString(
                   tr("O computador de destino não importou o culto.")));
    });
}

void EventSyncClient::finish(bool success, const QString &message)
{
    if (!m_busy) return;
    m_timeout.stop();
    const auto reply = m_reply;
    m_reply = nullptr;
    if (reply) {
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }
    if (!m_token.isEmpty()) {
        auto logoutUrl = m_server;
        logoutUrl.setPath(QStringLiteral("/api/v1/session"));
        logoutUrl.setQuery(QString{});
        QNetworkRequest request(logoutUrl);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setRawHeader(QByteArrayLiteral("Authorization"),
                             QByteArrayLiteral("Bearer ") + m_token.toUtf8());
        const auto logoutReply = m_network.deleteResource(request);
        connect(logoutReply, &QNetworkReply::finished, logoutReply, &QObject::deleteLater);
    }
    m_password.clear();
    m_token.clear();
    m_bundle = {};
    m_busy = false;
    emit busyChanged();
    emit finished(success, message);
}

} // namespace churchpresenter
