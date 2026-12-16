#include "Gps.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QTimer>

#include <algorithm>
#include <iterator>
#include <cmath>

namespace {
constexpr qint64 kBusyGraceMs = 3000;
constexpr int kPollIntervalMs = 500;
const int kBauds[] = { 9600, 19200, 38400, 57600, 115200 };
const int kPeriods[] = { 1000, 500, 200, 100 };

qulonglong toULongLong(const QJsonValue &v)
{
    return v.toVariant().toULongLong();
}
}

Gps::Gps(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_statusText(tr("GPS status is not read yet."))
    , m_pollTimer(new QTimer(this))
{
    m_imuReference = QSettings().value(QStringLiteral("gps/imuZero")).toList();
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &Gps::poll);

    connect(link, &DeviceLink::stateChanged, this, [this, link]() {
        writeLog(QStringLiteral("link"),
                 {{QStringLiteral("state"), link->state()},
                  {QStringLiteral("detail"), link->statusText()}}, link->state());
    });

    // Выбор пользователя берём из панели после операций
    connect(this, &Gps::statusRead, this, &Gps::takeSelectionFromDevice);
    connect(this, &Gps::scanFinished, this, &Gps::takeSelectionFromDevice);
    connect(this, &Gps::configFinished, this, &Gps::takeSelectionFromDevice);
}

// ── Для вкладки ───────────────────────────────────────────────────────────────

bool Gps::antennaFault() const
{
    return m_antenna == QLatin1String("OPEN") || m_antenna == QLatin1String("SHORT");
}

QString Gps::antennaText() const
{
    if (m_antenna == QLatin1String("OK"))
        return tr("OK");
    if (m_antenna == QLatin1String("OPEN"))
        return tr("OPEN  •  open circuit");
    if (m_antenna == QLatin1String("SHORT"))
        return tr("SHORT  •  short circuit");
    return QStringLiteral("—");
}

QString Gps::fixText() const
{
    if (m_ubx)
        return fixTypeText();
    return m_fixValid ? tr("VALID  •  Q%1").arg(m_fixQuality) : tr("NO FIX");
}

QString Gps::rateTextFor(int periodMs)
{
    if (periodMs <= 0)
        return tr("Unknown");
    if (1000 % periodMs == 0)
        return tr("%1 Hz").arg(1000 / periodMs);
    return tr("%1 ms").arg(periodMs);
}

// Период измеряет панель по приходу NMEA (~4 с после смены UART)
QString Gps::periodText() const
{
    if (m_periodMs > 0)
        return tr("%1 ms").arg(m_periodMs);
    return m_uartFound ? tr("Measuring...") : tr("Unknown");
}

QString Gps::rateText() const
{
    if (m_periodMs > 0)
        return rateTextFor(m_periodMs);
    return m_uartFound ? tr("Measuring...") : tr("Unknown");
}

QVariantList Gps::baudOptions() const
{
    QVariantList list;
    for (int baud : kBauds)
        list.append(QVariantMap{ { QStringLiteral("text"), QString::number(baud) },
                                 { QStringLiteral("value"), baud } });
    return list;
}

QVariantList Gps::rateOptions() const
{
    QVariantList list;
    for (int period : kPeriods)
        list.append(QVariantMap{ { QStringLiteral("text"), rateTextFor(period) },
                                 { QStringLiteral("value"), period } });
    return list;
}

void Gps::setSelectedBaud(int baud)
{
    if (baud == m_selectedBaud)
        return;
    m_selectedBaud = baud;
    emit selectionChanged();
}

void Gps::setSelectedPeriodMs(int periodMs)
{
    if (periodMs == m_selectedPeriodMs)
        return;
    m_selectedPeriodMs = periodMs;
    emit selectionChanged();
}

void Gps::takeSelectionFromDevice()
{
    if (m_uartFound && m_uartBaud > 0)
        setSelectedBaud(m_uartBaud);
    if (m_periodMs > 0)
        setSelectedPeriodMs(m_periodMs);
}

