/*#include "ConnectionManager.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QDebug>

ConnectionManager::ConnectionManager(QObject *parent)
    : QObject(parent)
{
    m_socket        = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_pingTimer     = new QTimer(this);
    m_livePollTimer = new QTimer(this);

    m_pingTimer->setInterval(5000);
    m_livePollTimer->setInterval(100);

    connect(m_socket, &QWebSocket::connected,
            this, &ConnectionManager::onConnected);
    connect(m_socket, &QWebSocket::disconnected,
            this, &ConnectionManager::onDisconnected);
    connect(m_socket, &QWebSocket::textMessageReceived,
            this, &ConnectionManager::onTextMessageReceived);
    connect(m_socket, &QWebSocket::errorOccurred,
            this, &ConnectionManager::onError);
    connect(m_pingTimer, &QTimer::timeout,
            this, &ConnectionManager::onPingTimer);
    connect(m_livePollTimer, &QTimer::timeout,
            this, &ConnectionManager::requestLiveData);
}

// ── Соединение ────────────────────────────────────────────────────────────────

void ConnectionManager::connectToTarget()
{
    if (m_connectionState == "Connected" || m_connectionState == "Connecting")
        return;

    setState("Connecting",
             "Подключение к ws://" + m_host + ":" + QString::number(m_port) + "/ws ...");

    QUrl url;
    url.setScheme("ws");
    url.setHost(m_host);
    url.setPort(m_port);
    url.setPath("/ws");
    m_socket->open(url);
}

void ConnectionManager::disconnectFromTarget()
{
    m_pingTimer->stop();
    m_livePollTimer->stop();
    if (m_socket) m_socket->close();
    setState("Idle", "Отключено");
}

void ConnectionManager::setHost(const QString &h)
{
    if (m_host == h) return;
    m_host = h;
    emit hostChanged();
}

void ConnectionManager::setPort(int p)
{
    if (m_port == p) return;
    m_port = p;
    emit portChanged();
}

void ConnectionManager::setLivePollingEnabled(bool enabled)
{
    if (m_livePollingEnabled == enabled) return;
    m_livePollingEnabled = enabled;
    emit livePollingEnabledChanged();
    if (enabled) {
        if (m_socket->state() == QAbstractSocket::ConnectedState)
            m_livePollTimer->start();
    } else {
        m_livePollTimer->stop();
    }
}

// ── WebSocket события ─────────────────────────────────────────────────────────

void ConnectionManager::onConnected()
{
    setState("Connected",
             "ws://" + m_host + ":" + QString::number(m_port) + "/ws");
    m_pingTimer->start();
    if (m_livePollingEnabled) m_livePollTimer->start();
    emit logMessage("SYS", "Connected");
}

void ConnectionManager::onDisconnected()
{
    m_pingTimer->stop();
    m_livePollTimer->stop();
    setState("Idle", "Отключено");
    emit logMessage("SYS", "Disconnected");
}

void ConnectionManager::onError(QAbstractSocket::SocketError)
{
    setState("Error", m_socket->errorString());
    emit logMessage("ERR", m_socket->errorString());
}

void ConnectionManager::onTextMessageReceived(const QString &message)
{
    emit logMessage("RX", message);
    parseIncoming(message);
}

void ConnectionManager::onPingTimer()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->ping();
}

// ── Отправка команд (App → ESP32) ────────────────────────────────────────────
// Формат: {"type":"command","payload":{"command_id":N,"params":[]}}

void ConnectionManager::sendCommandId(int id, const QJsonArray &params)
{
    QJsonObject payload;
    payload["command_id"] = id;
    payload["params"]     = params;

    QJsonObject obj;
    obj["type"]    = "command";
    obj["payload"] = payload;

    const QString msg = QString::fromUtf8(
        QJsonDocument(obj).toJson(QJsonDocument::Compact));

    qDebug().noquote() << "TX:" << msg;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->sendTextMessage(msg);
        emit logMessage("TX", msg);
    }
}

// ── Отправка данных калибровки (App → ESP32) ──────────────────────────────────
// Формат: {"type":"data","payload":{"data_type":N,"data_length":M,"data_buffer":[...]}}

void ConnectionManager::sendData(int dataType, const QVariantList &values)
{
    QJsonArray buffer;
    for (const QVariant &v : values)
        buffer.append(v.toInt());

    QJsonObject payload;
    payload["data_type"]   = dataType;
    payload["data_length"] = values.size();
    payload["data_buffer"] = buffer;

    QJsonObject obj;
    obj["type"]    = "data";
    obj["payload"] = payload;

    const QString msg = QString::fromUtf8(
        QJsonDocument(obj).toJson(QJsonDocument::Compact));

    qDebug().noquote() << "TX DATA:" << msg;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->sendTextMessage(msg);
        emit logMessage("TX", msg);
    }
}

// ── Публичные команды ─────────────────────────────────────────────────────────

void ConnectionManager::requestFuelCalibration()  { sendCommandId(18); }
void ConnectionManager::saveFuelCalibration()     { sendCommandId(16); }
void ConnectionManager::requestOilCalibration()   { sendCommandId(19); }
void ConnectionManager::saveOilCalibration()      { sendCommandId(17); }
void ConnectionManager::requestLiveData()         { sendCommandId(34); }

void ConnectionManager::applyFuelCalibration(const QVariantList &values)
{
    sendData(1, values);
}

void ConnectionManager::applyOilCalibration(const QVariantList &values)
{
    sendData(2, values);
}

// ── Разбор входящего JSON (ESP32 → App) ───────────────────────────────────────

void ConnectionManager::parseIncoming(const QString &json)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << err.errorString();
        return;
    }

    QJsonObject obj  = doc.object();
    QString     type = obj.value("type").toString();

    // ── Калибровочные таблицы ──────────────────────────────────────────────────
    if (type == "data") {
        QJsonObject p      = obj.value("payload").toObject();
        int         dType  = p.value("data_type").toInt();
        QJsonArray  buf    = p.value("data_buffer").toArray();

        QVariantList list;
        list.reserve(buf.size());
        for (const QJsonValue &v : buf)
            list.append(v.toVariant());

        if (dType == 1) {
            m_fuelCalTable = list;
            emit fuelCalTableChanged();
        } else if (dType == 2) {
            m_oilCalTable = list;
            emit oilCalTableChanged();
        }
    }

    // ── Live данные (команда 34) ───────────────────────────────────────────────
    else if (type == "update") {
        QJsonObject p = obj.value("payload").toObject();

#define UPDATE_DOUBLE(field, prop, sig) \
        if (p.contains(#field)) { \
                double v = p.value(#field).toDouble(); \
                if (!qFuzzyCompare(m_##prop + 1.0, v + 1.0)) { \
                    m_##prop = v; emit sig(); } }

#define UPDATE_INT(field, prop, sig) \
        if (p.contains(#field)) { \
                int v = p.value(#field).toInt(); \
                if (m_##prop != v) { m_##prop = v; emit sig(); } }

        UPDATE_DOUBLE(rpm,          rpm,          rpmChanged)
        UPDATE_DOUBLE(map,          map,          mapChanged)
        UPDATE_DOUBLE(tps,          tps,          tpsChanged)
        UPDATE_DOUBLE(afr,          afr,          afrChanged)
        UPDATE_DOUBLE(IgnTiming,    ignTiming,    ignTimingChanged)
        UPDATE_DOUBLE(speed,        speed,        speedChanged)
        UPDATE_DOUBLE(clt,          clt,          cltChanged)
        UPDATE_DOUBLE(iat,          iat,          iatChanged)
        UPDATE_DOUBLE(oilTemp,      oilTemp,      oilTempChanged)
        UPDATE_DOUBLE(oilPress,     oilPress,     oilPressChanged)
        UPDATE_DOUBLE(oilLevel,     oilLevel,     oilLevelChanged)
        UPDATE_DOUBLE(battVolt,     battVolt,     battVoltChanged)
        UPDATE_DOUBLE(fueluseds,    fueluseds,    fuelusedsChanged)
        UPDATE_INT   (pps,          pps,          ppsChanged)
        UPDATE_INT   (knockCt,      knockCt,      knockCtChanged)
        UPDATE_INT   (motorhours,   motorhours,   motorhoursChanged)

        // fuelLevelraw → обновляет оба свойства
        if (p.contains("fuelLevelraw")) {
            double v = p.value("fuelLevelraw").toDouble();
            if (!qFuzzyCompare(m_fuelLevelraw + 1.0, v + 1.0)) {
                m_fuelLevelraw = v;
                emit fuelLevelrawChanged();
                m_fuelLevel = v;
                emit fuelLevelChanged();
            }
        }

#undef UPDATE_DOUBLE
#undef UPDATE_INT
    }
}

// ── setState ──────────────────────────────────────────────────────────────────

void ConnectionManager::setState(const QString &state, const QString &status)
{
    bool sc = (m_connectionState != state);
    bool ss = (m_statusText      != status);
    m_connectionState = state;
    m_statusText      = status;
    if (sc) emit connectionStateChanged();
    if (ss) emit statusTextChanged();
}

*/


