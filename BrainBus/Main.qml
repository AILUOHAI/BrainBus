import QtQuick
import QtQuick.Layouts 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15
import QtQuick.Timeline 1.0
import QtDataVisualization 2.15
import QtCharts 2.15
import QtQuick.Dialogs


Window {
    id: window
    width: 1920
    height: 1080
    visible: true
    color: "#2c2f32"
    minimumHeight: 600
    minimumWidth: 800
    title: "BrainBus"
    modality: Qt.WindowModal

    property string wifiIp: "192.168.4.1"
    property string wifiPort: "80"
    property int currentIndex: 0
    property bool connected: false
    property string selectedFirmwareFile: ""

    Item {
        id: item1
        anchors.fill: parent



        BorderImage {
            id: borderImage
            anchors.fill: parent
            source: "resources/images/Fon.png"
        }

        Rectangle {
            id: sidebar
            width: 84
            opacity: 0.724
            color: "#e9171819"
            border.color: "#e7000000"
            anchors.top: parent.top
            anchors.bottom: parent.bottom

            property int buttonX: 5

            SidebarButton {
                x: sidebar.buttonX
                y: 8
                visible: true

                iconSource: ConnectionManager.connectionState === "Connected"
                            ? "resources/icons/connect_green.png"
                            : "resources/icons/connect_red.png"

                onClicked: {
                    console.log("start connect")
                    if (ConnectionManager.connectionState === "Connected")
                        ConnectionManager.disconnectFromTarget()
                    else
                        ConnectionManager.connectToTarget()
                }
            }



            SidebarButton {
                x: sidebar.buttonX
                y: 172
                iconSource: "resources/icons/param.png"
                checked: window.currentIndex === 0
                onClicked: window.currentIndex = 0
            }

            SidebarButton {
                x: sidebar.buttonX
                y: 252
                iconSource: "resources/icons/ConfigPan.png"
                checked: window.currentIndex === 1
                onClicked: window.currentIndex = 1
            }

            SidebarButton {
                x: sidebar.buttonX
                y: 332
                iconSource: "resources/icons/Prog.png"
                checked: window.currentIndex === 2
                onClicked: window.currentIndex = 2
            }

            SidebarButton {
                x: sidebar.buttonX
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                iconSource: "resources/icons/config.png"
                checked: window.currentIndex === 3
                onClicked: window.currentIndex = 3
            }

        }



        Image {
            id: group
            x: 98
            y: 15
            source: "resources/images/Group.png"
            fillMode: Image.PreserveAspectFit
        }

        SettingsPanel {
            x: 98
            y: 77
            width: 1822

            anchors.left: sidebar.right
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 6
            anchors.topMargin: 70
            anchors.rightMargin: 6
            anchors.bottomMargin: 6

            visible: window.currentIndex === 3

            // НИЧЕГО не передаём, никаких ipAddress/port, никаких onSaveNetworkSettings
        }



        CalibrationPanel {
            x: 98
            y: 77
            width: 1822
            anchors.left: sidebar.right
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 6
            anchors.topMargin: 70
            anchors.rightMargin: 6
            anchors.bottomMargin: 6
            visible: window.currentIndex === 1
        }

        FirmwarePanel {
            id: firmwarePanel
            anchors.left: sidebar.right
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            anchors.topMargin: 70
            anchors.bottomMargin: 6
            visible: window.currentIndex === 2

            currentFile: window.selectedFirmwareFile

            onOpenFileClicked: fileDialog.open()

            onFlashClicked: {
                // файл уже выбран и разобран в setPackagePath в onAccepted
                FirmwareManager.startUpdate()
            }

            onCancelClicked: FirmwareManager.abort()
        }

        ParamsPage {
            x: 1920
            y: 84
            visible: window.currentIndex === 0
            anchors.left: sidebar.right
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 6
            anchors.topMargin: 84
            anchors.rightMargin: 0
            anchors.bottomMargin: 0
        }

    }

    FileDialog {
        id: fileDialog
        title: "Выберите файл прошивки"
        nameFilters: ["Firmware files (*.bin *.hex)", "All files (*)"]
        onAccepted: {
            var path = fileDialog.selectedFile.toString()
            // убираем префикс file:///
            var cleanPath = path.replace(/^(file:\/{3})/, "")
            window.selectedFirmwareFile = cleanPath
            console.log("Выбран файл:", cleanPath)

            // ← ВОТ это было пропущено:
            FirmwareManager.setPackagePath(cleanPath)
        }
    }




}