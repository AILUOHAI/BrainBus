import QtQuick
import QtQuick.Effects

// Группа кнопок панели инструментов на своей подложке (владелец 2026-11-10: «кнопки разбить на
// группы»): сверху мелкая подпись группы («Выделение», «Правка», «Шаг», «Вид»), ниже кнопки в ряд.
//
//   ToolGroup { title: qsTr("Правка"); ToolIconButton { ... } ToolIconButton { ... } }
// compact - без подписи и с малыми полями (логгер: графикам - всё место, владелец 2026-11-18).
Item {
    id: root
    property string title: ""
    property bool compact: false
    default property alias buttons: row.data

    implicitWidth: compact ? row.implicitWidth + 12 : Math.max(row.implicitWidth, cap.implicitWidth) + 16
    implicitHeight: compact ? row.implicitHeight + 12 : cap.implicitHeight + row.implicitHeight + 18
    width: implicitWidth
    height: implicitHeight

    Rectangle {
        anchors.fill: parent
        radius: Theme.plateRadius
        color: Theme.plate
        layer.enabled: true
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: "#B0000000"
            shadowBlur: 0.6
            shadowVerticalOffset: 3
            shadowHorizontalOffset: 1
        }
    }
    Text {
        id: cap
        visible: !root.compact
        x: 10
        y: 5
        text: root.title
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontTiny
        font.bold: true
    }
    Row {
        id: row
        x: root.compact ? 6 : 8
        y: root.compact ? 6 : cap.y + cap.implicitHeight + 5
        spacing: 6
    }
}