#include "ConnectionManager.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QDebug>

ConnectionManager::ConnectionManager(QObject *parent)
    : QObject(parent)
{
    m_socket        = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_pingTimer     = new QTimer(this);
    m_livePollTimer = new QTimer(this);

    m_pingTimer->setInterval(5000);
    m_livePollTimer->setInterval(100);

    connect(m_socket, &QWebSocket::connected,
            this, &ConnectionManager::onConnected);
    connect(m_socket, &QWebSocket::disconnected,
            this, &ConnectionManager::onDisconnected);
    connect(m_socket, &QWebSocket::textMessageReceived,
            this, &ConnectionManager::onTextMessageReceived);
    connect(m_socket, &QWebSocket::errorOccurred,
            this, &ConnectionManager::onError);
    connect(m_pingTimer, &QTimer::timeout,
            this, &ConnectionManager::onPingTimer);
    connect(m_livePollTimer, &QTimer::timeout,
            this, &ConnectionManager::requestLiveData);
}

// ── Соединение ────────────────────────────────────────────────────────────────

void ConnectionManager::connectToTarget()
{
    if (m_connectionState == "Connected" || m_connectionState == "Connecting")
        return;

    setState("Connecting",
             "Подключение к ws://" + m_host + ":" + QString::number(m_port) + "/ws ...");

    QUrl url;
    url.setScheme("ws");
    url.setHost(m_host);
    url.setPort(m_port);
    url.setPath("/ws");
    m_socket->open(url);
}

