import QtQuick
import QtQuick.Layouts

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает widgets/Gauge.qml
// (шкала-картинка + дуга C++ GaugeArc). Здесь - упрощённый вид того же размера и с теми же свойствами.
Item {
    id: root
    property string title: ""
    property real value: 0
    property real min: 0
    property real max: 100
    property real step: 0
    property string unit: ""
    property int decimals: 1
    property bool valid: true
    property bool substitute: false
    property string note: ""

    implicitWidth: 270
    implicitHeight: 300
    readonly property real s: Math.min(width, height - 30)
    readonly property real frac: Math.max(0, Math.min(1, (value - min) / Math.max(1e-9, max - min)))

    Text {
        id: head
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.title
        color: "#C9D1D9"
        font.pixelSize: 16
        font.bold: true
    }
    Item {
        anchors.top: head.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        width: root.s
        height: root.s
        GaugeArc {
            anchors.fill: parent
            start: -135
            sweep: 270
            radius: root.s / 2 - 30
            thickness: 2
            color: "#4B5A64"
        }
        GaugeArc {
            anchors.fill: parent
            start: -135
            sweep: root.valid ? 270 * root.frac : 0
            radius: root.s / 2 - 40
            thickness: 18
            color: root.substitute ? "#E0A040" : "#2E6A86"
        }
        Rectangle {
            anchors.centerIn: parent
            width: root.s * 0.55
            height: width
            radius: width / 2
            color: "#2A3540"
            Column {
                anchors.centerIn: parent
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.valid ? Number(root.value).toFixed(root.decimals) : "—"
                    color: "#E6EDF3"
                    font.pixelSize: 30
                    font.bold: true
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.unit
                    color: "#93A1AD"
                    font.pixelSize: 20
                }
            }
        }
    }
}
