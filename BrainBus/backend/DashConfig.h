#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class Calibration;
class DeviceConfig;
class IoConfig;
class QQmlEngine;
class QJSEngine;

// Общие действия вкладки «Конфигурация» (левое меню, как «Сохранить в ЭБУ» у GDI-8):
// одна кнопка на всё, что настраивается в панели.
//   readAll()  - прочитать конфигурацию, входы / выходы и таблицы тарировки;
//   sendAll()  - отправить изменённые настройки (DeviceConfig, IoConfig) в RAM панели
//                (таблицы тарировки уходят сами при каждой правке);
//   saveAll()  - записать в EEPROM панели всё отправленное и таблицы.
//   state      - 0 не прочитано, 1 изменено и не отправлено, 2 отправлено и не сохранено, 3 сохранено
//   active     - вкладка открыта: сервисы читают панель при открытии и после переподключения.
//
//   QML: DashConfig.saveAll(), DashConfig.stateText
class DashConfig : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool    active     READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int     state      READ state      NOTIFY changed)
    Q_PROPERTY(bool    dirty      READ dirty      NOTIFY changed)
    Q_PROPERTY(QString stateText  READ stateText  NOTIFY changed)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    Q_PROPERTY(bool    lastOk     READ lastOk     NOTIFY changed)

public:
    DashConfig(DeviceConfig *config, IoConfig *io, Calibration *calibration, QObject *parent);

    static DashConfig *create(QQmlEngine *, QJSEngine *);

    bool active() const { return m_active; }
    void setActive(bool on);

    int     state() const;
    bool    dirty() const;
    QString stateText() const;
    QString statusText() const;
    bool    lastOk() const;

    Q_INVOKABLE void readAll();
    Q_INVOKABLE void sendAll();
    Q_INVOKABLE void saveAll();

signals:
    void activeChanged();
    void changed();

private:
    DeviceConfig *m_config;
    IoConfig     *m_io;
    Calibration  *m_calibration;
    bool          m_active = false;
};
