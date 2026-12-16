#pragma once

#include "LinkService.h"

#include <QVariantList>

class QTimer;

// Журнал ошибок панели (команды 79 / 80, ответ err_log; прошивка - Core/Src/err_log.c).
//   79 [с какой записи] - страница из 5 записей (старый мост ESP32 пропускает ответы до 1 КБ),
//       приложение дочитывает страницы, пока не прочтёт total;
//   80 - очистить журнал.
// Запись: code ("P0130", "CAN", "OUT", "DUT"), text, count - сколько раз появлялась,
// first / last - моточасы первого и последнего появления, active - есть ли сейчас.
// Сначала активные, дальше свежие выше. Пока вкладка открыта - перечитывается раз в 5 с.
// Старая прошивка команду не знает и молчит - available = false, в QML подсказка.
class ErrLog : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool         available   READ available   NOTIFY changed)
    Q_PROPERTY(bool         loading     READ loading     NOTIFY changed)
    Q_PROPERTY(int          total       READ total       NOTIFY changed)
    Q_PROPERTY(int          activeCount READ activeCount NOTIFY changed)
    Q_PROPERTY(QVariantList items       READ items       NOTIFY changed)
    Q_PROPERTY(QString      statusText  READ statusText  NOTIFY changed)

public:
    explicit ErrLog(DeviceLink *link, QObject *parent = nullptr);
    static ErrLog *create(QQmlEngine *, QJSEngine *);

    bool         available() const   { return m_available; }
    bool         loading() const     { return m_loading; }
    int          total() const       { return m_items.size(); }
    int          activeCount() const;
    QVariantList items() const       { return m_items; }
    QString      statusText() const  { return m_statusText; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void clear();

signals:
    void changed();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;

private:
    void requestPage(int start);

    QTimer      *m_pollTimer = nullptr;
    bool         m_available = false;
    bool         m_loading = false;
    QVariantList m_items;       // показано
    QVariantList m_reading;     // дочитывается
    QString      m_statusText;
};
