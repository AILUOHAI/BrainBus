import QtQuick

// Значок «i» в строке/карточке: наведение (или правая кнопка) - подсказка InfoTip с подробностями.
// Для мест, где подробности не нужны на экране (пороги, фильтры): значения - в полях, остальное - здесь.
//
//   InfoMark { title: "Порог"; text: "Середина 1.000, разброс ..." }
Rectangle {
    id: root

    property string title: ""
    property string text: ""
    property string details: ""

    implicitWidth: 18
    implicitHeight: 18
    radius: 9
    color: "transparent"
    border.width: 1
    border.color: hoverTip.hovered ? Theme.accentBright : Theme.textMuted

    Text {
        anchors.centerIn: parent
        text: "i"
        color: hoverTip.hovered ? Theme.accentBright : Theme.textSecondary
        font.pixelSize: 11
        font.bold: true
    }
    HoverHandler { id: hoverTip }
    InfoTip {
        title: root.title
        text: root.text
        details: root.details
        delay: 300
    }
}
