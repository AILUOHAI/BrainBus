import QtQuick

Item {
    id: control
    width: 74
    height: 74


    property string iconSource: ""
    property bool checked: false

    property color colorHover: "#354043"
    property color colorPressed: "#303535"
    property color colorChecked: "#485c5f"

    signal clicked

    Rectangle {
        anchors.fill: parent
        radius: 6
        antialiasing: true
        border.width: 0

        color: control.checked
               ? control.colorChecked
               : (mouseArea.pressed
                    ? control.colorPressed
                    : (mouseArea.containsMouse ? control.colorHover : "transparent"))
    }

    Image {
        anchors.centerIn: parent
        width: 50
        height: 50
        source: control.iconSource
        fillMode: Image.PreserveAspectFit
        opacity: enabled ? 1.0 : 0.45
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: control.clicked()
    }
}