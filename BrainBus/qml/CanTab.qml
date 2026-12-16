pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «CAN» -> «Протокол»: связь с ЭБУ и протокол. Подложки: «Связь с ЭБУ», «Протокол», «Шина».
// Протокол - черновик DeviceConfig, в панель - «Отправить» / «Сохранить в панель» (левое меню).
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    readonly property bool canOff: DeviceConfig.canProtocol === 0
    readonly property bool linkOk: LiveData.canLink

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 120)
        spacing: Theme.plateGap

        PlateGroup {
            title: qsTr("ECU link")
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: Theme.rowHeight - 8
                spacing: 10
                StatusDot {
                    size: 12
                    color: root.canOff ? Theme.textMuted : root.linkOk ? Theme.ok : Theme.error
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.text
                    font.pixelSize: Theme.fontBody
                    text: !DeviceLink.connected ? qsTr("No connection to the dash")
                        : root.canOff ? qsTr("CAN is off")
                        : root.linkOk ? qsTr("ECU link OK")
                        : qsTr("No ECU link - frames are not arriving")
                }
                Text {
                    visible: DeviceLink.connected && !root.canOff && !root.linkOk
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                    text: qsTr("ECU values on the dash are zeroed")
                }
            }
        }

        PlateGroup {
            title: qsTr("Protocol")
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("ECU protocol")
                description: qsTr("When the protocol changes, the dash zeroes the previous ECU values. Off - ECU data is not received.")
                descriptionTip: true
                DropDown {
                    implicitWidth: Theme.controlWidth
                    value: DeviceConfig.draftCanProtocol
                    options: [
                        { text: qsTr("Off"), value: 0 },
                        { text: "rusEFI",    value: 1 },
                        { text: "ABIT",      value: 2 }
                    ]
                    onChosen: (v) => DeviceConfig.draftCanProtocol = v
                }
            }
        }

        PlateGroup {
            title: qsTr("Bus")
            SettingRow {
                Layout.fillWidth: true
                label: qsTr("Bitrate")
                description: qsTr("Bitrate selection and other CAN settings will be added later.")
                descriptionTip: true
                Text {
                    text: qsTr("500 kbit/s")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontBody
                }
            }
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:860;width:1260}
}
##^##*/
