# C++-часть приложения: модуль QML BrainBus.Backend
#   DeviceLink   - подключение к панели через мост ESP32 (WebSocket, JSON)
#   LiveData     - живые данные (команда 34)
#   Calibration  - таблицы тарировки топлива / масла (модель редактора BrainBus.Tables)
#   DeviceConfig - конфигурация панели (60/61/62)
#   DashConfig   - общие Прочитать / Отправить / Сохранить вкладки «Конфигурация»
#   IoConfig     - входы / выход (63..66)
#   Motohours    - моточасы (32/33/67)
#   TouchCal     - калибровка сенсора экрана панели (68..72)
#   Gps          - приёмник GPS (50..52)
#   Fuel         - топливный компьютер и радио-ДУТ (76..78)
#   ErrLog       - журнал ошибок панели (79, 80)
#   FirmwareManager - обновление прошивки по Wi-Fi
#   LanguageManager - язык интерфейса
# Все объекты создаёт Backend (main.cpp), в QML они - singleton'ы.
# Для дизайнера Qt Creator тот же модуль - заглушки в designer/BrainBus/Backend.

qt_add_library(BrainBusBackend STATIC)

qt_add_qml_module(BrainBusBackend
    URI BrainBus.Backend
    VERSION 1.0
    SOURCES
        Backend.h Backend.cpp
        Protocol.h
        DeviceLink.h DeviceLink.cpp
        LinkService.h LinkService.cpp
        LiveData.h LiveData.cpp
        Calibration.h Calibration.cpp
        DashConfig.h DashConfig.cpp
        DeviceConfig.h DeviceConfig.cpp
        IoConfig.h IoConfig.cpp
        Motohours.h Motohours.cpp
        TouchCal.h TouchCal.cpp
        Gps.h Gps.cpp
        Fuel.h Fuel.cpp
        ErrLog.h ErrLog.cpp
        FirmwareManager.h FirmwareManager.cpp
        LanguageManager.h LanguageManager.cpp
    DEPENDENCIES BrainBus.Tables
)

target_include_directories(BrainBusBackend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(BrainBusBackend PUBLIC
    BrainBusTables
    Qt6::Core
    Qt6::Qml
    Qt6::WebSockets
)
