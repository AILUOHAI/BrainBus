import QtQuick
import QtQuick.Layouts

// Карточка счётчика: название, пояснение, число справа; ошибка (> 0) - красная рамка.
// have = false - данных нет (прочерк). isError = false - число не ошибка (без красного).
SettingRow {
    id: cnt
    property var value
    property bool isError: true
    property bool have: true
    Layout.fillWidth: true
    Layout.preferredWidth: 1
    alert: have && isError && (value ?? 0) > 0
    Text {
        text: cnt.have ? String(cnt.value ?? 0) : "—"
        color: cnt.alert ? Theme.error : Theme.text
        font.pixelSize: Theme.fontTitle
    }
}
