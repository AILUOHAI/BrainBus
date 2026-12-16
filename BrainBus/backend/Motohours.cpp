#include "Motohours.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>
#include <QTimer>

namespace {
constexpr int kPollIntervalMs = 1000;
}

Motohours::Motohours(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_statusText(tr("Engine hours not read yet."))
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &Motohours::request);
}

void Motohours::runningChanged(bool running)
{
    if (running) {
        m_takeDraft = true;       // при открытии вкладки - значение из панели
        request();
        m_pollTimer->start();
    } else {
        m_pollTimer->stop();
        setResetArmed(false);
    }
}

QString Motohours::hoursText(double hours) const
{
    return m_valid ? tr("%1 h").arg(hours, 0, 'f', 1) : QStringLiteral("—");
}

QString Motohours::internalText() const
{
    if (m_valid && !m_loaded)
        return hoursText(m_internalH) + tr("  · EEPROM not read yet");
    return hoursText(m_internalH);
}

QString Motohours::rateText() const
{
    return m_valid ? QStringLiteral("× %1").arg(m_rate, 0, 'f', 2) : QStringLiteral("—");
}

void Motohours::setDraftHours(double hours)
{
    if (qFuzzyCompare(hours + 1.0, m_draftHours + 1.0))
        return;
    m_draftHours = hours;
    emit draftHoursChanged();
}

void Motohours::setResetArmed(bool armed)
{
    if (armed == m_resetArmed)
        return;
    m_resetArmed = armed;
    emit resetArmedChanged();
}

void Motohours::writeDraft(const QString &password)
{
    setResetArmed(false);
    write(password, m_draftHours);
}

void Motohours::resetPressed(const QString &password)
{
    if (!m_resetArmed) {
        setResetArmed(true);      // первое нажатие - только подтверждение
        return;
    }
    setResetArmed(false);
    reset(password);
}

Motohours *Motohours::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->motohours());
}

void Motohours::request()
{
    link()->sendCommand(Protocol::CmdMotohoursRead);
}

void Motohours::write(const QString &password, double hours)
{
    if (!requireConnection())
        return;
    link()->sendCommand(Protocol::CmdMotohoursSet,
                        { password.trimmed().toInt(), qRound(hours * 10.0) });
}

void Motohours::reset(const QString &password)
{
    if (!requireConnection())
        return;
    link()->sendCommand(Protocol::CmdMotohoursReset, { password.trimmed().toInt() });
}

bool Motohours::requireConnection()
{
    if (isConnected())
        return true;
    setStatus(tr("No connection to the dash."), false);
    return false;
}

void Motohours::setStatus(const QString &text, bool ok)
{
    m_statusText = text;
    m_lastOk = ok;
    emit statusChanged();
}

void Motohours::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("motohours"))
        return;

    const bool firstAnswer = !m_valid;

    m_valid       = true;
    m_internalH   = p.value(QStringLiteral("internal_s")).toDouble() / 3600.0;
    m_loaded      = p.value(QStringLiteral("loaded")).toBool(true);
    m_rate        = p.value(QStringLiteral("rate_x100")).toDouble(100.0) / 100.0;
    m_abitEngineH = p.value(QStringLiteral("abit_engine_h")).toDouble();
    m_abitTotalH  = p.value(QStringLiteral("abit_total_h")).toDouble();
    m_displayH    = p.value(QStringLiteral("display_h_x10")).toDouble() / 10.0;
    emit valuesChanged();

    if (m_takeDraft) {
        m_takeDraft = false;
        setDraftHours(qRound(m_internalH * 10.0) / 10.0);
    }

    // Опрос раз в секунду (status "ok") не затирает результат записи/обнуления
    const QString status = p.value(QStringLiteral("status")).toString();
    if (status == QLatin1String("saved")) {
        setStatus(tr("Engine hours written to the dash."), true);
    } else if (status == QLatin1String("reset")) {
        setStatus(tr("Engine hours reset."), true);
    } else if (status == QLatin1String("error")) {
        const QString message = p.value(QStringLiteral("message")).toString();
        setStatus(message.contains(QLatin1String("password"), Qt::CaseInsensitive)
                      ? tr("Wrong password.")
                      : tr("Error: %1").arg(message),
                  false);
    } else if (firstAnswer) {
        setStatus(tr("Engine hours read."), true);
    }
}
