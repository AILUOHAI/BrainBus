pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Входы / выходы» -> «Выход»: умный ключ PA5 (BTS7002) - ток, управление, пороги, ошибки.
// Подложки: «Ток нагрузки» (полоса с порогами), «Управление», «Пороги тока», «Окно ошибок».
// Черновик - C++ (backend/IoConfig); в панель - «Отправить» / «Сохранить в панель».
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    readonly property real imin: IoConfig.minCurrent
    readonly property real imax: IoConfig.maxCurrent
    readonly property int fault: IoConfig.outFault
    readonly property var out: IoConfig.draft.out ?? ({ ctrl: 0, load: 0, delay: 100, trim: 100, err: 0 })
    readonly property real scaleMax: Math.max(imax * 1.25, 1.0)
    readonly property real cur: IoConfig.outCurrent
    readonly property bool over: cur > imax

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 120)
        spacing: Theme.plateGap

        // ── ток: полоса с порогами ──
        PlateGroup {
            title: qsTr("Load current  ·  PA5 (BTS7002)")

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                StatusDot {
                    size: 12
                    color: root.fault >= 2 ? Theme.error : IoConfig.outOn ? Theme.ok : Theme.border
                }
                Text {
                    Layout.fillWidth: true
                    text: IoConfig.outOn ? qsTr("Output on") : qsTr("Output off")
                    color: IoConfig.outOn ? Theme.ok : Theme.textMuted
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    text: qsTr("%1 A").arg(Number(root.cur).toFixed(1))
                    color: root.over ? Theme.error : Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Layout.preferredHeight: 14
                radius: Theme.radiusSmall
                color: Theme.field
                Rectangle {
                    width: Math.min(1.0, root.cur / root.scaleMax) * parent.width
                    height: parent.height
                    radius: Theme.radiusSmall
                    color: root.over ? Theme.error
                         : (IoConfig.outOn && root.cur < root.imin) ? Theme.warning : Theme.ok
                    Behavior on width { NumberAnimation { duration: 150 } }
                }
                // пороги: минимум (обрыв) и максимум (отключение)
                Rectangle {
                    visible: root.imin > 0
                    x: Math.min(1.0, root.imin / root.scaleMax) * parent.width - 1
                    y: -4; width: 2; height: parent.height + 8
                    color: Theme.warning
                }
                Rectangle {
                    x: Math.min(1.0, root.imax / root.scaleMax) * parent.width - 1
                    y: -4; width: 2; height: parent.height + 8
                    color: Theme.error
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: qsTr("min %1 A").arg(Number(root.imin).toFixed(1))
                    color: Theme.warning
                    font.pixelSize: Theme.fontSmall
                }
                Text {
                    text: qsTr("max %1 A").arg(Number(root.imax).toFixed(1))
                    color: Theme.error
                    font.pixelSize: Theme.fontSmall
                }
            }
            // ошибка выхода
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                visible: root.fault !== 0
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Error: %1").arg(IoConfig.faultText)
                          + (root.fault >= 2 ? qsTr(" - output switched off") : "")
                    color: Theme.error
                    font.pixelSize: Theme.fontBody
                    font.bold: true
                    wrapMode: Text.WordWrap
                }
                MediumButton {
                    visible: root.fault >= 2
                    kind: ButtonBase.Danger
                    text: qsTr("Reset fault")
                    onClicked: IoConfig.resetFault()
                }
            }
        }

        PlateGroup {
            title: qsTr("Control")
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Control")
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: root.out.ctrl
                    options: [
                        { text: qsTr("Off"),         value: 0 },
                        { text: qsTr("From button"), value: 1 },
                        { text: qsTr("Always on"),   value: 2 }
                    ]
                    onChosen: (v) => IoConfig.setOutput("ctrl", v)
                }
            }
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Load")
                description: qsTr("What is connected - for the error text on the dash")
                descriptionTip: true
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: root.out.load
                    options: IoConfig.loadOptions
                    onChosen: (v) => IoConfig.setOutput("load", v)
                }
            }
        }

        PlateGroup {
            title: qsTr("Current limits")
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Minimum current")
                description: qsTr("Below - “Open load” (bulb burnt out). 0 - not monitored")
                descriptionTip: true
                unit: qsTr("A"); decimals: 1; minValue: 0; maxValue: 60
                value: root.imin
                onEdited: (v) => IoConfig.setOutputCurrent("imin", v)
            }
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Maximum current")
                description: qsTr("Above - the output switches off, “Overcurrent” error")
                descriptionTip: true
                unit: qsTr("A"); decimals: 1; minValue: 0.1; maxValue: 60
                value: root.imax
                onEdited: (v) => IoConfig.setOutputCurrent("imax", v)
            }
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Trip delay")
                description: qsTr("How long the current must be out of limits (bulb inrush current)")
                descriptionTip: true
                unit: qsTr("ms"); minValue: 10; maxValue: 5000
                value: root.out.delay
                onEdited: (v) => IoConfig.setOutput("delay", Math.round(v))
            }
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Current measurement trim")
                description: qsTr("New = current × (ammeter / reading). 100 % - no correction")
                descriptionTip: true
                unit: "%"; minValue: 10; maxValue: 400
                value: root.out.trim
                onEdited: (v) => IoConfig.setOutput("trim", Math.round(v))
            }
        }

        PlateGroup {
            title: qsTr("Show in the error window")
            ToggleRow {
                Layout.fillWidth: true
                label: qsTr("Open load")
                description: qsTr("Current below the minimum")
                descriptionTip: true
                checked: (root.out.err & 1) !== 0
                onToggled: (on) => IoConfig.setErrorFlag(0, on)
            }
            ToggleRow {
                Layout.fillWidth: true
                label: qsTr("Short / overload")
                description: qsTr("The output switches off anyway, this is only a message")
                descriptionTip: true
                checked: (root.out.err & 2) !== 0
                onToggled: (on) => IoConfig.setErrorFlag(1, on)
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
