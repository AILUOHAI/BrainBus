# Свои элементы интерфейса на C++ (рисование, мышь): модуль QML BrainBus.Widgets
#   GaugeArc + Gauge.qml - прибор (как в GDI-8: стандартный размер Theme.gaugeWidth × gaugeHeight)
#   LiveChart   - график значения за последнюю минуту
# Для дизайнера Qt Creator - упрощённые заглушки в designer/BrainBus/Widgets.

qt_add_library(BrainBusWidgets STATIC)

qt_add_qml_module(BrainBusWidgets
    URI BrainBus.Widgets
    VERSION 1.0
    SOURCES
        GaugeArc.h GaugeArc.cpp
        LiveChart.h LiveChart.cpp
    QML_FILES
        Gauge.qml
    IMPORTS BrainBus.Controls
)

target_link_libraries(BrainBusWidgets PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
)
