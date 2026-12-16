#include "DashConfig.h"

#include "Backend.h"
#include "Calibration.h"
#include "DeviceConfig.h"
#include "IoConfig.h"

DashConfig::DashConfig(DeviceConfig *config, IoConfig *io, Calibration *calibration, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_io(io)
    , m_calibration(calibration)
{
    connect(m_config, &DeviceConfig::draftChanged,  this, &DashConfig::changed);
    connect(m_config, &DeviceConfig::configChanged, this, &DashConfig::changed);
    connect(m_config, &SettingsBlock::statusChanged, this, &DashConfig::changed);
    connect(m_io, &IoConfig::draftChanged,  this, &DashConfig::changed);
    connect(m_io, &IoConfig::configChanged, this, &DashConfig::changed);
    connect(m_io, &SettingsBlock::statusChanged, this, &DashConfig::changed);
}

DashConfig *DashConfig::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->dashConfig());
}

void DashConfig::setActive(bool on)
{
    if (m_active == on)
        return;
    m_active = on;
    // сервисы читают панель, пока вкладка открыта и есть связь (LinkService::active)
    m_config->setActive(on);
    m_io->setActive(on);
    m_calibration->setActive(on);
    emit activeChanged();
}

bool DashConfig::dirty() const
{
    return m_config->canProtocolDirty() || m_config->fuelSourceDirty()
        || m_config->featuresDirty() || m_config->motoSourceDirty() || m_config->tankLitersDirty() || m_io->dirty();
}

int DashConfig::state() const
{
    if (!m_config->valid())
        return 0;
    if (dirty())
        return 1;
    const bool saved = m_config->saved() && (!m_io->valid() || m_io->saved());
    return saved ? 3 : 2;
}

QString DashConfig::stateText() const
{
    switch (state()) {
    case 0:  return tr("Not read");
    case 1:  return tr("Changed, not sent");
    case 2:  return tr("Sent, not saved");
    default: return tr("Saved in the dash");
    }
}

QString DashConfig::statusText() const
{
    // ошибка - важнее, иначе последнее сообщение конфигурации
    if (!m_io->lastOk() && !m_io->statusText().isEmpty())
        return m_io->statusText();
    return m_config->statusText();
}

bool DashConfig::lastOk() const
{
    // ещё не читали - это состояние («не прочитано»), а не ошибка
    if (!m_config->valid() && !m_io->valid())
        return true;
    return m_config->lastOk() && (m_io->lastOk() || m_io->statusText().isEmpty());
}

void DashConfig::readAll()
{
    m_config->request();
    m_io->request();
    m_calibration->fuel()->request();
    m_calibration->oil()->request();
}

void DashConfig::sendAll()
{
    if (m_config->canProtocolDirty() || m_config->fuelSourceDirty()
        || m_config->featuresDirty() || m_config->motoSourceDirty() || m_config->tankLitersDirty())
        m_config->send();
    if (m_io->valid() && m_io->dirty())
        m_io->send();
}

void DashConfig::saveAll()
{
    // сначала отправить несохранённое, потом записать в EEPROM
    sendAll();
    if (m_config->valid())
        m_config->save();
    if (m_io->valid())
        m_io->save();
    m_calibration->fuel()->save();
    m_calibration->oil()->save();
}
