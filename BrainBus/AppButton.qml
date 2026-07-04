import QtQuick

Item {
    id: control

    width: implicitWidth
    height: 32
    implicitWidth: row.implicitWidth + 28
    implicitHeight: 32

    // ── Публичный API ─────────────────────────────────────────────────────────
    property string text: ""
    property string iconSource: ""
    property bool checked: false
    property bool checkable: false

    property color colorBg:             "#2a3540"
    property color colorHover:          "#354043"
    property color colorPressed:        "#303535"
    property color colorChecked:        "#485c5f"
    property color colorBorder:         "#004a9fa5"
    property color colorText:           "#c8d8db"
    property color colorCheckedBorder:  "#6dc0c6"
    property color colorCheckedText:    "#ffffff"
    property color colorDisabledBg:     "#212b34"
    property color colorDisabledBorder: "#2d3942"
    property color colorDisabledText:   "#7f8f93"

    signal clicked()

    Rectangle {
        id: bg
        anchors.fill: parent
        radius: 6
        antialiasing: true
        border.width: 1
        opacity: control.enabled ? 1.0 : 0.9

        color: {
            if (!control.enabled)
                return control.colorDisabledBg
            if (mouseArea.pressed)
                return control.colorPressed
            if (control.checkable && control.checked)
                return control.colorChecked
            if (mouseArea.containsMouse)
                return control.colorHover
            return control.colorBg
        }

        border.color: {
            if (!control.enabled)
                return control.colorDisabledBorder
            if (control.checkable && control.checked)
                return control.colorCheckedBorder
            return control.colorBorder
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: control.iconSource !== "" ? 6 : 0

        Image {
            visible: control.iconSource !== ""
            width: 16
            height: 16
            source: control.iconSource
            fillMode: Image.PreserveAspectFit
            opacity: control.enabled ? 1.0 : 0.45
        }

        Text {
            text: control.text
            color: {
                if (!control.enabled)
                    return control.colorDisabledText
                if (control.checkable && control.checked)
                    return control.colorCheckedText
                return control.colorText
            }
            font.pixelSize: 12
            font.family: "Segoe UI"
            opacity: control.enabled ? 1.0 : 0.95
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: control.enabled
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            if (control.checkable)
                control.checked = !control.checked
            control.clicked()
        }
    }
}