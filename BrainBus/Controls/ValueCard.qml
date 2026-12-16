import QtQuick
import QtQuick.Layouts

// Карточка показания: подпись сверху, крупное значение снизу (вкладка GPS, параметры)
Card {
    id: root

    property string label: ""
    property string value: ""
    property string unit: ""
    property color  valueColor: Theme.text
    property int    valueSize: Theme.fontLarge

    implicitWidth: 330
    implicitHeight: 76
    color: Theme.surface

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 4

        Text {
            Layout.fillWidth: true
            text: root.label
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: root.value
                color: root.valueColor
                font.family: Theme.fontFamily
                font.pixelSize: root.valueSize
                font.bold: true
            }
            Text {
                Layout.fillWidth: true
                visible: root.unit !== ""
                text: root.unit
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontLarge
            }
        }
    }
}
