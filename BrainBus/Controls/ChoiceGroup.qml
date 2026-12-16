pragma ComponentBehavior: Bound
import QtQuick

// Выбор одного варианта из нескольких - кнопки в ряд (переносятся на новую строку,
// если не помещаются в заданную ширину; без заданной ширины - одна строка).
//   options: [{ text: "rusEFI", value: 1, enabled: true }, ...]
//   value   - выбранное значение (хранит страница)
//   compact - маленькие кнопки вместо средних
// Клик не меняет value сам - только сигнал chosen(value).
Item {
    id: root

    property var options: []
    property var value: -1
    property int buttonWidth: 110
    property bool compact: false
    property int spacing: Theme.spacingSmall + 2

    signal chosen(var value)

    implicitWidth: options.length > 0 ? options.length * (buttonWidth + spacing) - spacing : 0
    implicitHeight: flow.implicitHeight

    Flow {
        id: flow
        width: root.width
        spacing: root.spacing

        Repeater {
            model: root.options

            delegate: ButtonBase {
                required property var modelData

                width: root.buttonWidth
                implicitHeight: root.compact ? Theme.buttonSmall : Theme.buttonMedium
                fontSize: root.compact ? Theme.fontSmall : Theme.fontNormal
                leftPadding: 6
                rightPadding: 6
                text: modelData.text
                enabled: root.enabled && (modelData.enabled === undefined || modelData.enabled)
                checked: root.value === modelData.value
                onClicked: root.chosen(modelData.value)
            }
        }
    }
}
