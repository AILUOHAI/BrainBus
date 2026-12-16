import QtQuick

// Карточка - тёмный прямоугольник с рамкой, основа строк и блоков.
//   highlighted - рамка акцентом (активно, в фокусе, всё хорошо)
//   alert       - рамка ошибки
Rectangle {
    property bool highlighted: false
    property bool alert: false

    radius: Theme.radius
    color: Theme.card
    // без обводки (владелец 2026-11-10); рамка - только у ошибки и выделенной
    border.width: alert || highlighted ? 1 : 0
    border.color: alert ? Theme.errorBorder : Theme.borderFocus
}
