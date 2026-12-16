import QtQuick
import QtQuick.Layouts

// Строка только для чтения: "название ........ значение"
Card {
    id: root

    property string label: ""
    property string value: ""
    property color  valueColor: Theme.text
    // на подложке (PlateGroup ставит сам): без своей карточки, тонкая линия снизу - как SettingRow
    property bool onPlate: false
    color: onPlate ? "transparent" : Theme.card

    implicitWidth: Theme.contentMaxWidth
    implicitHeight: 40

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: root.onPlate ? 0 : Theme.padding
        anchors.rightMargin: root.onPlate ? 0 : Theme.padding
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: root.label
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNormal
            elide: Text.ElideRight
        }
        Text {
            text: root.value
            color: root.valueColor
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
    }
    Rectangle {
        visible: root.onPlate
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.plateLine
    }
}