void Gps::runningChanged(bool running)
{
    if (running) {
        m_syncPending = true;     // при открытии вкладки - выбор из панели
        poll();
        m_pollTimer->start();
    } else {
        m_pollTimer->stop();
    }
}

void Gps::applySelected()
{
    apply(m_selectedBaud, m_selectedPeriodMs, true);
}

Gps *Gps::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->gps());
}

// ── Команды ───────────────────────────────────────────────────────────────────

bool Gps::requireConnection()
{
    if (isConnected())
        return true;
    setOperation(tr("No connection to the dash."), false);
    return false;
}

void Gps::setOperation(const QString &text, bool ok)
{
    m_statusText = text;
    m_lastOperationOk = ok;
    emit statusChanged();
}

void Gps::requestStatus()
{
    if (!requireConnection())
        return;
    m_userStatusRequest = true;
    setOperation(tr("Requesting GPS status..."), false);
    link()->sendCommand(Protocol::CmdGpsStatus);
}

void Gps::poll()
{
    link()->sendCommand(Protocol::CmdGpsStatus);
    // Подробности UBX: старая прошивка команду 74 не знает и молчит - тогда ubx = false
    link()->sendCommand(Protocol::CmdGpsInfo);
}

void Gps::applySettings(int systems, int dynModel)
{
    if (!requireConnection())
        return;
    m_settingsBusy = true;
    m_settingsOk = true;
    m_settingsSince.start();
    m_settingsText = tr("Saving and configuring the receiver...");
    emit infoChanged();
    link()->sendCommand(Protocol::CmdGpsSettings, { systems, dynModel });
}

QVariantList Gps::systemsOptions() const
{
    // Частота - сколько модуль держит с этими системами (MAX-M10S data sheet)
    return {
        QVariantMap{ { QStringLiteral("text"), tr("GPS + Galileo, 10 Hz") },             { QStringLiteral("value"), 0 } },
        QVariantMap{ { QStringLiteral("text"), tr("GPS + Galileo + GLONASS, 5 Hz") },    { QStringLiteral("value"), 1 } },
        QVariantMap{ { QStringLiteral("text"), tr("GPS + Galileo + BeiDou, 8 Hz") },     { QStringLiteral("value"), 2 } },
        QVariantMap{ { QStringLiteral("text"), tr("All four systems, 4 Hz") },           { QStringLiteral("value"), 3 } },
    };
}

QVariantList Gps::dynModelOptions() const
{
    return {
        QVariantMap{ { QStringLiteral("text"), tr("Automotive") }, { QStringLiteral("value"), 0 } },
        QVariantMap{ { QStringLiteral("text"), tr("Sea") },        { QStringLiteral("value"), 1 } },
        QVariantMap{ { QStringLiteral("text"), tr("Portable") },   { QStringLiteral("value"), 2 } },
    };
}

void Gps::scan()
{
    if (!requireConnection())
        return;
    m_scanBusy = true;
    m_configBusy = false;
    m_uartFound = false;
    m_busySince.start();
    setOperation(tr("Scanning GPS UART baud rates..."), false);
    link()->sendCommand(Protocol::CmdGpsScan);
}

void Gps::apply(int baud, int periodMs, bool save)
{
    if (std::find(std::begin(kBauds), std::end(kBauds), baud) == std::end(kBauds)
        || std::find(std::begin(kPeriods), std::end(kPeriods), periodMs) == std::end(kPeriods)) {
        setOperation(tr("Invalid GPS baud rate or update period."), false);
        return;
    }
    if (!requireConnection())
        return;
    if (!m_uartFound) {
        setOperation(tr("GPS UART is not detected. Run “Find GPS UART” first."), false);
        return;
    }

    m_configBusy = true;
    m_busySince.start();
    setOperation(tr("Applying GPS: %1 baud, %2 ms...").arg(baud).arg(periodMs), false);
    link()->sendCommand(Protocol::CmdGpsApply, { baud, periodMs, save ? 1 : 0 });
}

