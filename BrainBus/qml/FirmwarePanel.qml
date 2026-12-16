pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import BrainBus.Backend
import BrainBus.Controls

// Вкладка "Прошивка": выбор пакета, прошивка панели по Wi-Fi, журнал.
// Только вид - пакет, журнал, повтор после ошибки в C++: backend/FirmwareManager.
SectionPanel {
    id: root

    FileDialog {
        id: fileDialog
        title: qsTr("Choose a firmware file")
        nameFilters: [qsTr("Firmware files (*.bin *.hex)"), qsTr("All files (*)")]
        onAccepted: FirmwareManager.setPackageUrl(selectedFile)
    }

    // После ошибки: повторить или выйти. Пока не выбрали - вкладки заблокированы,
    // связь с панелью приостановлена (FirmwareManager.sessionActive)
    MessageDialog {
        visible: FirmwareManager.failed
        autoClose: false
        danger: true
        title: qsTr("Firmware update failed")
        text: qsTr("%1\n\nThe dash may be left in the bootloader. Retry the update with the same package, or exit and restore the connection.")
              .arg(FirmwareManager.errorString)
        acceptText: qsTr("Retry")
        rejectText: qsTr("Exit")
        onAccepted: FirmwareManager.retry()
        onRejected: FirmwareManager.dismissFailure()
    }

    // ── меню слева ──
    SectionMenu {
        title: qsTr("Firmware")
        subtitle: qsTr("Dash update over Wi-Fi")

        LargeButton {
            Layout.fillWidth: true
            text: qsTr("Open file")
            enabled: !FirmwareManager.sessionActive
            onClicked: fileDialog.open()
        }

        LargeButton {
            Layout.fillWidth: true
            text: qsTr("Firmware archive")
            enabled: !FirmwareManager.sessionActive
            onClicked: {
                fileDialog.currentFolder = FirmwareManager.firmwareArchive()
                fileDialog.open()
            }
        }

        LargeButton {
            Layout.fillWidth: true
            kind: ButtonBase.Accent
            text: FirmwareManager.busy ? qsTr("Flashing...") : qsTr("Flash")
            enabled: FirmwareManager.canFlash
            onClicked: FirmwareManager.startUpdate()
        }

        LargeButton {
            Layout.fillWidth: true
            kind: ButtonBase.Danger
            text: qsTr("Cancel")
            enabled: FirmwareManager.busy
            onClicked: FirmwareManager.abort()
        }

        Item { Layout.fillHeight: true }

        HintText {
            Layout.fillWidth: true
            font.pixelSize: Theme.fontSmall
            color: FirmwareManager.busy ? Theme.warning : Theme.textMuted
            text: FirmwareManager.busy
                  ? qsTr("Do not switch off the dash while flashing. The connection to the dash is paused and will be restored after the update.")
                  : FirmwareManager.packageFlashed ? qsTr("The dash has been updated. To flash again, open the file again.")
                  : qsTr("Do not switch off the dash while flashing.")
        }
    }

    // ── справа: содержимое на подложках ──
    ColumnLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 10
        spacing: Theme.plateGap

        // ── пакет и ход прошивки ──
        PlateGroup {
            title: qsTr("Firmware package")
            Text {
                Layout.fillWidth: true
                elide: Text.ElideMiddle
                text: FirmwareManager.packagePath === "" ? qsTr("No file selected") : FirmwareManager.packagePath
                color: FirmwareManager.packagePath === "" ? Theme.textMuted : Theme.text
                font.pixelSize: Theme.fontBody
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                spacing: 12
                ProgressBar {
                    Layout.fillWidth: true
                    from: 0
                    to: 100
                    value: FirmwareManager.progress
                }
                Text {
                    text: FirmwareManager.progress + " %"
                    color: Theme.text
                    font.pixelSize: Theme.fontSmall
                }
            }
            Text {
                Layout.fillWidth: true
                text: FirmwareManager.status
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
        }

        // ── журнал: на всю оставшуюся высоту ──
        Plate {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.platePad
                spacing: 8
                FormHead { text: qsTr("Log") }
                ListView {
                    id: logView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: FirmwareManager.log
                    onCountChanged: positionViewAtEnd()
                    delegate: Text {
                        required property string modelData
                        width: logView.width
                        text: modelData
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontTiny
                        font.family: Theme.monoFamily
                        wrapMode: Text.WrapAnywhere
                    }
                }
            }
        }
    }
}
