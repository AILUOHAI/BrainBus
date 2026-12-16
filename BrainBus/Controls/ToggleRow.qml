import QtQuick

// Строка "название + пояснение + ВКЛ/ВЫКЛ".
// Состояние хранит страница: checked привязан снаружи, клик - сигнал toggled(on).
SettingRow {
    id: root

    property bool checked: false
    signal toggled(bool on)

    highlighted: checked && !onPlate   // на подложке без рамки (не «рамка в рамке»)

    SmallButton {
        width: 88
        text: root.checked ? qsTr("ON") : qsTr("OFF")
        checked: root.checked
        enabled: root.enabled
        onClicked: root.toggled(!root.checked)
    }
}