// ── Ответы панели ─────────────────────────────────────────────────────────────

void Gps::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type == QLatin1String("gps_status"))
        handleStatus(p);
    else if (type == QLatin1String("gps_scan"))
        handleScan(p);
    else if (type == QLatin1String("gps_config"))
        handleConfig(p);
    else if (type == QLatin1String("gps_save"))
        handleSave(p);
    else if (type == QLatin1String("gps_info"))
        handleInfo(p);
}

void Gps::handleInfo(const QJsonObject &p)
{
    const auto num = [&p](const char *name, double def) {
        const QJsonValue v = p.value(QLatin1String(name));
        return v.isDouble() ? v.toDouble() : def;
    };

    m_ubx       = p.value(QStringLiteral("proto")).toString() == QLatin1String("UBX");
    m_fixType   = int(num("fix_type", 0));
    m_fixOk     = p.value(QStringLiteral("fix_ok")).toBool(false);
    m_satsUsed  = int(num("sats_used", 0));
    m_hAcc      = num("h_acc_m", -1);
    m_vAcc      = num("v_acc_m", -1);
    m_sAcc      = num("s_acc_kph", -1);
    m_headAcc   = num("head_acc_deg", -1);
    m_pdop      = num("pdop", -1);
    m_preciseSpeed = num("speed_kph", -1);
    m_utc       = p.value(QStringLiteral("utc")).toString();
    m_jamming   = int(num("jamming", 0));
    m_noise     = int(num("noise", -1));
    m_agc       = int(num("agc", -1));
    m_cw        = int(num("cw", -1));
    m_ubxFrames = toULongLong(p.value(QStringLiteral("frames_ok")));
    m_ubxBad    = toULongLong(p.value(QStringLiteral("bad_checksum")));
    m_systems   = int(num("systems", m_systems));
    m_dynModel  = int(num("dynmodel", m_dynModel));
    if (p.contains(QStringLiteral("lat_e7")) && p.contains(QStringLiteral("lon_e7"))) {
        // точнее, чем lat/lon из gps_status (там float панели)
        m_hasPosition = true;
        m_latitude  = num("lat_e7", 0) * 1e-7;
        m_longitude = num("lon_e7", 0) * 1e-7;
    }

    // Результат настройки (команда 75): "busy" - панель сохранила и настраивает модуль,
    // потом "applied" или "error". Фоновые ответы на 74 приходят со "ok" и его не завершают.
    const QString status = p.value(QStringLiteral("status")).toString();
    const QString setup = p.value(QStringLiteral("setup")).toString();
    if (m_settingsBusy) {
        if (status == QLatin1String("applied")) {
            m_settingsBusy = false;
            m_settingsOk = true;
            m_settingsText = tr("Saved in the dash and applied in the receiver.");
        } else if (status == QLatin1String("error")) {
            m_settingsBusy = false;
            m_settingsOk = false;
            m_settingsText = setup == QLatin1String("nak") ? tr("The receiver rejected the settings.")
                           : setup == QLatin1String("timeout") ? tr("The receiver did not answer.")
                           : p.value(QStringLiteral("message")).toString();
        } else if (m_settingsSince.isValid() && m_settingsSince.elapsed() > 15000) {
            m_settingsBusy = false;
            m_settingsOk = false;
            m_settingsText = tr("No answer from the dash.");
        }
    }

    if (recording())
        writeLog(QStringLiteral("gps_info"), p,
                 tr("UBX %1 | %2 sats | ±%3 m | ±%4 km/h | jam %5")
                     .arg(fixTypeText()).arg(m_satsUsed)
                     .arg(m_hAcc, 0, 'f', 1).arg(m_sAcc, 0, 'f', 2).arg(m_jamming));

    emit infoChanged();
    emit statusChanged();   // fixText / positionText зависят от ubx
}

