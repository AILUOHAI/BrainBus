import QtQuick
import QtQuick.Templates as T

// Поле ввода в стиле приложения. Рамка красная, если текст не проходит validator.
T.TextField {
    id: control

    property bool monospace: false

    implicitWidth: 130
    implicitHeight: Theme.buttonMedium
    leftPadding: 10
    rightPadding: 10

    color: Theme.text
    placeholderTextColor: Theme.textHint
    selectionColor: Theme.accent
    selectedTextColor: Theme.text
    font.family: monospace ? Theme.monoFamily : Theme.fontFamily
    font.pixelSize: Theme.fontBody
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true

    background: Rectangle {
        radius: Theme.radius
        color: Theme.field
        border.width: 1
        border.color: !control.acceptableInput ? Theme.error
                    : control.activeFocus ? Theme.borderFocus : Theme.border
    }

    // подсказка в пустом поле
    Text {
        anchors.fill: parent
        leftPadding: control.leftPadding
        rightPadding: control.rightPadding
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: control.horizontalAlignment
        visible: control.text.length === 0 && !control.activeFocus
        text: control.placeholderText
        color: control.placeholderTextColor
        font: control.font
        elide: Text.ElideRight
    }
}