void ConnectionManager::disconnectFromTarget()
{
    m_pingTimer->stop();
    m_livePollTimer->stop();
    if (m_socket) m_socket->close();
    setState("Idle", "Отключено");
}

void ConnectionManager::setHost(const QString &h)
{
    if (m_host == h) return;
    m_host = h;
    emit hostChanged();
}

void ConnectionManager::setPort(int p)
{
    if (m_port == p) return;
    m_port = p;
    emit portChanged();
}

void ConnectionManager::setLivePollingEnabled(bool enabled)
{
    if (m_livePollingEnabled == enabled) return;
    m_livePollingEnabled = enabled;
    emit livePollingEnabledChanged();
    if (enabled) {
        if (m_socket->state() == QAbstractSocket::ConnectedState)
            m_livePollTimer->start();
    } else {
        m_livePollTimer->stop();
    }
}

// ── WebSocket события ─────────────────────────────────────────────────────────

void ConnectionManager::onConnected()
{
    setState("Connected",
             "ws://" + m_host + ":" + QString::number(m_port) + "/ws");
    m_pingTimer->start();
    if (m_livePollingEnabled) m_livePollTimer->start();
    emit logMessage("SYS", "Connected");
}

void ConnectionManager::onDisconnected()
{
    m_pingTimer->stop();
    m_livePollTimer->stop();
    setState("Idle", "Отключено");
    emit logMessage("SYS", "Disconnected");
}

void ConnectionManager::onError(QAbstractSocket::SocketError)
{
    setState("Error", m_socket->errorString());
    emit logMessage("ERR", m_socket->errorString());
}

void ConnectionManager::onTextMessageReceived(const QString &message)
{
    emit logMessage("RX", message);
    parseIncoming(message);
}

void ConnectionManager::onPingTimer()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->ping();
}

// ── Отправка команд (App → ESP32) ────────────────────────────────────────────
// Формат: {"type":"command","payload":{"command_id":N,"params":[]}}

void ConnectionManager::sendCommandId(int id, const QJsonArray &params)
{
    QJsonObject payload;
    payload["command_id"] = id;
    payload["params"]     = params;

    QJsonObject obj;
    obj["type"]    = "command";
    obj["payload"] = payload;

    const QString msg = QString::fromUtf8(
        QJsonDocument(obj).toJson(QJsonDocument::Compact));

    qDebug().noquote() << "TX:" << msg;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->sendTextMessage(msg);
        emit logMessage("TX", msg);
    }
}

// ── Отправка данных калибровки (App → ESP32) ──────────────────────────────────
// Формат: {"type":"data","payload":{"data_type":N,"data_length":M,"data_buffer":[...]}}

void ConnectionManager::sendData(int dataType, const QVariantList &values)
{
    QJsonArray buffer;
    for (const QVariant &v : values) {
        // значения в приложении уже разделены на 10 → в протоколе нужно умножить обратно
        int scaled = qRound(v.toDouble() * 10.0);
        buffer.append(scaled);
    }

    QJsonObject payload;
    payload["data_type"]   = dataType;
    payload["data_length"] = values.size();
    payload["data_buffer"] = buffer;

    QJsonObject obj;
    obj["type"]    = "data";
    obj["payload"] = payload;

    const QString msg = QString::fromUtf8(
        QJsonDocument(obj).toJson(QJsonDocument::Compact));

    qDebug().noquote() << "TX DATA:" << msg;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->sendTextMessage(msg);
        emit logMessage("TX", msg);
    }
}

// ── Публичные команды ─────────────────────────────────────────────────────────