QString Gps::fixTypeText() const
{
    if (!m_fixOk || m_fixType < 2)
        return tr("NO FIX");
    if (m_fixType == 2)
        return QStringLiteral("2D");
    return QStringLiteral("3D");
}

QString Gps::hAccText() const
{
    return m_hAcc >= 0 && m_fixOk ? tr("± %1 m").arg(m_hAcc, 0, 'f', 1) : QStringLiteral("—");
}

QString Gps::vAccText() const
{
    return m_vAcc >= 0 && m_fixOk ? tr("± %1 m").arg(m_vAcc, 0, 'f', 1) : QStringLiteral("—");
}

QString Gps::sAccText() const
{
    return m_sAcc >= 0 && m_fixOk ? tr("± %1 km/h").arg(m_sAcc, 0, 'f', 2) : QStringLiteral("—");
}

QString Gps::headAccText() const
{
    return m_headAcc >= 0 && m_fixOk && m_headAcc < 180 ? tr("± %1°").arg(m_headAcc, 0, 'f', 1)
                                                       : QStringLiteral("—");
}

QString Gps::pdopText() const
{
    return m_pdop > 0 && m_fixOk ? QString::number(m_pdop, 'f', 1) : QStringLiteral("—");
}

QString Gps::preciseSpeedText() const
{
    return m_preciseSpeed >= 0 && m_fixOk ? tr("%1 km/h").arg(m_preciseSpeed, 0, 'f', 2)
                                          : QStringLiteral("—");
}

QString Gps::utcText() const
{
    // "2026-12-15T03:12:01.300Z" -> "15.12.2026  03:12:01.300"
    if (m_utc.size() < 23)
        return QStringLiteral("—");
    return QStringLiteral("%1.%2.%3  %4").arg(m_utc.mid(8, 2), m_utc.mid(5, 2), m_utc.left(4), m_utc.mid(11, 12));
}

QString Gps::jammingText() const
{
    switch (m_jamming) {
    case 1: return tr("None");
    case 2: return tr("Present, fix OK");
    case 3: return tr("Strong, no fix");
    default: break;
    }
    return QStringLiteral("—");
}

