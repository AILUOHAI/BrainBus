import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-элемент tables/CurveChart
// (график кривой рисуется только в запущенном приложении).
Rectangle {
    property var xAxis: []
    property var values: []
    property string xTitle: ""
    property string yTitle: ""
    property int decimals: 0
    property int selFrom: -1
    property int selTo: -1
    property real cursor: -1
    property color lineColor: "#35DCC7"
    property bool dragEnabled: false
    property real snapStep: 0
    property real valueMin: 0
    property real valueMax: 100
    property bool evenX: false
    signal pointPressed(int index)
    signal pointDragged(int index)
    signal wheelStep(int steps, int index)
    signal valueDragged(int index, real delta)

    color: "#0D1117"
    border.color: "#253039"
    Text {
        anchors.centerIn: parent
        text: "CurveChart"
        color: "#4B5A64"
    }
}
