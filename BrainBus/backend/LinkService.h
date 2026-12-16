#pragma once

#include <QJsonObject>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class DeviceLink;
class QQmlEngine;
class QJSEngine;

// Основа сервисов (LiveData, Gps, DeviceConfig ...): знает подключение,
// получает все входящие сообщения и разбирает свои в handleMessage().
//
// active - вкладка сервиса открыта (в QML: Binding { target: Gps; property: "active";
// value: root.visible }). Когда вкладка открыта И есть связь, вызывается
// runningChanged(true): сервис читает данные / запускает опрос; иначе - (false).
class LinkService : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit LinkService(DeviceLink *link, QObject *parent = nullptr);

    bool active() const { return m_active; }
    void setActive(bool active);

signals:
    void activeChanged();

protected:
    DeviceLink *link() const { return m_link; }
    bool isConnected() const;
    bool isRunning() const { return m_running; }

    // type - поле "type" сообщения, payload - поле "payload"
    virtual void handleMessage(const QString &type, const QJsonObject &payload) = 0;
    // Вкладка открыта и есть связь (true) / закрыта или связи нет (false)
    virtual void runningChanged(bool running) { Q_UNUSED(running) }

private:
    void updateRunning();

    DeviceLink *m_link = nullptr;
    bool m_active = false;
    bool m_running = false;
};

// Блок настроек панели с циклом Читать / Отправить (RAM) / Сохранить (EEPROM):
// общее состояние "прочитано / сохранено / последний ответ / текст".
class SettingsBlock : public LinkService
{
    Q_OBJECT
    QML_ANONYMOUS

    Q_PROPERTY(bool    valid      READ valid      NOTIFY statusChanged)   // ответ от панели уже был
    Q_PROPERTY(bool    saved      READ saved      NOTIFY statusChanged)   // применённое = записанное в EEPROM
    Q_PROPERTY(bool    lastOk     READ lastOk     NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)

public:
    using LinkService::LinkService;

    bool    valid() const      { return m_valid; }
    bool    saved() const      { return m_saved; }
    bool    lastOk() const     { return m_lastOk; }
    QString statusText() const { return m_statusText; }

signals:
    void statusChanged();

protected:
    // Ответ панели: "status" = read / applied / saved / error, "saved", "message"
    void applyReply(const QJsonObject &payload);
    // Перед отправкой: нет подключения - сообщение и false
    bool requireConnection();
    void setStatusText(const QString &text, bool ok);

private:
    bool    m_valid = false;
    bool    m_saved = true;
    bool    m_lastOk = false;
    QString m_statusText;
};
