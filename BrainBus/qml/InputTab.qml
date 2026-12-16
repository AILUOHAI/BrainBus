pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Входы / выходы» -> «Вход 1» / «Вход 2»: функция входа, режим кнопки, активный уровень.
//   Вход 1 - PC2, вход 2 - PG14. Функция «Старт / стоп» - ниже подложка CAN-кадра,
//   «Затемнить экран» - яркость при затемнении (общая для обоих входов).
// Черновик и разбор HEX - C++ (backend/IoConfig); в панель - «Отправить» / «Сохранить в панель».
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    property int index: 0
    readonly property var cfg: (IoConfig.draft["in"] ?? [])[index] ?? ({ func: 0, mode: 0, level: 0, ind: 0 })
    readonly property bool live: index === 0 ? IoConfig.in1 : IoConfig.in2

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 120)
        spacing: Theme.plateGap

        PlateGroup {
            title: qsTr("Input %1  ·  %2").arg(root.index + 1).arg(root.index === 0 ? "PC2" : "PG14")

            SettingRow {
                Layout.fillWidth: true
                label: qsTr("State now")
                RowLayout {
                    spacing: 8
                    StatusDot { size: 12; color: root.live ? Theme.ok : Theme.border }
                    Text {
                        text: root.live ? qsTr("active") : qsTr("inactive")
                        color: root.live ? Theme.ok : Theme.textMuted
                        font.pixelSize: Theme.fontBody
                    }
                }
            }
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Function")
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: root.cfg.func
                    options: [
                        { text: qsTr("Not used"),           value: 0 },
                        { text: qsTr("Output control"),     value: 1 },
                        { text: qsTr("Dim the screen"),     value: 2 },
                        { text: qsTr("Start / Stop (CAN)"), value: 3 }
                    ]
                    onChosen: (v) => IoConfig.setInput(root.index, "func", v)
                }
            }
            SettingRow {
                Layout.fillWidth: true
                visible: root.cfg.func === 1
                label: qsTr("Button mode")
                description: qsTr("Momentary - the output is on while the button is held. Latching - one press on, the next off.")
                descriptionTip: true
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: root.cfg.mode
                    options: [
                        { text: qsTr("Momentary"), value: 0 },
                        { text: qsTr("Latching"),  value: 1 }
                    ]
                    onChosen: (v) => IoConfig.setInput(root.index, "mode", v)
                }
            }
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Active level")
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: root.cfg.level
                    options: [
                        { text: qsTr("To ground"), value: 0 },
                        { text: qsTr("+12 V"),     value: 1 }
                    ]
                    onChosen: (v) => IoConfig.setInput(root.index, "level", v)
                }
            }
            ToggleRow {
                Layout.fillWidth: true
                visible: root.cfg.func === 2
                label: qsTr("Indicator on the dash")
                description: qsTr("Backlight icon on the dash while the signal is present")
                descriptionTip: true
                checked: root.cfg.ind === 1
                onToggled: (on) => IoConfig.setInput(root.index, "ind", on ? 1 : 0)
            }
        }

        // затемнение экрана - яркость (общая для обоих входов)
        PlateGroup {
            visible: root.cfg.func === 2
            title: qsTr("Dimming")
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Dimmed brightness")
                description: qsTr("Screen brightness while the “Dim the screen” input is active. Common for both inputs.")
                descriptionTip: true
                unit: "%"
                minValue: 5
                maxValue: 100
                value: IoConfig.draft.dim ?? 100
                onEdited: (v) => IoConfig.setDim(Math.round(v))
            }
        }

        // старт / стоп - CAN-кадр (общий для обоих входов)
        PlateGroup {
            visible: root.cfg.func === 3
            title: qsTr("Start / Stop  ·  CAN frame")
            tip: qsTr("Hold the button 2 s - the start/stop CAN frame is sent 3 times with a 100 ms interval. The frame is common for both inputs.")
            TextRow {
                Layout.fillWidth: true
                label: qsTr("CAN ID")
                description: qsTr("Standard 11-bit, HEX (0x000 - 0x7FF)")
                descriptionTip: true
                fieldWidth: 120
                placeholder: "0x700"
                validator: RegularExpressionValidator { regularExpression: /^(0[xX])?[0-9A-Fa-f]{1,3}$/ }
                text: IoConfig.ssIdText
                onEdited: (t) => IoConfig.setStartStopIdText(t)
            }
            TextRow {
                Layout.fillWidth: true
                label: qsTr("Data")
                description: qsTr("HEX bytes separated by spaces, up to 8 (frame length = number of bytes)")
                descriptionTip: true
                fieldWidth: 250
                placeholder: "01 00 00 00"
                validator: RegularExpressionValidator { regularExpression: /^\s*([0-9A-Fa-f]{1,2}(\s+|$)){0,8}$/ }
                text: IoConfig.ssDataText
                onEdited: (t) => IoConfig.setStartStopDataText(t)
            }
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Frames sent")
                Text {
                    text: IoConfig.ssCount
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontBody
                }
            }
        }

        HintText {
            Layout.fillWidth: true
            visible: !IoConfig.valid
            text: DeviceLink.connected ? qsTr("Reading from the dash...") : qsTr("Connect to the dash")
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:860;width:1260}
}
##^##*/
