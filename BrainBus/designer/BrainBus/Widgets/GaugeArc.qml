import QtQuick
import QtQuick.Shapes

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-элемент widgets/GaugeArc
// (дугу рисует видеокарта). Здесь - та же дуга через Shape, только для вида в дизайнере.
Shape {
    id: root
    property real start: -135
    property real sweep: 0
    property real radius: 100
    property real thickness: 20
    property color color: "#2E6A86"

    ShapePath {
        strokeColor: root.color
        strokeWidth: root.thickness
        fillColor: "transparent"
        capStyle: ShapePath.FlatCap
        PathAngleArc {
            centerX: root.width / 2
            centerY: root.height / 2
            radiusX: root.radius
            radiusY: root.radius
            startAngle: root.start - 90
            sweepAngle: root.sweep
        }
    }
}
