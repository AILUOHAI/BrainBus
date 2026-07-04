import QtQuick
import QtQuick.Controls

Item {
    id: root

    // Путь выбранного файла приходит из Main.qml
    property string currentFile: ""

    // Сигналы наружу, чтобы Main.qml управлял диалогом и запуском
    signal openFileClicked()
    signal flashClicked()
    signal cancelClicked()

    property var logLines: []
    function appendLog(line) {
        var a = logLines.slice(0)
        a.push(line)
        if (a.length > 200) a.shift()
        logLines = a
    }

    Connections {
        target: FirmwareManager
        function onLogMessage(line) { root.appendLog(line) }
        function onFinished(success) {
            root.appendLog(success ? "Готово" : "Завершено с ошибкой")
        }
        function onStatusChanged() {
            // можно при желании что‑то ещё обновлять
        }
        function onProgressChanged() {
            // прогресс уже берём из FirmwareManager.progress
        }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 24
        anchors.bottomMargin: 25
        spacing: 16

        // Путь файла
        Row {
            width: parent.width
            spacing: 8

            Rectangle {
                width: parent.width - 140
                height: 32
                radius: 6
                color: "#101419"
                border.width: 1
                border.color: "#2F3B45"

                Text {
                    id: firmwarePathText
                    text: root.currentFile === "" ? "Файл не выбран" : root.currentFile
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    elide: Text.ElideMiddle
                    color: "#c8d8db"
                    font.pixelSize: 12
                }
            }

            AppButton {
                width: 120
                text: "Открыть"
                enabled: !FirmwareManager.busy
                onClicked: root.openFileClicked()
            }
        }

        // Прогресс
        Text {
            text: FirmwareManager.status
            color: "#c8d8db"
            font.pixelSize: 12
        }

        ProgressBar {
            from: 0
            to: 100
            value: FirmwareManager.progress
            width: parent.width
        }

        // Лог
        Rectangle {
            width: parent.width
            height: 180
            radius: 6
            color: "#101419"
            border.width: 1
            border.color: "#2F3B45"
            clip: true

            ListView {
                id: logView
                anchors.fill: parent
                anchors.margins: 6
                model: root.logLines
                onCountChanged: positionViewAtEnd()
                delegate: Text {
                    width: logView.width
                    text: modelData
                    color: "#c8d8db"
                    font.pixelSize: 11
                    font.family: "monospace"
                    wrapMode: Text.WrapAnywhere
                }
            }
        }

        Row {
            width: parent.width
            spacing: 8

            AppButton {
                width: (parent.width - 8) / 2
                text: FirmwareManager.busy ? "Прошивка..." : "Прошить"
                enabled: !FirmwareManager.busy && root.currentFile !== ""
                onClicked: {
                    root.appendLog("Запуск прошивки...")
                    root.flashClicked()
                }
            }

            AppButton {
                width: (parent.width - 8) / 2
                text: "Отмена"
                enabled: FirmwareManager.busy
                onClicked: root.cancelClicked()
            }
        }
    }
}