void ConnectionManager::requestFuelCalibration()  { sendCommandId(18); }
void ConnectionManager::saveFuelCalibration()     { sendCommandId(16); }
void ConnectionManager::requestOilCalibration()   { sendCommandId(19); }
void ConnectionManager::saveOilCalibration()      { sendCommandId(17); }
void ConnectionManager::requestLiveData()         { sendCommandId(34); }

void ConnectionManager::applyFuelCalibration(const QVariantList &values)
{
    sendData(1, values);
}

void ConnectionManager::applyOilCalibration(const QVariantList &values)
{
    sendData(2, values);
}

// ── Разбор входящего JSON (ESP32 → App) ───────────────────────────────────────

void ConnectionManager::parseIncoming(const QString &json)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << err.errorString();
        return;
    }

    QJsonObject obj  = doc.object();
    QString     type = obj.value("type").toString();

    // ── Калибровочные таблицы ──────────────────────────────────────────────────
    if (type == "data") {
        QJsonObject p      = obj.value("payload").toObject();
        int         dType  = p.value("data_type").toInt();
        QJsonArray  buf    = p.value("data_buffer").toArray();

        QVariantList list;
        list.reserve(buf.size());
        for (const QJsonValue &v : buf) {
            // MCU шлёт *10 → в приложении храним уже разделённое
            list.append(v.toDouble() / 10.0);
        }

        if (dType == 1) {
            m_fuelCalTable = list;
            emit fuelCalTableChanged();
        } else if (dType == 2) {
            m_oilCalTable = list;
            emit oilCalTableChanged();
        }
    }

    // ── Live данные (команда 34) ───────────────────────────────────────────────
    else if (type == "update") {
        QJsonObject p = obj.value("payload").toObject();

#define UPDATE_DOUBLE(field, prop, sig) \
        if (p.contains(#field)) { \
                double raw = p.value(#field).toDouble(); \
                double v   = raw / 100.0; /* MCU шлёт *100 → делим */ \
                if (!qFuzzyCompare(m_##prop + 1.0, v + 1.0)) { \
                    m_##prop = v; \
                    emit sig(); \
            } \
        }

#define UPDATE_INT(field, prop, sig) \
        if (p.contains(#field)) { \
                int v = p.value(#field).toInt(); \
                if (m_##prop != v) { \
                    m_##prop = v; \
                    emit sig(); \
            } \
        }

        UPDATE_DOUBLE(rpm,          rpm,          rpmChanged)
        UPDATE_DOUBLE(map,          map,          mapChanged)
        UPDATE_DOUBLE(tps,          tps,          tpsChanged)
        UPDATE_DOUBLE(afr,          afr,          afrChanged)
        UPDATE_DOUBLE(IgnTiming,    ignTiming,    ignTimingChanged)
        UPDATE_DOUBLE(speed,        speed,        speedChanged)
        UPDATE_DOUBLE(clt,          clt,          cltChanged)
        UPDATE_DOUBLE(iat,          iat,          iatChanged)
        UPDATE_DOUBLE(oilTemp,      oilTemp,      oilTempChanged)
        UPDATE_DOUBLE(oilPress,     oilPress,     oilPressChanged)
        UPDATE_DOUBLE(oilLevel,     oilLevel,     oilLevelChanged)
        UPDATE_DOUBLE(battVolt,     battVolt,     battVoltChanged)
        UPDATE_DOUBLE(fueluseds,    fueluseds,    fuelusedsChanged)
        UPDATE_INT   (pps,          pps,          ppsChanged)
        UPDATE_INT   (knockCt,      knockCt,      knockCtChanged)
        UPDATE_INT   (motorhours,   motorhours,   motorhoursChanged)

        // fuelLevelraw → тоже делим на 100 и дублируем в fuelLevel
        if (p.contains("fuelLevelraw")) {
            double raw    = p.value("fuelLevelraw").toDouble();
            double scaled = raw / 100.0;
            if (!qFuzzyCompare(m_fuelLevelraw + 1.0, scaled + 1.0)) {
                m_fuelLevelraw = scaled;
                emit fuelLevelrawChanged();
            }
            if (!qFuzzyCompare(m_fuelLevel + 1.0, scaled + 1.0)) {
                m_fuelLevel = scaled;
                emit fuelLevelChanged();
            }
        }

#undef UPDATE_DOUBLE
#undef UPDATE_INT
    }
}

// ── setState ──────────────────────────────────────────────────────────────────

void ConnectionManager::setState(const QString &state, const QString &status)
{
    bool sc = (m_connectionState != state);
    bool ss = (m_statusText      != status);
    m_connectionState = state;
    m_statusText      = status;
    if (sc) emit connectionStateChanged();
    if (ss) emit statusTextChanged();
}