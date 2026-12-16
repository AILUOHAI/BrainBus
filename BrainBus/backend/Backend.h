#pragma once

#include <QJSEngine>
#include <QObject>

#include <type_traits>

class DeviceLink;
class LiveData;
class Calibration;
class DeviceConfig;
class IoConfig;
class Motohours;
class TouchCal;
class Gps;
class Fuel;
class ErrLog;
class FirmwareManager;
class LanguageManager;
class DashConfig;

// Корень C++-части приложения: создаёт и связывает все объекты.
// Создаётся в main() до движка QML (и уничтожается после него).
// В QML каждый объект - singleton модуля BrainBus.Backend:
//     import BrainBus.Backend
//     DeviceLink.connected, Gps.satellites, DeviceConfig.apply({...}) ...
class Backend : public QObject
{
public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;

    static Backend *instance() { return s_instance; }

    DeviceLink      *link() const         { return m_link; }
    LiveData        *liveData() const     { return m_liveData; }
    Calibration     *calibration() const  { return m_calibration; }
    DeviceConfig    *deviceConfig() const { return m_deviceConfig; }
    IoConfig        *ioConfig() const     { return m_ioConfig; }
    Motohours       *motohours() const    { return m_motohours; }
    TouchCal        *touchCal() const     { return m_touchCal; }
    Gps             *gps() const          { return m_gps; }
    Fuel            *fuel() const         { return m_fuel; }
    ErrLog          *errLog() const       { return m_errLog; }
    FirmwareManager *firmware() const     { return m_firmware; }
    LanguageManager *language() const     { return m_language; }
    DashConfig      *dashConfig() const   { return m_dashConfig; }

    // Отдать объект в QML как singleton: владелец - Backend, не движок QML
    template <typename T>
    static T *toQml(T *object)
    {
        // Если класс можно создать без аргументов, QML не вызовет create(),
        // а создаст свою копию - отдельную от Backend
        static_assert(!std::is_default_constructible_v<T>,
                      "QML singleton must not be default-constructible (remove '= nullptr' from parent)");
        Q_ASSERT_X(object, "Backend::toQml", "Backend must be created before QML is loaded");
        QJSEngine::setObjectOwnership(object, QJSEngine::CppOwnership);
        return object;
    }

private:
    static inline Backend *s_instance = nullptr;

    DeviceLink      *m_link = nullptr;
    LiveData        *m_liveData = nullptr;
    Calibration     *m_calibration = nullptr;
    DeviceConfig    *m_deviceConfig = nullptr;
    IoConfig        *m_ioConfig = nullptr;
    Motohours       *m_motohours = nullptr;
    TouchCal        *m_touchCal = nullptr;
    Gps             *m_gps = nullptr;
    Fuel            *m_fuel = nullptr;
    ErrLog          *m_errLog = nullptr;
    FirmwareManager *m_firmware = nullptr;
    LanguageManager *m_language = nullptr;
    DashConfig      *m_dashConfig = nullptr;
};
