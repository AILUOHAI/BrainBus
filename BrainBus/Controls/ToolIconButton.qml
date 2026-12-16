import QtQuick

// Крупная кнопка панели инструментов (карты, кривые, логгер): значок сверху, подпись снизу.
// Цвета и тень - от шаблона ButtonBase (владелец 2026-11-10: «все кнопки - шаблонные»);
// выбранная (checked) - залита бирюзовым. iconName - имя значка из resources/icons (Icons.url).
//
//   ToolIconButton { iconName: "t_smooth"; text: qsTr("Сгладить"); onClicked: ... }
ButtonBase {
    id: control
    property string iconName: ""

    implicitWidth: Math.max(Theme.toolButtonW, label.implicitWidth + 12)
    implicitHeight: Theme.toolButtonH
    leftPadding: 4
    rightPadding: 4
    topPadding: 6
    bottomPadding: 4

    contentItem: Column {
        spacing: 3
        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 24
            height: 24
            sourceSize: Qt.size(48, 48)
            source: Icons.url(control.iconName)
            fillMode: Image.PreserveAspectFit
            opacity: control.enabled ? 1.0 : 0.4
        }
        Text {
            id: label
            anchors.horizontalCenter: parent.horizontalCenter
            text: control.text
            color: control.textColor
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
        }
    }
}
