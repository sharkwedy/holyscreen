#include "app/contexts/EventContext.h"

#include "app/ApplicationController.h"

#include <QUrl>

namespace churchpresenter {

EventContext::EventContext(ApplicationController &controller, QObject *parent)
    : QObject(parent), m_controller(controller)
{
    connect(&controller, &ApplicationController::eventsChanged,
            this, &EventContext::eventsChanged);
    connect(&controller, &ApplicationController::currentEventChanged,
            this, &EventContext::currentEventChanged);
    connect(&controller, &ApplicationController::eventItemsChanged,
            this, &EventContext::eventItemsChanged);
    connect(&controller, &ApplicationController::historyChanged,
            this, &EventContext::historyChanged);
    connect(&m_syncClient, &EventSyncClient::busyChanged, this, &EventContext::syncChanged);
    connect(&m_syncClient, &EventSyncClient::finished, this,
            [this](bool success, const QString &message) {
        m_syncSucceeded = success;
        m_syncStatus = success ? tr("Sincronização concluída: %1").arg(message) : message;
        emit syncChanged();
    });
}

QVariantList EventContext::events() const { return m_controller.events(); }
QString EventContext::currentEventId() const { return m_controller.currentEventId(); }
QVariantList EventContext::eventItems() const { return m_controller.eventItems(); }
qint64 EventContext::eventDurationMs() const { return m_controller.eventDurationMs(); }
QVariantList EventContext::history() const { return m_controller.history(); }
QVariantMap EventContext::historyReport() const { return m_controller.historyReport(); }
bool EventContext::syncInProgress() const { return m_syncClient.busy(); }
QString EventContext::syncStatus() const { return m_syncStatus; }
bool EventContext::syncSucceeded() const { return m_syncSucceeded; }
QString EventContext::createEvent(const QString &title, const QString &scheduledAt) { return m_controller.createEvent(title, scheduledAt); }
void EventContext::selectEvent(const QString &id) { m_controller.selectEvent(id); }
void EventContext::deleteEvent(const QString &id) { m_controller.deleteEvent(id); }
void EventContext::addEventItem(const QString &type, const QString &referenceId,
                                const QString &title, qint64 durationMs)
{
    m_controller.addEventItem(type, referenceId, title, durationMs);
}
void EventContext::removeEventItem(const QString &id) { m_controller.removeEventItem(id); }
void EventContext::moveEventItem(const QString &id, int newIndex) { m_controller.moveEventItem(id, newIndex); }
void EventContext::executeEventItem(const QString &id) { m_controller.executeEventItem(id); }
void EventContext::clearHistory() { m_controller.clearHistory(); }
bool EventContext::syncCurrentEventTo(const QString &serverUrl, const QString &password)
{
    const auto bundle = m_controller.exportEventSyncBundle(m_controller.currentEventId());
    if (bundle.isEmpty()) {
        m_syncStatus = tr("Selecione um culto antes de sincronizar.");
        m_syncSucceeded = false;
        emit syncChanged();
        return false;
    }
    m_syncStatus.clear();
    m_syncSucceeded = false;
    emit syncChanged();
    return m_syncClient.sendEvent(QUrl(serverUrl.trimmed()), password, bundle);
}

} // namespace churchpresenter
