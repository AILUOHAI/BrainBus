cmake_minimum_required(VERSION 3.16)

project(BrainBus VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 QuickTemplates2 WebSockets LinguistTools)

# Строки в коде - английские, перевод на русский: i18n/BrainBus_ru.ts
qt_standard_project_setup(REQUIRES 6.10
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES ru)

# Все QML-модули - в одну папку сборки, чтобы их видели Qt Creator и дизайнер
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)
# Пути для дизайнера Qt Creator:
#   <сборка>/designer - BrainBus.Controls, ссылается на исходные .qml (см. Controls/CMakeLists.txt)
#   designer/         - BrainBus.Backend / BrainBus.Widgets, заглушки C++-объектов
set(QML_IMPORT_PATH "${CMAKE_BINARY_DIR}/designer;${CMAKE_SOURCE_DIR}/designer;${QT_QML_OUTPUT_DIRECTORY}" CACHE STRING "Пути QML для Qt Creator" FORCE)
set(QT_QML_GENERATE_QMLLS_INI ON)

# ── Библиотеки ────────────────────────────────────────────────────────────────
add_subdirectory(Controls)   # BrainBus.Controls - элементы интерфейса (QML)
add_subdirectory(tables)     # BrainBus.Tables   - редакторы таблиц (общие с GDI-8)
add_subdirectory(backend)    # BrainBus.Backend  - связь с панелью, сервисы (C++)
add_subdirectory(widgets)    # BrainBus.Widgets  - свои элементы с рисованием (C++)

# ── Приложение ────────────────────────────────────────────────────────────────
qt_add_executable(appBrainBus
    src/main.cpp
)

qt_add_qml_module(appBrainBus
    URI BrainBus
    VERSION 1.0
    QML_FILES
        qml/Main.qml

        # вкладки главного окна
        qml/ParamsPanel.qml
        qml/CalibrationPanel.qml
        qml/FirmwarePanel.qml
        qml/SettingsPanel.qml
        qml/GpsPanel.qml
        qml/ImuHorizon.qml

        # вкладки модулей «Конфигурации» (как у GDI-8: модуль -> раздел -> вкладка)
        qml/SensorCalTab.qml
        qml/FuelComputerTab.qml
        qml/WarningsTab.qml
        qml/CanTab.qml
        qml/InputTab.qml
        qml/OutputTab.qml
        qml/ServiceTab.qml
        qml/TouchCalTab.qml
    RESOURCES
        resources/icons/Spu.svg
        resources/icons/actuators.svg
        resources/icons/all.svg
        resources/icons/calib.svg
        resources/icons/can.svg
        resources/icons/chip.svg
        resources/icons/device.svg
        resources/icons/errors.svg
        resources/icons/fuel.svg
        resources/icons/live.svg
        resources/icons/maps.svg
        resources/icons/params.svg
        resources/icons/sensors.svg
        resources/icons/t_apply.svg
        resources/icons/t_interp_h.svg
        resources/icons/t_interp_v.svg
        resources/icons/t_origin.svg
        resources/icons/t_sel_all.svg
        resources/icons/t_sel_brush.svg
        resources/icons/t_sel_clear.svg
        resources/icons/t_sel_lasso.svg
        resources/icons/t_sel_rect.svg
        resources/icons/t_smooth.svg
        resources/icons/t_trail.svg
        resources/icons/t_undo.svg
        resources/icons/t_view_2d.svg
        resources/icons/t_view_3d.svg
        resources/icons/t_view_reset.svg
        resources/icons/t_view_split.svg
        resources/icons/update.svg
        resources/icons/BrainBus.png
        resources/icons/param.png
        resources/icons/connect_green.png
        resources/icons/connect_red.png
        resources/icons/config.png
        resources/icons/ConfigPan.png
        resources/icons/Prog.png
        resources/images/BarBatan.png
        resources/images/Group.png
        resources/images/Fon.png
        resources/images/Shcala.png
)

target_link_libraries(appBrainBus PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    BrainBusControlsplugin
    BrainBusBackend
    BrainBusBackendplugin
    BrainBusWidgets
    BrainBusWidgetsplugin
    BrainBusTables
    BrainBusTablesplugin
)

# Переводы: цель update_translations обновляет .ts из кода,
# при сборке .qm встраиваются в ресурсы (:/i18n)
qt_add_translations(TARGETS appBrainBus
    SOURCE_TARGETS appBrainBus BrainBusControls BrainBusTables BrainBusBackend BrainBusWidgets
    TS_FILE_DIR i18n
    TS_FILE_BASE BrainBus
    LUPDATE_OPTIONS -no-obsolete -locations none)

set_target_properties(appBrainBus PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

include(GNUInstallDirs)
install(TARGETS appBrainBus
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
