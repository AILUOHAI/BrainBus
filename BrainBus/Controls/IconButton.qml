import QtQuick
import QtQuick.Templates as T

// Кнопка-значок левой полосы главного окна (вкладки, подключение).
// Картинка: icon.source. Выбранная вкладка: checked.
T.Button {
    id: control

    // меньше (владелец 2026-11-10: полоса на 20 % уже, значки меньше): было 74 / 50
    implicitWidth: 58
    implicitHeight: 58
    padding: 9
    hoverEnabled: true
    icon.width: 40
    icon.height: 40

    background: Rectangle {
        radius: Theme.radius
        antialiasing: true
        color: control.checked ? "#485C5F"
             : control.down ? Theme.buttonPressed
             : control.hovered ? Theme.buttonHover : "transparent"
        border.width: control.visualFocus ? 1 : 0
        border.color: Theme.accentBright
    }

    contentItem: Item {
        Image {
            anchors.centerIn: parent
            width: control.icon.width
            height: control.icon.height
            source: control.icon.source
            fillMode: Image.PreserveAspectFit
            opacity: control.enabled ? 1.0 : 0.45
        }
    }

    HoverHandler {
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
}