void Gps::handleStatus(const QJsonObject &p)
{
    m_imuAxes.clear();
    const auto acc = p.value(QStringLiteral("accel_raw")).toArray();
    const auto gyro = p.value(QStringLiteral("gyro_raw")).toArray();
    if (p.value(QStringLiteral("imu_valid")).toBool() && acc.size() == 3 && gyro.size() == 3) {
        // V0.3: поворот от осей U25 к осям панели (X, -Z, Y).
        const auto appendPanelAxes = [this](const QJsonArray &raw, double scale) {
            m_imuAxes.append(raw.at(0).toInt() * scale);
            m_imuAxes.append(-double(raw.at(2).toInt()) * scale);
            m_imuAxes.append(raw.at(1).toInt() * scale);
        };
        appendPanelAxes(acc, 0.000061); // g
        appendPanelAxes(gyro, 0.00875); // °/s
    }
    m_boardZeroSupported = p.value(QStringLiteral("imu_zeroed")).isBool();
    m_boardZeroed = p.value(QStringLiteral("imu_zeroed")).toBool();
    m_boardRoll = p.value(QStringLiteral("imu_roll_deg")).toDouble();
    m_boardPitch = p.value(QStringLiteral("imu_pitch_deg")).toDouble();
    collectImuZero();
    if (recording()) {
        const auto field = [&p](const char *name) {
            const auto value = p.value(QLatin1String(name));
            return value.isUndefined() || value.isNull() ? QStringLiteral("—")
                                                         : value.toVariant().toString();
        };
        const auto speed = p.value(QStringLiteral("speed_kph_x100"));
        writeLog(QStringLiteral("gps_status"), p,
                 tr("Fix %1 | %2 km/h | Satellites %3 | UART %4 (%5) | NMEA %6 | CRC %7 | DMA %8")
                     .arg(field("fix_valid"), speed.isDouble() ? QString::number(speed.toDouble() / 100.0, 'f', 2)
                                                              : QStringLiteral("—"),
                          field("satellites"), field("uart_baud"), field("uart_found"),
                          field("nmea_ok"), field("checksum_errors"), field("dma_overruns")));
    }
    m_uartFound = p.value(QStringLiteral("uart_found")).toBool(false);

    const bool localBusyGrace = (m_scanBusy || m_configBusy)
                                && m_busySince.isValid() && m_busySince.elapsed() < kBusyGraceMs;
    if (!localBusyGrace) {
        m_scanBusy   = p.value(QStringLiteral("scan_busy")).toBool(false);
        m_configBusy = p.value(QStringLiteral("config_busy")).toBool(false);
    }

    m_uartBaud       = p.value(QStringLiteral("uart_baud")).toInt(0);
    m_periodMs       = p.value(QStringLiteral("period_ms")).toInt(0);
    m_fixValid       = p.value(QStringLiteral("fix_valid")).toBool(false);
    m_fixQuality     = p.value(QStringLiteral("fix_quality")).toInt(0);
    m_satellites     = p.value(QStringLiteral("satellites")).toInt(0);
    m_hdop           = p.value(QStringLiteral("hdop_x100")).toDouble(0.0) / 100.0;       // ×100
    m_speedKph       = p.value(QStringLiteral("speed_kph_x100")).toDouble(0.0) / 100.0;  // ×100
    m_nmeaOk         = toULongLong(p.value(QStringLiteral("nmea_ok")));
    m_checksumErrors = toULongLong(p.value(QStringLiteral("checksum_errors")));
    m_antenna        = p.value(QStringLiteral("antenna")).toString(QStringLiteral("UNKNOWN"));

    // навигация и небо: поля нет - нет данных
    m_timeText    = p.value(QStringLiteral("time")).toString();
    m_dateText    = p.value(QStringLiteral("date")).toString();
    m_hasPosition = p.contains(QStringLiteral("lat")) && p.contains(QStringLiteral("lon"));
    m_latitude    = p.value(QStringLiteral("lat")).toDouble();
    m_longitude   = p.value(QStringLiteral("lon")).toDouble();
    m_hasAltitude = p.contains(QStringLiteral("alt_m"));
    m_altitude    = p.value(QStringLiteral("alt_m")).toDouble();
    m_hasCourse   = p.contains(QStringLiteral("course_deg"));
    m_course      = p.value(QStringLiteral("course_deg")).toDouble();
    m_fixAgeMs    = p.value(QStringLiteral("fix_age_ms")).toInt(-1);
    m_satsInView  = p.value(QStringLiteral("sats_in_view")).toInt(0);
    m_sats.clear();
    static const char *const kSystems[] = { "GPS", "BeiDou", "GLONASS", "Galileo" };
    const QJsonArray sats = p.value(QStringLiteral("sats")).toArray();
    for (const QJsonValue &v : sats) {
        const QJsonArray a = v.toArray();
        if (a.size() < 5)
            continue;
        const int sys = a.at(0).toInt();
        QVariantMap m;
        m.insert(QStringLiteral("system"), sys);
        m.insert(QStringLiteral("systemName"),
                 (sys >= 0 && sys < 4) ? QString::fromLatin1(kSystems[sys]) : QStringLiteral("?"));
        m.insert(QStringLiteral("prn"), a.at(1).toInt());
        m.insert(QStringLiteral("elevation"), a.at(2).toInt());
        m.insert(QStringLiteral("azimuth"), a.at(3).toInt());
        m.insert(QStringLiteral("snr"), a.at(4).toInt());
        // 6-й элемент (MAX-M10S): спутник в решении; у NMEA его нет - считаем "да"
        m.insert(QStringLiteral("used"), a.size() >= 6 ? a.at(5).toInt() != 0 : true);
        m_sats.append(m);
    }

    const bool userRequest = m_userStatusRequest;
    if (userRequest) {
        m_userStatusRequest = false;
        m_statusText = p.value(QStringLiteral("message")).toString(tr("GPS status received."));
        m_lastOperationOk = p.value(QStringLiteral("status")).toString() != QLatin1String("error");
    }

    emit statusChanged();
    if (userRequest)
        emit statusRead();

    if (m_syncPending && !busy() && m_uartFound) {
        m_syncPending = false;
        takeSelectionFromDevice();
    }
}

