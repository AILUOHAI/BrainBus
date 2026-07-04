import QtQuick

Item {
    id: control

    width: 180
    height: 44
    implicitWidth: 180
    implicitHeight: 44

    property string text: ""
    property bool selected: false

    property color colorBg: "#1A1F24"
    property color colorHover: "#222A31"
    property color colorPressed: "#26313A"
    property color colorSelected: "#2A343D"

    property color colorBorder: "#00000000"
    property color colorSelectedBorder: "#3B4A55"

    property color colorText: "#98A6B3"
    property color colorSelectedText: "#E7ECEF"
    property color colorDisabledText: "#66737E"

    signal clicked()

    Rectangle {
        anchors.fill: parent
        radius: 8
        border.width: 1

        color: {
            if (!control.enabled)
                return control.colorBg
            if (mouseArea.pressed)
                return control.colorPressed
            if (control.selected)
                return control.colorSelected
            if (mouseArea.containsMouse)
                return control.colorHover
            return control.colorBg
        }

        border.color: {
            if (control.selected)
                return control.colorSelectedBorder
            return control.colorBorder
        }
    }

    Text {
        anchors.centerIn: parent
        text: control.text
        color: {
            if (!control.enabled)
                return control.colorDisabledText
            return control.selected ? control.colorSelectedText : control.colorText
        }
        font.pixelSize: 16
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: control.enabled
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: control.clicked()
    }
}