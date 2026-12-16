import QtQuick
import QtQuick.Templates as T

// Полоса прогресса в стиле приложения
T.ProgressBar {
    id: control

    property color barColor: Theme.ok   // цвет заполнения (тест механизмов - акцент)

    implicitWidth: 200
    implicitHeight: 10

    background: Rectangle {
        radius: Theme.radiusSmall
        color: Theme.field
        border.width: 1
        border.color: Theme.border
    }

    contentItem: Item {
        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            radius: Theme.radiusSmall
            color: control.barColor
        }
    }
}