void Gps::handleScan(const QJsonObject &p)
{
    const QString status = p.value(QStringLiteral("status")).toString();
    const QString message = p.value(QStringLiteral("message")).toString();
    bool finished = true;

    if (status == QLatin1String("started")) {
        m_scanBusy = true;
        m_configBusy = false;
        m_uartFound = false;
        m_lastOperationOk = false;
        m_statusText = tr("Scanning GPS UART baud rates...");
        finished = false;
    } else if (status == QLatin1String("found")) {
        m_scanBusy = false;
        m_uartFound = true;
        m_uartBaud = p.value(QStringLiteral("uart_baud")).toInt(0);
        m_nmeaOk = toULongLong(p.value(QStringLiteral("valid_sentences")));
        m_checksumErrors = toULongLong(p.value(QStringLiteral("checksum_errors")));
        m_lastOperationOk = true;
        m_statusText = message.isEmpty() ? tr("Valid GPS NMEA detected.") : message;
    } else if (status == QLatin1String("busy")) {
        // На панели идёт другая операция GPS - флаги обновит фоновый опрос
        m_lastOperationOk = false;
        m_statusText = message.isEmpty() ? tr("GPS is busy.") : message;
        finished = false;
    } else if (status == QLatin1String("error")) {
        // Запрос не принят: поиск не запускался, состояние GPS не изменилось
        m_scanBusy = false;
        m_lastOperationOk = false;
        m_statusText = message.isEmpty() ? tr("GPS UART scan request failed.") : message;
    } else {
        m_scanBusy = false;
        m_uartFound = false;
        m_lastOperationOk = false;
        m_statusText = message.isEmpty() ? tr("GPS UART scan did not find valid NMEA.") : message;
    }

    emit statusChanged();
    if (finished)
        emit scanFinished();
}

void Gps::handleConfig(const QJsonObject &p)
{
    const QString status = p.value(QStringLiteral("status")).toString();
    const QString message = p.value(QStringLiteral("message")).toString();
    bool finished = true;

    if (status == QLatin1String("applying")) {
        m_configBusy = true;
        m_lastOperationOk = false;
        m_statusText = tr("Applying GPS: %1 baud, %2 ms...")
                           .arg(p.value(QStringLiteral("uart_baud")).toInt())
                           .arg(p.value(QStringLiteral("period_ms")).toInt());
        finished = false;
    } else if (status == QLatin1String("ok")) {
        m_configBusy = false;
        m_scanBusy = false;
        m_uartFound = true;
        m_uartBaud = p.value(QStringLiteral("uart_baud")).toInt(0);
        m_periodMs = p.value(QStringLiteral("period_ms")).toInt(0);
        m_nmeaOk = toULongLong(p.value(QStringLiteral("valid_sentences_after_switch")));
        m_checksumErrors = toULongLong(p.value(QStringLiteral("checksum_errors_after_switch")));
        m_lastOperationOk = true;
        m_statusText = message.isEmpty() ? tr("GPS configured successfully.") : message;
    } else if (status == QLatin1String("busy")) {
        m_lastOperationOk = false;
        m_statusText = message.isEmpty() ? tr("GPS is busy.") : message;
        finished = false;
    } else {
        m_configBusy = false;
        m_lastOperationOk = false;
        m_statusText = message.isEmpty() ? tr("GPS configuration failed.") : message;
    }

    emit statusChanged();
    if (finished)
        emit configFinished();
}

