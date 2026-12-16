pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Сервис» -> «Моточасы»: что показывает панель, источник, значения, запись и обнуление по паролю.
//   Источник - черновик DeviceConfig, в панель - «Отправить» / «Сохранить в панель» (левое меню).
//   Запись / обнуление - сразу, по паролю (пароль проверяет панель). Опрос, тексты,
//   подтверждение обнуления - C++ (backend/Motohours).
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    // Пока вкладка открыта - моточасы опрашиваются раз в секунду
    Binding {
        target: Motohours
        property: "active"
        value: root.visible
    }

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 120)
        spacing: Theme.plateGap

        PlateGroup {
            title: qsTr("Engine hours on the dash")
            RowLayout {
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: Motohours.displayText
                    color: Theme.text
                    font.pixelSize: 30
                    font.bold: true
                }
                Text {
                    text: qsTr("source: %1").arg(DeviceConfig.motoSourceText)
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                }
            }
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Show on the dash")
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: DeviceConfig.draftMotoSource
                    options: [
                        { text: qsTr("Dash (own)"), value: 0 },
                        { text: qsTr("ABIT (CAN)"), value: 1 },
                        { text: qsTr("rusEFI (later)"), value: 2, enabled: false }
                    ]
                    onChosen: (v) => DeviceConfig.draftMotoSource = v
                }
            }
        }

        PlateGroup {
            title: qsTr("Values")
            tip: qsTr("Own engine hours count while the engine runs and speed up with RPM: up to 1000 rpm ×1.0, 3000 ×1.5, 5000 and above ×2.0.")
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("Own (dash)")
                value: Motohours.internalText
            }
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("Current counting rate")
                value: Motohours.rateText
            }
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("ABIT: since power-on")
                value: Motohours.abitEngineText
            }
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("ABIT: engine hours (ECU counter)")
                value: Motohours.abitTotalText
            }
        }

        PlateGroup {
            title: qsTr("Change own engine hours")
            tip: qsTr("Written to the dash at once by password; the dash checks the password.")
            TextRow {
                id: passwordRow
                Layout.fillWidth: true
                label: qsTr("Password")
                password: true
                fieldWidth: 130
                validator: RegularExpressionValidator { regularExpression: /^[0-9]{0,8}$/ }
            }
            NumberRow {
                Layout.fillWidth: true
                label: qsTr("Engine hours")
                description: qsTr("Value to be written to the dash")
                descriptionTip: true
                unit: qsTr("h")
                decimals: 1
                minValue: 0
                maxValue: 999999
                value: Motohours.draftHours
                onEdited: (v) => Motohours.draftHours = v
            }
            RowLayout {
                Layout.topMargin: 6
                spacing: Theme.spacing
                MediumButton {
                    implicitWidth: Theme.buttonWidth
                    kind: ButtonBase.Accent
                    text: qsTr("Write engine hours")
                    enabled: passwordRow.currentText.length > 0 && DeviceLink.connected
                    onClicked: Motohours.writeDraft(passwordRow.currentText)
                }
                MediumButton {
                    implicitWidth: Theme.buttonWidth
                    kind: ButtonBase.Danger
                    text: Motohours.resetArmed ? qsTr("Really reset?") : qsTr("Reset")
                    enabled: passwordRow.currentText.length > 0 && DeviceLink.connected
                    onClicked: Motohours.resetPressed(passwordRow.currentText)
                }
            }
            Text {
                Layout.fillWidth: true
                visible: text !== ""
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSmall
                color: Motohours.lastOk ? Theme.ok : Theme.error
                text: Motohours.statusText
            }
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:860;width:1260}
}
##^##*/
