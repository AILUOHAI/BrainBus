#include "Fuel.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>
#include <QTimer>

namespace {
constexpr int kPollIntervalMs = 1000;
}

Fuel::Fuel(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &Fuel::poll);
}

Fuel *Fuel::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->fuel());
}

void Fuel::runningChanged(bool running)
{
    if (running) {
        poll();
        m_pollTimer->start();
    } else {
        m_pollTimer->stop();
    }
}

void Fuel::poll()
{
    link()->sendCommand(Protocol::CmdFuelInfo);
}

void Fuel::resetTrip()
{
    if (!isConnected()) {
        m_statusText = tr("No connection to the dash.");
        emit changed();
        return;
    }
    link()->sendCommand(Protocol::CmdFuelTripReset);
}

void Fuel::setGrade(int grade)
{
    if (!isConnected()) {
        m_statusText = tr("No connection to the dash.");
        emit changed();
        return;
    }
    m_grade = grade;   // кнопка подсвечивается сразу, ответ панели подтвердит
    emit changed();
    link()->sendCommand(Protocol::CmdFuelGrade, QJsonArray{ grade });
}

void Fuel::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("fuel_info"))
        return;

    const QString status = p.value(QStringLiteral("status")).toString();
    if (status == QLatin1String("reset"))
        m_statusText = tr("Trip reset");
    else if (status == QLatin1String("applied"))
        m_statusText = tr("Fuel grade saved in the dash");
    else if (status == QLatin1String("error"))
        m_statusText = tr("The dash did not accept the value");

    m_available = true;
    m_source  = p.value(QStringLiteral("source")).toInt();
    m_levelOk = p.value(QStringLiteral("level_ok")).toBool();
    m_liters  = p.value(QStringLiteral("liters")).toDouble();
    m_tank    = p.value(QStringLiteral("tank_l")).toDouble();
    m_percent = p.value(QStringLiteral("percent")).toDouble();
    m_grade   = p.value(QStringLiteral("grade")).toInt(m_grade);

    const QJsonObject t = p.value(QStringLiteral("trip")).toObject();
    m_used     = t.value(QStringLiteral("used_l")).toDouble();
    m_dist     = t.value(QStringLiteral("dist_km")).toDouble();
    m_timeS    = t.value(QStringLiteral("time_s")).toInteger();
    m_l100     = t.value(QStringLiteral("l100")).toDouble(-1);
    m_l100Now  = t.value(QStringLiteral("l100_recent")).toDouble(-1);
    m_lhNow    = t.value(QStringLiteral("lh_now")).toDouble(-1);
    m_lhRecent = t.value(QStringLiteral("lh_recent")).toDouble(-1);
    m_lhAvg    = t.value(QStringLiteral("lh_avg")).toDouble(-1);
    m_rangeKm  = t.value(QStringLiteral("range_km")).toDouble(-1);
    m_rangeH   = t.value(QStringLiteral("range_h")).toDouble(-1);

    const QJsonObject d = p.value(QStringLiteral("dut")).toObject();
    m_dutProto   = d.value(QStringLiteral("proto")).toInt();
    m_dutAddr    = d.value(QStringLiteral("addr")).toInt();
    m_dutLink    = d.value(QStringLiteral("link")).toBool();
    m_dutLost    = d.value(QStringLiteral("lost")).toBool();
    m_dutHasTemp = d.contains(QStringLiteral("temp"));
    m_dutTemp    = d.value(QStringLiteral("temp")).toInt();
    m_dutBatt    = d.value(QStringLiteral("batt")).toInt();
    m_dutAgeMs   = d.value(QStringLiteral("age_ms")).toInteger(-1);

    emit changed();
}

// ── Тексты ────────────────────────────────────────────────────────────────────

QString Fuel::num1(double v, const QString &unit)
{
    if (v < 0)
        return QStringLiteral("—");
    return QStringLiteral("%1 %2").arg(QString::number(v, 'f', 1), unit);
}

QString Fuel::litersText() const
{
    return m_levelOk ? num1(m_liters, tr("L")) : QStringLiteral("—");
}

QString Fuel::rangeText() const
{
    if (m_rangeKm >= 0 && m_rangeH >= 0)
        return tr("≈ %1 km · %2 h").arg(qRound(m_rangeKm)).arg(QString::number(m_rangeH, 'f', 1));
    if (m_rangeKm >= 0)
        return tr("≈ %1 km").arg(qRound(m_rangeKm));
    if (m_rangeH >= 0)
        return tr("≈ %1 h").arg(QString::number(m_rangeH, 'f', 1));
    return tr("not enough data yet");
}

QString Fuel::usedText() const { return num1(m_used, tr("L")); }
QString Fuel::distText() const { return num1(m_dist, tr("km")); }

QString Fuel::timeText() const
{
    return QStringLiteral("%1:%2").arg(m_timeS / 3600).arg((m_timeS / 60) % 60, 2, 10, QLatin1Char('0'));
}

QString Fuel::l100Text() const    { return num1(m_l100, tr("L/100 km")); }
QString Fuel::l100NowText() const { return num1(m_l100Now, tr("L/100 km")); }
QString Fuel::lhAvgText() const   { return num1(m_lhAvg, tr("L/h")); }

QString Fuel::lhText() const
{
    return num1(m_lhNow > 0 ? m_lhNow : m_lhRecent, tr("L/h"));
}

QString Fuel::dutLinkText() const
{
    if (m_dutProto == 0)
        return tr("receiver not found");
    if (m_dutLost)
        return tr("sensor lost by the receiver");
    return m_dutLink ? tr("online") : tr("no answer");
}

QString Fuel::dutProtoText() const
{
    if (m_dutProto == 0)
        return QStringLiteral("—");
    return tr("%1, address %2").arg(m_dutProto == 1 ? QStringLiteral("Modbus") : QStringLiteral("LLS"))
                               .arg(m_dutAddr);
}

QString Fuel::dutTempText() const
{
    if (!m_dutHasTemp || !m_dutLink)
        return QStringLiteral("—");
    return QStringLiteral("%1%2 °C").arg(m_dutTemp > 0 ? QStringLiteral("+") : QString()).arg(m_dutTemp);
}

QString Fuel::dutBattText() const
{
    switch (m_dutBatt) {
    case 1:  return tr("normal");
    case 2:  return tr("replace (about 6 months left)");
    default: return tr("no data");
    }
}

QString Fuel::dutAgeText() const
{
    if (m_dutAgeMs < 0)
        return QStringLiteral("—");
    return tr("%1 s ago").arg(m_dutAgeMs / 1000);
}

QVariantList Fuel::gradeOptions() const
{
    return {
        QVariantMap{ { QStringLiteral("text"), tr("Auto") }, { QStringLiteral("value"), 0 } },
        QVariantMap{ { QStringLiteral("text"), QStringLiteral("92") },  { QStringLiteral("value"), 1 } },
        QVariantMap{ { QStringLiteral("text"), QStringLiteral("95") },  { QStringLiteral("value"), 2 } },
        QVariantMap{ { QStringLiteral("text"), QStringLiteral("98") },  { QStringLiteral("value"), 3 } },
        QVariantMap{ { QStringLiteral("text"), QStringLiteral("100") }, { QStringLiteral("value"), 4 } },
    };
}
