pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// Вкладка "Настройки": сеть (адрес моста ESP32), язык интерфейса, общие.
SectionPanel {
    id: root

    property int pageIndex: 0

    readonly property var pageNames: [qsTr("Network"), qsTr("Language"), qsTr("General")]

    // ── меню слева ──
    SectionMenu {
        title: qsTr("Settings")

        Repeater {
            model: root.pageNames

            delegate: ModuleButton {
                required property int index
                required property string modelData

                Layout.fillWidth: true
                compact: true
                text: modelData
                checked: root.pageIndex === index
                onClicked: root.pageIndex = index
            }
        }

        Item { Layout.fillHeight: true }
    }

    // ── справа: содержимое на подложках ──
    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 10
        currentIndex: root.pageIndex

        // ── Сеть ──
        ColumnLayout {
            spacing: Theme.plateGap
            PlateGroup {
                Layout.fillWidth: false
                Layout.preferredWidth: Theme.contentMaxWidth + 2 * Theme.platePad + 120
                title: qsTr("Wi-Fi connection")
                tip: qsTr("Address of the ESP32 bridge in the dash. The default access point address is 192.168.4.1, port 80.")
                TextRow {
                    id: ipRow
                    Layout.fillWidth: true
                    label: qsTr("IP address")
                    text: DeviceLink.host
                    placeholder: "192.168.4.1"
                    fieldWidth: Theme.controlWidth
                }
                TextRow {
                    id: portRow
                    Layout.fillWidth: true
                    label: qsTr("Port")
                    text: String(DeviceLink.port)
                    placeholder: "80"
                    fieldWidth: 120
                    validator: IntValidator { bottom: 1; top: 65535 }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    spacing: 10
                    StatusDot {
                        color: DeviceLink.state === "Connected" ? Theme.ok
                             : DeviceLink.state === "Error" ? Theme.error
                             : DeviceLink.state === "Connecting" ? Theme.warning : Theme.textMuted
                    }
                    Text {
                        Layout.fillWidth: true
                        text: DeviceLink.statusText
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.WordWrap
                    }
                    MediumButton {
                        implicitWidth: Theme.buttonWidth
                        kind: ButtonBase.Accent
                        text: qsTr("Save")
                        onClicked: {
                            DeviceLink.host = ipRow.currentText
                            DeviceLink.port = parseInt(portRow.currentText)
                        }
                    }
                }
            }
            Item { Layout.fillHeight: true }
        }

        // ── Язык ──
        ColumnLayout {
            spacing: Theme.plateGap
            PlateGroup {
                Layout.fillWidth: false
                Layout.preferredWidth: Theme.contentMaxWidth + 2 * Theme.platePad + 120
                title: qsTr("Language")
                SettingRow {
                    Layout.fillWidth: true
                    label: qsTr("Interface language")
                    description: qsTr("The language changes immediately and is remembered.")
                    descriptionTip: true
                    DropDown {
                        implicitWidth: Theme.controlWidth
                        value: LanguageManager.language
                        options: [
                            { text: "Русский", value: "ru" },
                            { text: "English", value: "en" }
                        ]
                        onChosen: (v) => LanguageManager.language = v
                    }
                }
            }
            Item { Layout.fillHeight: true }
        }

        // ── Общие ──
        ColumnLayout {
            spacing: Theme.plateGap
            PlateGroup {
                Layout.fillWidth: false
                Layout.preferredWidth: Theme.contentMaxWidth + 2 * Theme.platePad + 120
                title: qsTr("General settings")
                HintText {
                    Layout.fillWidth: true
                    text: qsTr("Units and other general settings will be added later.")
                }
            }
            Item { Layout.fillHeight: true }
        }
    }
}
