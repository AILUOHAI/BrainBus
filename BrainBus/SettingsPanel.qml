import QtQuick
import QtQuick.Controls

Item {
    id: root
    width: 900
    height: 520

    // 0 - Network, 1 - Language, 2 - General
    property int settingsIndex: 0

    // Фон
    Rectangle {
        anchors.fill: parent
        color: "#0F1419"
        radius: 6
    }

    // Левое меню
    Rectangle {
        id: leftMenu
        width: 220
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.topMargin: 8
        anchors.leftMargin: 8
        anchors.bottomMargin: 8
        radius: 8
        color: "#151A1F"
        border.width: 1
        border.color: "#252D34"

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            // Network
            Rectangle {
                id: networkBtn
                width: parent.width
                height: 40
                radius: 6
                color: root.settingsIndex === 0 ? "#2A5C68" : "#101419"
                border.width: 1
                border.color: "#2F3B45"

                Text {
                    anchors.centerIn: parent
                    text: "Network"
                    color: "#E7ECEF"
                    font.pixelSize: 14
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.settingsIndex = 0
                }
            }

            // Language
            Rectangle {
                id: langBtn
                width: parent.width
                height: 40
                radius: 6
                color: root.settingsIndex === 1 ? "#2A5C68" : "#101419"
                border.width: 1
                border.color: "#2F3B45"

                Text {
                    anchors.centerIn: parent
                    text: "Language"
                    color: "#E7ECEF"
                    font.pixelSize: 14
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.settingsIndex = 1
                }
            }

            // General
            Rectangle {
                id: generalBtn
                width: parent.width
                height: 40
                radius: 6
                color: root.settingsIndex === 2 ? "#2A5C68" : "#101419"
                border.width: 1
                border.color: "#2F3B45"

                Text {
                    anchors.centerIn: parent
                    text: "General"
                    color: "#E7ECEF"
                    font.pixelSize: 14
                }

                MouseArea {
                    anchors.fill: parent
                    anchors.leftMargin: 0
                    anchors.rightMargin: 0
                    anchors.topMargin: 0
                    anchors.bottomMargin: 0
                    hoverEnabled: true
                    onClicked: root.settingsIndex = 2
                }
            }
        }
    }

    // Правая область содержимого
    Rectangle {
        id: contentArea
        radius: 8
        color: "#181D22"
        anchors.left: leftMenu.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 6
        anchors.rightMargin: 8
        anchors.topMargin: 8
        anchors.bottomMargin: 8

        // ── Network ─────────────────────────────────────────────
        Item {
            anchors.fill: parent
            visible: root.settingsIndex === 0

            Text {
                text: "Wi-Fi connection"
                color: "#E7ECEF"
                font.pixelSize: 22
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 20
            }

            // IP
            Text {
                text: "IP address"
                color: "#9AA7B3"
                font.pixelSize: 14
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 78
            }

            Rectangle {
                width: 300
                height: 42
                radius: 8
                color: "#101419"
                border.width: 1
                border.color: "#2F3B45"
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 100

                TextField {
                    id: ipField
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    text: ConnectionManager.host        // читаем из бэкенда
                    color: "#E7ECEF"
                    background: null
                    placeholderText: "192.168.4.1"
                    placeholderTextColor: "#64727D"
                }
            }

            // Port
            Text {
                text: "Port"
                color: "#9AA7B3"
                font.pixelSize: 14
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 350
                anchors.topMargin: 78
            }

            Rectangle {
                width: 140
                height: 42
                radius: 8
                color: "#101419"
                border.width: 1
                border.color: "#2F3B45"
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 350
                anchors.topMargin: 100

                TextField {
                    id: portField
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    text: String(ConnectionManager.port)  // тоже из бэкенда
                    color: "#E7ECEF"
                    background: null
                    placeholderText: "80"
                    placeholderTextColor: "#64727D"
                }
            }

            // Save — только в бэкенд, без сигналов наружу
            Rectangle {
                width: 120
                height: 40
                radius: 8
                color: saveMa.containsMouse ? "#3A7080" : "#2A5C68"
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 170

                Text {
                    anchors.centerIn: parent
                    text: "💾 Save"
                    color: "#E7ECEF"
                    font.pixelSize: 15
                }

                MouseArea {
                    id: saveMa
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        ConnectionManager.setHost(ipField.text)
                        ConnectionManager.setPort(parseInt(portField.text))
                        console.log("saved:", ipField.text, portField.text)
                    }
                }
            }

            Text {
                text: ConnectionManager.statusText
                color: {
                    if (ConnectionManager.connectionState === "Connected")  return "#4FC861"
                    if (ConnectionManager.connectionState === "Error")      return "#E05050"
                    if (ConnectionManager.connectionState === "Connecting") return "#F0A830"
                    return "#596B78"
                }
                font.pixelSize: 12
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 228
            }
        }

        // ── Language ────────────────────────────────────────────
        Item {
            anchors.fill: parent
            visible: root.settingsIndex === 1

            Text {
                text: "Language"
                color: "#E7ECEF"
                font.pixelSize: 22
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 20
            }

            // здесь можешь добавить свои переключатели языка и локали
        }

        // ── General ─────────────────────────────────────────────
        Item {
            anchors.fill: parent
            visible: root.settingsIndex === 2

            Text {
                text: "General settings"
                color: "#E7ECEF"
                font.pixelSize: 22
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.topMargin: 20
            }

            // здесь общие настройки: тема, единицы измерения и т.п.
        }
    }
}