void Gps::handleSave(const QJsonObject &p)
{
    m_lastOperationOk = p.value(QStringLiteral("status")).toString() == QLatin1String("ok");

    if (m_lastOperationOk) {
        m_uartBaud = p.value(QStringLiteral("uart_baud")).toInt(m_uartBaud);
        m_periodMs = p.value(QStringLiteral("period_ms")).toInt(m_periodMs);
        m_statusText = tr("GPS configuration saved in the GPS module (PCAS00).");
    } else {
        const QString message = p.value(QStringLiteral("message")).toString();
        m_statusText = message.isEmpty() ? tr("Failed to save GPS configuration.") : message;
    }

    emit statusChanged();
    emit configFinished();
}

// ── Навигация и небо: тексты для вкладки ────────────────────────────────────

QString Gps::positionText() const
{
    if (!m_hasPosition)
        return QStringLiteral("—");
    const int digits = m_ubx ? 6 : 5;   // UBX: 1e-6 град ~ 0.1 м
    return QStringLiteral("%1° %2, %3° %4")
        .arg(qAbs(m_latitude), 0, 'f', digits).arg(m_latitude >= 0 ? tr("N") : tr("S"))
        .arg(qAbs(m_longitude), 0, 'f', digits).arg(m_longitude >= 0 ? tr("E") : tr("W"));
}

QString Gps::altitudeText() const
{
    return m_hasAltitude ? tr("%1 m").arg(qRound(m_altitude)) : QStringLiteral("—");
}

QString Gps::courseText() const
{
    if (!m_hasCourse)
        return QStringLiteral("—");
    // направление движения (курс над землёй), 8 румбов
    const QString names[8] = { tr("N"), tr("NE"), tr("E"), tr("SE"), tr("S"), tr("SW"), tr("W"), tr("NW") };
    const int i = int(std::fmod(m_course + 22.5, 360.0) / 45.0) % 8;
    return QStringLiteral("%1° %2").arg(qRound(m_course)).arg(names[i]);
}

int Gps::satsHeard() const
{
    int n = 0;
    for (const QVariant &v : m_sats)
        if (v.toMap().value(QStringLiteral("snr")).toInt() > 0)
            ++n;
    return n;
}

QString Gps::fixAgeText() const
{
    if (m_fixAgeMs < 0)
        return tr("never");
    if (m_fixAgeMs < 2000)
        return tr("now");
    return tr("%1 s ago").arg(m_fixAgeMs / 1000);
}

void Gps::startLog(const QUrl &destination)
{
    if (recording() || !destination.isLocalFile())
        return;

    m_logError.clear();
    m_log.setFileName(destination.toLocalFile());
    if (!m_log.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_logError = m_log.errorString();
        emit logChanged();
        return;
    }

    m_logPath = QDir::toNativeSeparators(m_log.fileName());
    m_logLines.setStringList({});
    emit logChanged();
    writeLog(QStringLiteral("start"), {{QStringLiteral("state"), link()->state()}},
             tr("Recording started (%1)").arg(link()->state()));
}

void Gps::stopLog()
{
    if (!recording())
        return;

    writeLog(QStringLiteral("stop"), {}, tr("Recording stopped"));
    m_log.close();
    emit logChanged();
}

void Gps::writeLog(const QString &type, const QJsonObject &payload, const QString &summary)
{
    if (!recording())
        return;

    const auto now = QDateTime::currentDateTime();
    const QString timestamp = now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs);
    const QJsonObject record{{QStringLiteral("time"), timestamp},
                             {QStringLiteral("type"), type},
                             {QStringLiteral("payload"), payload}};
    QByteArray line = QJsonDocument(record).toJson(QJsonDocument::Compact);
    line.append(char(10));
    if (m_log.write(line) != line.size() || !m_log.flush()) {
        m_logError = m_log.errorString();
        m_log.close();
    } else {
        if (m_logLines.rowCount() >= 300)
            m_logLines.removeRow(0);
        const int row = m_logLines.rowCount();
        m_logLines.insertRow(row);
        m_logLines.setData(m_logLines.index(row), timestamp + QStringLiteral("  ") + summary);
        emit logEntryAdded();
        return;
    }
    emit logChanged();
}

