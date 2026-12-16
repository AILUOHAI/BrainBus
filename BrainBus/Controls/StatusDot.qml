import QtQuick

// Цветная точка состояния (связь, вход активен, ошибка ...)
Rectangle {
    property int size: 10

    implicitWidth: size
    implicitHeight: size
    radius: size / 2
    color: Theme.textMuted
}
