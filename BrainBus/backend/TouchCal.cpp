#include "TouchCal.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>
#include <QTimer>

#include <algorithm>

namespace {
constexpr int kPollIdleMs = 1000;    // вкладка открыта, калибровки нет
constexpr int kPollCalMs  = 200;     // идёт калибровка - палец двигается
constexpr int kTouchShowMs = 300;    // касание свежее - показываем точку

double clamp01(double v) { return std::clamp(v, 0.0, 1.0); }
}

TouchCal::TouchCal(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(kPollIdleMs);
    connect(m_pollTimer, &QTimer::timeout, this, &TouchCal::request);
}

TouchCal *TouchCal::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->touchCal());
}

void TouchCal::runningChanged(bool running)
{
    if (running) {
        request();
        m_pollTimer->start();
    } else {
        // Ушли со вкладки во время калибровки - не оставляем экран панели без касаний
        if (m_calibrating && isConnected())
            link()->sendCommand(Protocol::CmdTouchCalCancel);
        m_pollTimer->stop();
        setResetArmed(false);
    }
}

void TouchCal::updatePollRate()
{
    m_pollTimer->setInterval(m_calibrating ? kPollCalMs : kPollIdleMs);
}

QString TouchCal::calText() const
{
    if (!m_valid)
        return QStringLiteral("—");
    return QStringLiteral("X %1..%2, Y %3..%4")
        .arg(m_cal[3]).arg(m_cal[2]).arg(m_cal[0]).arg(m_cal[1]);
}

// Длинная ось картинки (слева направо) = родная y TouchGFX: сырой X от cal[2] до cal[3]
double TouchCal::picX(double rawX) const
{
    const double span = m_cal[3] - m_cal[2];
    return span == 0.0 ? 0.0 : clamp01((rawX - m_cal[2]) / span);
}

// Короткая ось (сверху вниз) = 479 - родная x: сырой Y от cal[1] до cal[0]
double TouchCal::picY(double rawY) const
{
    const double span = m_cal[1] - m_cal[0];
    return span == 0.0 ? 0.0 : clamp01(1.0 - (rawY - m_cal[0]) / span);
}

void TouchCal::request()
{
    if (isConnected())
        link()->sendCommand(Protocol::CmdTouchCalStatus);
}

void TouchCal::start()
{
    if (!requireConnection())
        return;
    setResetArmed(false);
    link()->sendCommand(Protocol::CmdTouchCalStart);
}

void TouchCal::apply()
{
    if (!requireConnection())
        return;
    link()->sendCommand(Protocol::CmdTouchCalApply);
}

void TouchCal::cancel()
{
    if (!requireConnection())
        return;
    link()->sendCommand(Protocol::CmdTouchCalCancel);
}

void TouchCal::resetPressed()
{
    if (!m_resetArmed) {
        setResetArmed(true);      // первое нажатие - только подтверждение
        return;
    }
    setResetArmed(false);
    if (!requireConnection())
        return;
    link()->sendCommand(Protocol::CmdTouchCalDefault);
}

bool TouchCal::requireConnection()
{
    if (isConnected())
        return true;
    setStatus(tr("No connection to the dash."), false);
    return false;
}

void TouchCal::setStatus(const QString &text, bool ok)
{
    m_statusText = text;
    m_lastOk = ok;
    emit statusChanged();
}

void TouchCal::setResetArmed(bool armed)
{
    if (armed == m_resetArmed)
        return;
    m_resetArmed = armed;
    emit resetArmedChanged();
}

void TouchCal::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("touch_cal"))
        return;

    m_valid       = true;
    m_calibrating = p.value(QStringLiteral("cal_mode")).toBool();
    m_custom      = p.value(QStringLiteral("custom")).toBool();
    m_samples     = p.value(QStringLiteral("n")).toInt();

    const QJsonArray cal = p.value(QStringLiteral("cal")).toArray();
    if (cal.size() == 4) {
        for (int i = 0; i < 4; ++i)
            m_cal[i] = cal.at(i).toInt();
    }

    const QJsonArray raw = p.value(QStringLiteral("raw")).toArray();
    const int age = p.value(QStringLiteral("age_ms")).toInt(-1);
    m_touchVisible = raw.size() == 2 && age >= 0 && age < kTouchShowMs;
    if (m_touchVisible) {
        m_touchX = picX(raw.at(0).toDouble());
        m_touchY = picY(raw.at(1).toDouble());
    }

    const QJsonArray mn = p.value(QStringLiteral("min")).toArray();
    const QJsonArray mx = p.value(QStringLiteral("max")).toArray();
    if (mn.size() == 2 && mx.size() == 2) {
        const double x1 = picX(mn.at(0).toDouble()), x2 = picX(mx.at(0).toDouble());
        const double y1 = picY(mn.at(1).toDouble()), y2 = picY(mx.at(1).toDouble());
        m_areaLeft   = std::min(x1, x2);
        m_areaRight  = std::max(x1, x2);
        m_areaTop    = std::min(y1, y2);
        m_areaBottom = std::max(y1, y2);
    }

    updatePollRate();
    emit valuesChanged();

    const QString status = p.value(QStringLiteral("status")).toString();
    if (status == QLatin1String("started")) {
        setStatus(tr("Run the finger along all four edges of the dash screen."), true);
    } else if (status == QLatin1String("saved")) {
        setStatus(m_custom ? tr("Calibration saved in the dash.")
                           : tr("Default calibration restored."), true);
    } else if (status == QLatin1String("cancelled")) {
        setStatus(tr("Calibration cancelled, the old one is kept."), true);
    } else if (status == QLatin1String("error")) {
        const QString msg = p.value(QStringLiteral("message")).toString();
        if (msg.startsWith(QLatin1String("Too few")))
            setStatus(tr("Too few touches - run the finger along all four edges."), false);
        else if (msg.startsWith(QLatin1String("Touched area")))
            setStatus(tr("The touched area is too small - reach all four edges."), false);
        else if (msg.contains(QLatin1String("EEPROM")))
            setStatus(tr("The dash could not write its memory (EEPROM)."), false);
        else
            setStatus(tr("Error: %1").arg(msg), false);
    }
}
