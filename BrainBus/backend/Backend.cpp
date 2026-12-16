#include "Backend.h"

#include "Calibration.h"
#include "DashConfig.h"
#include "DeviceConfig.h"
#include "DeviceLink.h"
#include "FirmwareManager.h"
#include "Fuel.h"
#include "ErrLog.h"
#include "Gps.h"
#include "IoConfig.h"
#include "LanguageManager.h"
#include "LiveData.h"
#include "Motohours.h"
#include "TouchCal.h"

Backend::Backend(QObject *parent)
    : QObject(parent)
{
    Q_ASSERT_X(!s_instance, "Backend", "only one Backend may exist");
    s_instance = this;

    // Язык - первым: сервисы задают начальные тексты (tr) в конструкторах
    m_language     = new LanguageManager(this);
    m_language->applySaved();

    m_link         = new DeviceLink(this);
    m_liveData     = new LiveData(m_link, this);
    m_calibration  = new Calibration(m_link, this);
    m_deviceConfig = new DeviceConfig(m_link, this);
    m_ioConfig     = new IoConfig(m_link, this);
    m_motohours    = new Motohours(m_link, this);
    m_touchCal     = new TouchCal(m_link, this);
    m_gps          = new Gps(m_link, this);
    m_fuel         = new Fuel(m_link, this);
    m_errLog       = new ErrLog(m_link, this);
    m_firmware     = new FirmwareManager(this);
    m_dashConfig   = new DashConfig(m_deviceConfig, m_ioConfig, m_calibration, this);

    // Прошивка идёт на тот же адрес моста, что и подключение
    m_firmware->setHost(m_link->host());
    connect(m_link, &DeviceLink::hostChanged, m_firmware,
            [this]() { m_firmware->setHost(m_link->host()); });

    // Смена языка: тексты, которые формирует C++ ("10 Гц", "1234.5 ч", названия
    // нагрузок ...), перечитываются QML по сигналам изменения
    connect(m_language, &LanguageManager::languageChanged, this, [this]() {
        emit m_gps->statusChanged();
        emit m_fuel->changed();
        emit m_errLog->changed();
        emit m_deviceConfig->configChanged();
        emit m_deviceConfig->draftChanged();
        emit m_ioConfig->draftChanged();
        emit m_ioConfig->liveChanged();
        emit m_motohours->valuesChanged();
        emit m_touchCal->valuesChanged();
        emit m_liveData->channelsChanged();
        emit m_dashConfig->changed();
    });

    // Пока идёт прошивка (или ждём решения после ошибки) - подключение на паузе
    connect(m_firmware, &FirmwareManager::sessionActiveChanged, m_link, [this]() {
        if (m_firmware->sessionActive())
            m_link->suspend();
        else
            m_link->resume();
    });
}

Backend::~Backend()
{
    s_instance = nullptr;
}
