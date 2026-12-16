# Редакторы таблиц: модуль QML BrainBus.Tables (общий с приложением GDI-8, см. README там:
# gdi8-ecu/app/qml/tables/README.md). Не знает, откуда данные: источник - наследник TableModel
# (у панели - backend/CalibrationTable: уровень топлива, уровень масла).
#   TableModel       - данные, выделение, операции (интерполяция, сглаживание, ±), рабочая точка
#   CurveChart       - график кривой (мышь: выделение, перетаскивание точек, колесо)
#   CurveTableEditor - 2D-таблица: строка оси X и значений + график
#   TableValueBar    - панель инструментов над таблицей (группы кнопок со значками)

set(TABLES_QML
    CurveTableEditor.qml
    TableValueBar.qml
)

qt_add_library(BrainBusTables STATIC)

qt_add_qml_module(BrainBusTables
    URI BrainBus.Tables
    VERSION 1.0
    SOURCES
        TableModel.h TableModel.cpp
        CurveChart.h CurveChart.cpp
    QML_FILES ${TABLES_QML}
    IMPORTS BrainBus.Controls
)

target_include_directories(BrainBusTables PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(BrainBusTables PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
)

# ── Импорт для дизайнера ─────────────────────────────────────────────────────
# Дизайнер Qt Creator не видит C++ (TableModel, CurveChart). Собираем ему модуль в
# <сборка>/designer/BrainBus/Tables: копии QML редакторов этой папки + заглушки C++-типов
# из designer/mocks/Tables. Копии - рядом с заглушками, чтобы CurveChart / TableModel
# нашлись (QML ищет типы модуля в своей папке). Правите редактор - здесь, копия обновится
# при следующей настройке CMake.
set(_designer_dir ${CMAKE_BINARY_DIR}/designer/BrainBus/Tables)
set(_mocks ${CMAKE_SOURCE_DIR}/designer/mocks/Tables)
set(_qmldir "module BrainBus.Tables\n")
foreach(_f IN LISTS TABLES_QML)
    configure_file(${_f} ${_designer_dir}/${_f} COPYONLY)
    get_filename_component(_name ${_f} NAME_WE)
    string(APPEND _qmldir "${_name} 1.0 ${_f}\n")
endforeach()
foreach(_f TableModel.qml CurveChart.qml)
    configure_file(${_mocks}/${_f} ${_designer_dir}/${_f} COPYONLY)
    get_filename_component(_name ${_f} NAME_WE)
    string(APPEND _qmldir "${_name} 1.0 ${_f}\n")
endforeach()
file(CONFIGURE OUTPUT ${_designer_dir}/qmldir CONTENT "${_qmldir}" @ONLY)
