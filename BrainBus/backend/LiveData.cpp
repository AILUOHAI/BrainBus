#include "LiveData.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QTimer>

namespace {
constexpr int kPollIntervalMs = 100;
constexpr int kHistoryStepMs = 100;    // как опрос панели - график плавнее
constexpr int kHistorySeconds = 60;
constexpr int kHistorySamples = kHistorySeconds * 1000 / kHistoryStepMs;

// Каналы вкладки "Параметры": ключ (подпись), свойство, единица, знаков, шкала, цвет
struct Channel {
    const char *key;
    const char *prop;
    const char *unit;     // переводится в channels()
    int decimals;
    double max;
    const char *color;
};

const Channel kChannels[] = {
    { "RPM",       "rpm",      QT_TRANSLATE_NOOP("LiveData", "rpm"), 0, 8000, "#35DCC7" },
    { "MAP",       "map",      QT_TRANSLATE_NOOP("LiveData", "kPa"), 0, 300,  "#5AA9FF" },
    { "TPS",       "tps",      "%",                                  1, 100,  "#F7B955" },
    { "AFR",       "afr",      "",                                   1, 25,   "#C678DD" },
    { "CLT",       "clt",      "°C",                                 0, 150,  "#FF6B6B" },
    { "IAT",       "iat",      "°C",                                 0, 100,  "#7ED957" },
    { "Oil Press", "oilPress", QT_TRANSLATE_NOOP("LiveData", "bar"), 1, 10,   "#FF8C42" },
    { "Batt Volt", "battVolt", QT_TRANSLATE_NOOP("LiveData", "V"),   1, 18,   "#E6E66B" },
};
}

LiveData::LiveData(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this,
            [this]() { this->link()->sendCommand(Protocol::CmdLiveData); });
    connect(link, &DeviceLink::stateChanged, this, &LiveData::updatePolling);

    m_chartsVisible.insert(QStringLiteral("RPM"));

    m_historyTimer = new QTimer(this);
    m_historyTimer->setInterval(kHistoryStepMs);
    connect(m_historyTimer, &QTimer::timeout, this, &LiveData::sampleHistory);
    m_historyTimer->start();
}

// ── Каналы и история ──────────────────────────────────────────────────────────

int LiveData::historyStepMs() const  { return kHistoryStepMs; }
int LiveData::historySeconds() const { return kHistorySeconds; }

QVariantList LiveData::channels() const
{
    QVariantList list;
    for (const Channel &c : kChannels) {
        const QString key = QString::fromUtf8(c.key);
        list.append(QVariantMap{
            { QStringLiteral("key"), key },
            { QStringLiteral("prop"), QString::fromUtf8(c.prop) },
            { QStringLiteral("unit"), tr(c.unit) },
            { QStringLiteral("decimals"), c.decimals },
            { QStringLiteral("max"), c.max },
            { QStringLiteral("color"), QString::fromUtf8(c.color) },
            { QStringLiteral("chart"), m_chartsVisible.contains(key) },
        });
    }
    return list;
}

void LiveData::setChartVisible(const QString &key, bool visible)
{
    if (m_chartsVisible.contains(key) == visible)
        return;
    if (visible)
        m_chartsVisible.insert(key);
    else
        m_chartsVisible.remove(key);
    emit channelsChanged();
}

double LiveData::channelValue(const QString &prop) const
{
    return property(prop.toUtf8().constData()).toDouble();
}

void LiveData::sampleHistory()
{
    for (const Channel &c : kChannels) {
        QVector<double> &samples = m_history[QString::fromUtf8(c.key)];
        samples.append(channelValue(QString::fromUtf8(c.prop)));
        if (samples.size() > kHistorySamples)
            samples.remove(0, samples.size() - kHistorySamples);
    }
    emit historyChanged();
}

QVariantMap LiveData::history() const
{
    QVariantMap map;
    for (auto it = m_history.cbegin(); it != m_history.cend(); ++it) {
        QVariantList values;
        values.reserve(it.value().size());
        for (double v : it.value())
            values.append(v);
        map.insert(it.key(), values);
    }
    return map;
}

LiveData *LiveData::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->liveData());
}

void LiveData::setPollingEnabled(bool enabled)
{
    if (m_pollingEnabled == enabled)
        return;
    m_pollingEnabled = enabled;
    emit pollingEnabledChanged();
    updatePolling();
}

void LiveData::updatePolling()
{
    if (m_pollingEnabled && isConnected())
        m_pollTimer->start();
    else
        m_pollTimer->stop();
}

void LiveData::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("update"))
        return;

    bool changed = false;

    // Значения ×100
    const struct { const char *key; double *field; } scaled[] = {
        { "rpm",          &m_rpm },
        { "map",          &m_map },
        { "tps",          &m_tps },
        { "afr",          &m_afr },
        { "IgnTiming",    &m_ignTiming },
        { "speed",        &m_speed },
        { "clt",          &m_clt },
        { "iat",          &m_iat },
        { "oilTemp",      &m_oilTemp },
        { "oilPress",     &m_oilPress },
        { "oilLevel",     &m_oilLevel },
        { "fuelLevelraw", &m_fuelLevelRaw },
        { "fuelLevel",    &m_fuelLevel },
        { "battVolt",     &m_battVolt },
        { "fueluseds",    &m_fuelUsed },
    };
    for (const auto &item : scaled) {
        const QString key = QLatin1String(item.key);
        if (!p.contains(key))
            continue;
        const double value = p.value(key).toDouble() / 100.0;
        if (!qFuzzyCompare(*item.field + 1.0, value + 1.0)) {
            *item.field = value;
            changed = true;
        }
    }

    // Без масштаба
    const struct { const char *key; int *field; } counters[] = {
        { "pps",     &m_pps },
        { "knockCt", &m_knockCount },
    };
    for (const auto &item : counters) {
        const QString key = QLatin1String(item.key);
        if (!p.contains(key))
            continue;
        const int value = p.value(key).toInt();
        if (*item.field != value) {
            *item.field = value;
            changed = true;
        }
    }

    if (p.contains(QStringLiteral("canLink"))) {
        const bool link = p.value(QStringLiteral("canLink")).toInt() != 0;
        if (m_canLink != link) {
            m_canLink = link;
            changed = true;
        }
    }

    // Ошибки нет - прошивка не присылает полей
    const QString code = p.value(QStringLiteral("errCode")).toString();
    const QString text = p.value(QStringLiteral("errText")).toString();
    if (code != m_errCode || text != m_errText) {
        m_errCode = code;
        m_errText = text;
        changed = true;
    }

    if (changed)
        emit valuesChanged();
}
