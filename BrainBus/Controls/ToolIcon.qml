import QtQuick

// Кнопка-значок панели инструментов без подписи (логгер, владелец 2026-11-13: «значками, навёл мышь -
// описание»). Цвета и тень - от шаблона ButtonBase; выбранная (checked) - залита бирюзовым.
// iconName - имя значка из resources/icons (Icons.url); tipTitle / tip - что показать при наведении.
//
//   ToolIcon { iconName: "k_play"; tipTitle: qsTr("Play"); tip: qsTr("..."); onClicked: ... }
ButtonBase {
    id: control
    property string iconName: ""
    property string tipTitle: ""
    property string tip: ""
    property bool small: false   // кнопка поменьше (компактная панель логгера)

    implicitWidth: small ? Theme.buttonMedium + 2 : Theme.buttonLarge
    implicitHeight: small ? Theme.buttonMedium + 2 : Theme.buttonLarge
    padding: 0
    leftPadding: 0
    rightPadding: 0

    contentItem: Item {
        Image {
            anchors.centerIn: parent
            width: control.small ? 22 : 26
            height: width
            sourceSize: Qt.size(52, 52)
            source: Icons.url(control.iconName)
            fillMode: Image.PreserveAspectFit
            opacity: control.enabled ? 1.0 : 0.35
        }
    }

    InfoTip {
        title: control.tipTitle
        text: control.tip
    }
}
