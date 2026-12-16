#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QTimer;
class QWebSocket;

// Подключение к панели через мост ESP32: WebSocket ws://host:port/ws, JSON.
//   - отправка команд  {"type":"command","payload":{"command_id":N,"params":[...]}}
//     и данных         {"type":"data","payload":{"data_type":N,...}}
//   - входящие сообщения раздаются сигналом messageReceived(type, payload),
//     каждый сервис (LiveData, Gps, ...) разбирает свои типы сам
//   - на время прошивки подключение приостанавливается (мост держит одно
//     JSON-подключение, UART занят загрузчиком) и потом восстанавливается.
// Адрес и порт запоминаются между запусками.
class DeviceLink : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // "Idle", "Connecting", "Connected", "Error", "Updating"
    Q_PROPERTY(QString state      READ state      NOTIFY stateChanged)
    Q_PROPERTY(bool    connected  READ connected  NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY hostChanged)
    Q_PROPERTY(int     port READ port WRITE setPort NOTIFY portChanged)
    // Панель в загрузчике и ждёт прошивку (прошивка была прервана): загрузчик
    // раз в секунду шлёт {"type":"bootloader"}; нет сообщения 3.5 с - false
    Q_PROPERTY(bool deviceInBootloader READ deviceInBootloader NOTIFY deviceInBootloaderChanged)

public:
    // Без аргумента по умолчанию: иначе QML создал бы свою копию singleton'а
    // вместо экземпляра из Backend (см. create())
    explicit DeviceLink(QObject *parent);

    static DeviceLink *create(QQmlEngine *, QJSEngine *);

    QString state() const      { return m_state; }
    bool    connected() const  { return m_state == QLatin1String("Connected"); }
    QString statusText() const { return m_statusText; }
    QString host() const       { return m_host; }
    int     port() const       { return m_port; }
    bool    deviceInBootloader() const { return m_deviceInBootloader; }
    void setHost(const QString &host);
    void setPort(int port);

    Q_INVOKABLE void connectToDevice();
    Q_INVOKABLE void disconnectFromDevice();

    // Для сервисов: отправить команду / таблицу (если не подключены - ничего)
    bool sendCommand(int commandId, const QJsonArray &params = {});
    bool sendData(int dataType, const QJsonArray &buffer);

    // Прошивка: закрыть подключение на время обновления / восстановить после
    void suspend();
    void resume();

signals:
    void stateChanged();
    void hostChanged();
    void portChanged();
    void deviceInBootloaderChanged();

    void messageReceived(const QString &type, const QJsonObject &payload);
    void logMessage(const QString &tag, const QString &message);

private:
    void setState(const QString &state, const QString &statusText);
    bool sendJson(const QJsonObject &object);
    void onTextMessage(const QString &message);
    void setDeviceInBootloader(bool inBootloader);

    QWebSocket *m_socket = nullptr;
    QTimer     *m_pingTimer = nullptr;
    QTimer     *m_bootloaderTimer = nullptr;   // гасит deviceInBootloader без сообщений
    bool        m_deviceInBootloader = false;

    QString m_state = QStringLiteral("Idle");
    QString m_statusText;
    QString m_host;
    int     m_port = 80;

    bool m_suspended = false;              // идёт прошивка - подключение закрыто
    bool m_reconnectAfterUpdate = false;   // были подключены до прошивки
};
