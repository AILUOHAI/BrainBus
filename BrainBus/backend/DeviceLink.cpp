#include "DeviceLink.h"

#include "Backend.h"

#include <QDebug>
#include <QJsonDocument>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

namespace {
const char *kHostKey = "link/host";
const char *kPortKey = "link/port";
const char *kDefaultHost = "192.168.4.1";
constexpr int kDefaultPort = 80;
constexpr int kPingIntervalMs = 5000;
// После прошивки: панель перезагружается в новую прошивку,
// мост возвращает UART в JSON-режим
constexpr int kReconnectAfterUpdateMs = 4000;
// Загрузчик шлёт "жду прошивку" раз в секунду
constexpr int kBootloaderSilenceMs = 3500;
}

DeviceLink::DeviceLink(QObject *parent)
    : QObject(parent)
    , m_socket(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this))
    , m_pingTimer(new QTimer(this))
    , m_bootloaderTimer(new QTimer(this))
{
    m_bootloaderTimer->setSingleShot(true);
    m_bootloaderTimer->setInterval(kBootloaderSilenceMs);
    connect(m_bootloaderTimer, &QTimer::timeout, this, [this]() { setDeviceInBootloader(false); });

    QSettings settings;
    m_host = settings.value(kHostKey, kDefaultHost).toString();
    m_port = settings.value(kPortKey, kDefaultPort).toInt();
    m_statusText = tr("Not connected");

    m_pingTimer->setInterval(kPingIntervalMs);
    connect(m_pingTimer, &QTimer::timeout, this, [this]() {
        if (connected())
            m_socket->ping();
    });

    connect(m_socket, &QWebSocket::connected, this, [this]() {
        setState(QStringLiteral("Connected"),
                 QStringLiteral("ws://%1:%2/ws").arg(m_host).arg(m_port));
        m_pingTimer->start();
        emit logMessage(QStringLiteral("SYS"), QStringLiteral("Connected"));
    });

    connect(m_socket, &QWebSocket::disconnected, this, [this]() {
        m_pingTimer->stop();
        setDeviceInBootloader(false);
        if (m_suspended)
            return;     // закрыли сами на время прошивки - состояние уже "Updating"
        setState(QStringLiteral("Idle"), tr("Disconnected"));
        emit logMessage(QStringLiteral("SYS"), QStringLiteral("Disconnected"));
    });

    connect(m_socket, &QWebSocket::errorOccurred, this, [this]() {
        if (m_suspended)
            return;
        setState(QStringLiteral("Error"), m_socket->errorString());
        emit logMessage(QStringLiteral("ERR"), m_socket->errorString());
    });

    connect(m_socket, &QWebSocket::textMessageReceived, this, &DeviceLink::onTextMessage);
}

DeviceLink *DeviceLink::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->link());
}

void DeviceLink::setHost(const QString &host)
{
    const QString h = host.trimmed();
    if (h.isEmpty() || h == m_host)
        return;
    m_host = h;
    QSettings().setValue(kHostKey, m_host);
    emit hostChanged();
}

void DeviceLink::setPort(int port)
{
    if (port <= 0 || port > 65535 || port == m_port)
        return;
    m_port = port;
    QSettings().setValue(kPortKey, m_port);
    emit portChanged();
}

// ── Подключение ───────────────────────────────────────────────────────────────

void DeviceLink::connectToDevice()
{
    if (m_suspended || connected() || m_state == QLatin1String("Connecting"))
        return;

    setState(QStringLiteral("Connecting"),
             tr("Connecting to ws://%1:%2/ws ...").arg(m_host).arg(m_port));

    QUrl url;
    url.setScheme(QStringLiteral("ws"));
    url.setHost(m_host);
    url.setPort(m_port);
    url.setPath(QStringLiteral("/ws"));
    m_socket->open(url);
}

void DeviceLink::disconnectFromDevice()
{
    m_pingTimer->stop();
    m_socket->close();
    setState(QStringLiteral("Idle"), tr("Disconnected"));
}

// ── Прошивка ──────────────────────────────────────────────────────────────────

void DeviceLink::suspend()
{
    if (m_suspended)
        return;

    m_reconnectAfterUpdate = connected() || m_state == QLatin1String("Connecting");
    m_suspended = true;
    m_pingTimer->stop();

    // abort, а не close: без ожидания ответа моста, сразу освобождаем подключение
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();

    setState(QStringLiteral("Updating"), tr("Firmware update in progress - connection paused"));
    emit logMessage(QStringLiteral("SYS"), QStringLiteral("Suspended for firmware update"));
}

void DeviceLink::resume()
{
    if (!m_suspended)
        return;

    m_suspended = false;

    if (!m_reconnectAfterUpdate) {
        setState(QStringLiteral("Idle"), tr("Disconnected"));
        return;
    }

    m_reconnectAfterUpdate = false;
    setState(QStringLiteral("Idle"), tr("Reconnecting after the update..."));

    QTimer::singleShot(kReconnectAfterUpdateMs, this, [this]() {
        if (!m_suspended && m_state == QLatin1String("Idle"))
            connectToDevice();
    });
}

// ── Отправка ──────────────────────────────────────────────────────────────────

bool DeviceLink::sendCommand(int commandId, const QJsonArray &params)
{
    QJsonObject payload;
    payload.insert(QStringLiteral("command_id"), commandId);
    payload.insert(QStringLiteral("params"), params);

    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("command"));
    object.insert(QStringLiteral("payload"), payload);
    return sendJson(object);
}

bool DeviceLink::sendData(int dataType, const QJsonArray &buffer)
{
    QJsonObject payload;
    payload.insert(QStringLiteral("data_type"), dataType);
    payload.insert(QStringLiteral("data_length"), buffer.size());
    payload.insert(QStringLiteral("data_buffer"), buffer);

    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("data"));
    object.insert(QStringLiteral("payload"), payload);
    return sendJson(object);
}

bool DeviceLink::sendJson(const QJsonObject &object)
{
    if (!connected())
        return false;

    const QString message = QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
    m_socket->sendTextMessage(message);
    emit logMessage(QStringLiteral("TX"), message);
    return true;
}

// ── Приём ─────────────────────────────────────────────────────────────────────

void DeviceLink::onTextMessage(const QString &message)
{
    emit logMessage(QStringLiteral("RX"), message);

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "DeviceLink: bad JSON:" << error.errorString();
        return;
    }

    const QJsonObject object = doc.object();
    const QString type = object.value(QStringLiteral("type")).toString();

    // Загрузчик панели: "жду прошивку"; любое другое сообщение - панель работает
    if (type == QLatin1String("bootloader")) {
        setDeviceInBootloader(true);
        m_bootloaderTimer->start();
        return;
    }
    setDeviceInBootloader(false);

    emit messageReceived(type, object.value(QStringLiteral("payload")).toObject());
}

void DeviceLink::setDeviceInBootloader(bool inBootloader)
{
    if (inBootloader == m_deviceInBootloader)
        return;
    m_deviceInBootloader = inBootloader;
    if (!inBootloader)
        m_bootloaderTimer->stop();
    emit deviceInBootloaderChanged();
}

void DeviceLink::setState(const QString &state, const QString &statusText)
{
    if (m_state == state && m_statusText == statusText)
        return;
    m_state = state;
    m_statusText = statusText;
    emit stateChanged();
}
