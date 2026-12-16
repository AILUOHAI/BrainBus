#pragma once

// Номера команд и типов данных протокола приложение <-> панель (через мост ESP32).
// Должны совпадать с прошивкой панели (commands.c).
namespace Protocol {

enum Command : int {
    CmdFuelTableSave    = 16,   // записать таблицу топлива в EEPROM/Flash
    CmdOilTableSave     = 17,
    CmdFuelTableRead    = 18,
    CmdOilTableRead     = 19,

    CmdMotohoursSet     = 32,   // [пароль, часы ×10]
    CmdMotohoursRead    = 33,
    CmdLiveData         = 34,
    CmdEnterBootloader  = 35,

    CmdGpsStatus        = 50,
    CmdGpsScan          = 51,
    CmdGpsApply         = 52,   // [baud, period_ms, save]

    CmdConfigRead       = 60,
    CmdConfigApply      = 61,   // [ключ, значение, ...]
    CmdConfigSave       = 62,

    CmdIoRead           = 63,
    CmdIoApply          = 64,   // [ключ, значение, ...] не больше 4 пар
    CmdIoSave           = 65,
    CmdIoResetFault     = 66,
    CmdMotohoursReset   = 67,   // [пароль]

    CmdTouchCalStart    = 68,   // калибровка сенсора: начать (провести по краям)
    CmdTouchCalStatus   = 69,   // состояние + «приложение на связи»
    CmdTouchCalApply    = 70,   // применить найденные края, записать в EEPROM
    CmdTouchCalCancel   = 71,
    CmdTouchCalDefault  = 72,   // по умолчанию, записать в EEPROM
    CmdImuZero = 73,
    CmdGpsInfo          = 74,   // MAX-M10S (UBX): точность, помехи, настройки -> gps_info
    CmdGpsSettings      = 75,   // [системы 0..3, модель движения 0..2] -> EEPROM панели и модуль
    CmdFuelInfo         = 76,   // топливный компьютер: литры, ДУТ, поездка, бензин -> fuel_info
    CmdFuelTripReset    = 77,   // сбросить поездку
    CmdFuelGrade        = 78,   // [0 авто, 1 - 92, 2 - 95, 3 - 98, 4 - 100]
    CmdErrLogRead       = 79,   // журнал ошибок: [с какой записи] -> err_log, 5 записей
    CmdErrLogClear      = 80,   // очистить журнал ошибок
};

// "data_type" таблиц калибровки (значения ×10)
enum DataType : int {
    DataFuelTable = 1,
    DataOilTable  = 2,
};

// Не больше параметров в одной команде (COMMAND_MAX_PARAMS в прошивке)
constexpr int MaxCommandParams = 8;

} // namespace Protocol
