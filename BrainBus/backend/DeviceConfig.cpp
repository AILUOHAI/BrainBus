#include "DeviceConfig.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>

namespace {
// Ключи протокола (device_config.h)
const struct { const char *name; int key; } kConfigKeys[] = {
    { "can_protocol", 1 },
    { "fuel_source",  2 },
    { "features",     3 },
    { "moto_source",  4 },
    { "tank_liters",  7 },
};
}

DeviceConfig::DeviceConfig(DeviceLink *link, QObject *parent)
    : SettingsBlock(link, parent)
{
    setStatusText(tr("Configuration not read yet."), false);
}

DeviceConfig *DeviceConfig::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->deviceConfig());
}

QString DeviceConfig::motoSourceText() const
{
    switch (m_motoSource) {
    case 1:  return QStringLiteral("ABIT");
    case 2:  return QStringLiteral("rusEFI");
    default: return tr("dash");
    }
}

// ── Черновики ─────────────────────────────────────────────────────────────────

void DeviceConfig::setDraftCanProtocol(int value)
{
    if (value == m_draftCanProtocol)
        return;
    m_draftCanProtocol = value;
    emit draftChanged();
}

void DeviceConfig::setDraftFuelSource(int value)
{
    if (value == m_draftFuelSource)
        return;
    m_draftFuelSource = value;
    emit draftChanged();
}

void DeviceConfig::setDraftFeatures(int value)
{
    if (value == m_draftFeatures)
        return;
    m_draftFeatures = value;
    emit draftChanged();
}

void DeviceConfig::setDraftMotoSource(int value)
{
    if (value == m_draftMotoSource)
        return;
    m_draftMotoSource = value;
    emit draftChanged();
}

void DeviceConfig::setDraftTankLiters(int value)
{
    value = qBound(0, value, 5000);
    if (value == m_draftTankLiters)
        return;
    m_draftTankLiters = value;
    emit draftChanged();
}

void DeviceConfig::setFeature(int bit, bool on)
{
    setDraftFeatures(on ? (m_draftFeatures | (1 << bit)) : (m_draftFeatures & ~(1 << bit)));
}

QVariantMap DeviceConfig::featureItem(int bit, const QString &label, const QString &description) const
{
    return QVariantMap{
        { QStringLiteral("bit"), bit },
        { QStringLiteral("label"), label },
        { QStringLiteral("description"), description },
        { QStringLiteral("on"), (m_draftFeatures & (1 << bit)) != 0 },
    };
}

QVariantList DeviceConfig::lamps() const
{
    return {
        featureItem(0, tr("Oil pressure"),        tr("Low oil pressure lamp")),
        featureItem(1, tr("Fuel reserve"),        tr("Lamp: blinks below 10 %, lit below 15 %")),
        featureItem(2, tr("Battery"),             tr("On-board voltage lamp")),
        featureItem(3, tr("Coolant temperature"), tr("Overheat and cold engine lamps")),
    };
}

QVariantMap DeviceConfig::dtcWindow() const
{
    return featureItem(4, tr("DTC error window"), tr("Pop-up window with the error code and text"));
}

void DeviceConfig::send()
{
    QVariantMap values;
    if (canProtocolDirty())
        values.insert(QStringLiteral("can_protocol"), m_draftCanProtocol);
    if (fuelSourceDirty())
        values.insert(QStringLiteral("fuel_source"), m_draftFuelSource);
    if (featuresDirty())
        values.insert(QStringLiteral("features"), m_draftFeatures);
    if (motoSourceDirty())
        values.insert(QStringLiteral("moto_source"), m_draftMotoSource);
    if (tankLitersDirty())
        values.insert(QStringLiteral("tank_liters"), m_draftTankLiters);
    apply(values);
}

void DeviceConfig::runningChanged(bool running)
{
    if (running)
        request();
}

// ── Команды ───────────────────────────────────────────────────────────────────

void DeviceConfig::request()
{
    link()->sendCommand(Protocol::CmdConfigRead);
}

void DeviceConfig::apply(const QVariantMap &values)
{
    QJsonArray params;
    for (const auto &k : kConfigKeys) {
        const QString name = QLatin1String(k.name);
        if (values.contains(name)) {
            params.append(k.key);
            params.append(values.value(name).toInt());
        }
    }

    if (params.isEmpty() || !requireConnection())
        return;
    link()->sendCommand(Protocol::CmdConfigApply, params);
}

void DeviceConfig::save()
{
    if (requireConnection())
        link()->sendCommand(Protocol::CmdConfigSave);
}

void DeviceConfig::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("config"))
        return;

    m_canProtocol = p.value(QStringLiteral("can_protocol")).toInt(m_canProtocol);
    m_fuelSource  = p.value(QStringLiteral("fuel_source")).toInt(m_fuelSource);
    m_features    = p.value(QStringLiteral("features")).toInt(m_features);
    m_motoSource  = p.value(QStringLiteral("moto_source")).toInt(m_motoSource);
    m_tankLiters  = p.value(QStringLiteral("tank_liters")).toInt(m_tankLiters);

    applyReply(p);

    // После ответа панели на экране - то, что реально применено
    m_draftCanProtocol = m_canProtocol;
    m_draftFuelSource  = m_fuelSource;
    m_draftFeatures    = m_features;
    m_draftMotoSource  = m_motoSource;
    m_draftTankLiters  = m_tankLiters;

    emit configChanged();
    emit draftChanged();
}
