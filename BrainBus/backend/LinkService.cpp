#include "LinkService.h"

#include "DeviceLink.h"

LinkService::LinkService(DeviceLink *link, QObject *parent)
    : QObject(parent)
    , m_link(link)
{
    connect(m_link, &DeviceLink::messageReceived, this,
            [this](const QString &type, const QJsonObject &payload) { handleMessage(type, payload); });
    connect(m_link, &DeviceLink::stateChanged, this, &LinkService::updateRunning);
}

void LinkService::setActive(bool active)
{
    if (active == m_active)
        return;
    m_active = active;
    emit activeChanged();
    updateRunning();
}

void LinkService::updateRunning()
{
    const bool running = m_active && isConnected();
    if (running == m_running)
        return;
    m_running = running;
    runningChanged(running);
}

bool LinkService::isConnected() const
{
    return m_link->connected();
}

// ── SettingsBlock ─────────────────────────────────────────────────────────────

void SettingsBlock::applyReply(const QJsonObject &payload)
{
    const QString status = payload.value(QStringLiteral("status")).toString();

    // Панель всегда присылает применённые значения, в том числе при ошибке
    m_valid  = true;
    m_saved  = payload.value(QStringLiteral("saved")).toBool(m_saved);
    m_lastOk = (status != QLatin1String("error"));

    if (status == QLatin1String("applied"))
        m_statusText = tr("Applied in the dash. Press “Save” to write it to EEPROM.");
    else if (status == QLatin1String("saved"))
        m_statusText = tr("Saved to the dash EEPROM.");
    else if (status == QLatin1String("error"))
        m_statusText = tr("Error: %1").arg(payload.value(QStringLiteral("message")).toString());
    else
        m_statusText = m_saved ? tr("Settings read.") : tr("Read. There are unsaved changes.");

    emit statusChanged();
}

bool SettingsBlock::requireConnection()
{
    if (isConnected())
        return true;
    setStatusText(tr("No connection to the dash."), false);
    return false;
}

void SettingsBlock::setStatusText(const QString &text, bool ok)
{
    m_statusText = text;
    m_lastOk = ok;
    emit statusChanged();
}
