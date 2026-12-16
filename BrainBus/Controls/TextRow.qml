import QtQuick

// Строка "название + пояснение + текстовое поле" (HEX: CAN ID, байты данных, пароль).
// Формат проверяет validator; применяется по Enter или уходу фокуса -
// сигнал edited(text), значение хранит страница.
SettingRow {
    id: root

    property string text: ""
    property int    fieldWidth: 220
    property var    validator: null
    property string placeholder: ""
    property bool   password: false
    property bool   monospace: true
    // текст, который сейчас в поле (для паролей - без ожидания Enter)
    readonly property string currentText: input.text

    signal edited(string text)

    highlighted: input.activeFocus

    InputField {
        id: input
        width: root.fieldWidth
        enabled: root.enabled
        monospace: root.monospace
        validator: root.validator
        placeholderText: root.placeholder
        echoMode: root.password ? TextInput.Password : TextInput.Normal
        text: root.text

        onEditingFinished: {
            const t = text
            if (!root.password)
                text = Qt.binding(function() { return root.text })
            if (t !== root.text)
                root.edited(t)
        }
    }
}
