import QtQuick

// Строка "название + пояснение + число с единицей".
// Значение применяется по Enter или при уходе фокуса, с ограничением min..max;
// изменение - сигнал edited(value), значение хранит страница.
SettingRow {
    id: root

    property string unit: ""
    property real   value: 0
    property real   minValue: 0
    property real   maxValue: 1000
    property int    decimals: 0
    property int    fieldWidth: 130

    signal edited(real value)

    highlighted: input.activeFocus

    function format(v) { return Number(v).toFixed(root.decimals) }

    InputField {
        id: input
        width: root.fieldWidth
        rightPadding: unitText.width + 16
        horizontalAlignment: TextInput.AlignRight
        enabled: root.enabled
        validator: DoubleValidator {
            bottom: root.minValue
            top: root.maxValue
            decimals: root.decimals
            notation: DoubleValidator.StandardNotation
            locale: "C"
        }

        text: root.format(root.value)

        function commit() {
            let v = parseFloat(text.replace(",", "."))
            if (isNaN(v))
                v = root.value
            v = Math.max(root.minValue, Math.min(root.maxValue, v))
            text = Qt.binding(function() { return root.format(root.value) })
            if (Math.abs(v - root.value) > 1e-9)
                root.edited(v)
        }

        onEditingFinished: commit()

        Text {
            id: unitText
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: root.unit
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
        }
    }
}
