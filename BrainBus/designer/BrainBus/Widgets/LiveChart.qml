import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-элемент
// widgets/LiveChart (график рисуется только в запущенном приложении).
Rectangle {
    id: root

    property var samples: []
    property real maxValue: 100
    property int windowSeconds: 60
    property int stepMs: 100
    property real lineWidth: 1.3
    property color lineColor: "#35DCC7"
    property color backgroundColor: "#0D1318"
    property color gridColor: "#253039"
    property color axisColor: "#4B5A64"
    property color textColor: "#93A1AD"

    color: backgroundColor
    border.color: gridColor

    Text {
        anchors.centerIn: parent
        text: "LiveChart (C++)"
        color: root.textColor
    }
}