QVariantList Gps::imuAxes() const
{
    QVariantList axes = m_imuAxes;
    if (axes.size() == 6 && m_imuReference.size() == 6) {
        for (int i = 3; i < 6; ++i)
            axes[i] = axes.at(i).toDouble() - m_imuReference.at(i).toDouble();
    }
    return axes;
}

namespace {
double tiltDegrees(const QVariantList &sample, bool roll)
{
    if (sample.size() != 6)
        return 0.0;
    const double x = sample.at(0).toDouble();
    const double y = sample.at(1).toDouble();
    const double z = sample.at(2).toDouble();
    constexpr double toDegrees = 180.0 / 3.14159265358979323846;
    return (roll ? std::atan2(x, z) : std::atan2(y, std::hypot(x, z))) * toDegrees;
}
}

double Gps::imuRoll() const
{
    if (m_boardZeroed)
        return m_boardRoll;
    return std::remainder(tiltDegrees(m_imuAxes, true) - tiltDegrees(m_imuReference, true), 360.0);
}

double Gps::imuPitch() const
{
    if (m_boardZeroed)
        return m_boardPitch;
    return tiltDegrees(m_imuAxes, false) - tiltDegrees(m_imuReference, false);
}

void Gps::startImuZero()
{
    if (!isConnected() || m_imuAxes.size() != 6)
        return;

    m_imuZeroSamples.clear();
    m_imuZeroTimer.start();
    m_imuZeroStatus = tr("Keep the dash still for five samples.");
    emit statusChanged();
}

void Gps::cancelImuZero()
{
    if (!imuZeroActive())
        return;

    m_imuZeroTimer.invalidate();
    m_imuZeroSamples.clear();
    m_imuZeroStatus = tr("Zeroing cancelled.");
    emit statusChanged();
}

void Gps::collectImuZero()
{
    if (!imuZeroActive())
        return;

    if (m_imuZeroTimer.elapsed() > 12000) {
        m_imuZeroTimer.invalidate();
        m_imuZeroSamples.clear();
        m_imuZeroStatus = tr("No stable IMU samples. Stop moving and try again.");
        return;
    }

    if (m_imuAxes.size() != 6)
        return;

    const auto norm = [](const QVariantList &sample, int offset) {
        return std::hypot(sample.at(offset).toDouble(), sample.at(offset + 1).toDouble(),
                          sample.at(offset + 2).toDouble());
    };
    bool stable = std::abs(norm(m_imuAxes, 0) - 1.0) < 0.08 && norm(m_imuAxes, 3) < 5.0;
    if (stable && !m_imuZeroSamples.isEmpty()) {
        const auto &first = m_imuZeroSamples.first();
        for (int i = 0; i < 3; ++i) {
            if (std::abs(first.at(i).toDouble() - m_imuAxes.at(i).toDouble()) > 0.035)
                stable = false;
        }
    }
    if (!stable) {
        m_imuZeroSamples.clear();
        m_imuZeroStatus = tr("Keep the dash still for five samples.");
        return;
    }

    m_imuZeroSamples.append(m_imuAxes);
    m_imuZeroStatus = tr("Still samples: %1 / 5").arg(m_imuZeroSamples.size());
    if (m_imuZeroSamples.size() < 5)
        return;

    m_imuReference.clear();
    for (int i = 0; i < 6; ++i) {
        double sum = 0.0;
        for (const auto &sample : m_imuZeroSamples)
            sum += sample.at(i).toDouble();
        m_imuReference.append(sum / m_imuZeroSamples.size());
    }
    QSettings().setValue(QStringLiteral("gps/imuZero"), m_imuReference);
    m_imuZeroTimer.invalidate();
    m_imuZeroSamples.clear();
    m_imuZeroStatus = tr("Dash zero saved on this computer.");
    if (m_boardZeroSupported)
        link()->sendCommand(Protocol::CmdImuZero);
}
