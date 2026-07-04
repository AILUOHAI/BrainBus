import QtQuick
import QtQuick.Controls


Item {
    id: root
    width: 900
    height: 520

    property int calibIndex: 0
    property var fuelCalValues: []

    Rectangle {
        opacity: 0.825
        anchors.fill: parent
        radius: 8
        color: "#20252B"
        border.width: 1
        border.color: "#2C353D"
    }

    // ── Левое меню ────────────────────────────────────────────────────────────
    Rectangle {
        id: leftMenu
        width: 202
        radius: 6
        color: "#1A1F24"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.topMargin: 8
        anchors.bottomMargin: 8

        Text {
            text: "Calibrations"
            color: "#E7ECEF"
            font.pixelSize: 28
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.leftMargin: 12
            anchors.topMargin: 16
        }

        Column {
            height: 169
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            anchors.topMargin: 64
            spacing: 8

            MenuButton {
                width: leftMenu.width - 24
                text: "Fuel level"
                selected: root.calibIndex === 0
                onClicked: root.calibIndex = 0
            }

            MenuButton {
                width: leftMenu.width - 24
                text: "Oil level"
                selected: root.calibIndex === 1
                onClicked: root.calibIndex = 1
            }

            MenuButton {
                width: leftMenu.width - 24
                text: "Pressure"
                selected: root.calibIndex === 2
                onClicked: root.calibIndex = 2
            }
        }

    }

    // ── Контент ───────────────────────────────────────────────────────────────

    Item {
        id: item1
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 216
        anchors.rightMargin: 8
        anchors.topMargin: 8
        anchors.bottomMargin: 8

        Item {
            anchors.fill: parent
            visible: root.calibIndex === 1   // переключатель вкладок: 0 – топливо, 1 – масло

            Table2DPage {
                anchors.fill: parent
                anchors.margins: 16
                anchors.leftMargin: 0
                anchors.rightMargin: 0
                anchors.topMargin: 0
                anchors.bottomMargin: 0

                title:      "Oil level"
                xAxisLabel: "V (0-5)"
                yAxisLabel: "Литры"

                xMin: 0
                xMax: 10
                yMin: 0
                yMax: 15

                // из команды 34 oilLevel уже разделён на 100 в ConnectionManager
                rawX:   ConnectionManager.oilLevel
                values: ConnectionManager.oilCalTable

                dataReady: true

             //   dataReady: ConnectionManager.oilCalTable
             //              && ConnectionManager.oilCalTable.length > 0

                onReadRequested:         ConnectionManager.requestOilCalibration()
                onSendRequested: (v) =>  ConnectionManager.applyOilCalibration(v)
                onSaveRequested:         ConnectionManager.saveOilCalibration()
            }
        }

        Item {
            x: 412
            y: 16
            anchors.fill: parent
            visible: root.calibIndex === 2

            Connections {
                target: ConnectionManager

                // когда бэкенд получил новую таблицу калибровки топлива
                function onFuelCalTableChanged() {
                            console.log("fuelCalTable changed, length =",
                                        ConnectionManager.fuelCalTable.length)
                            console.log("fuelCalTable data =",
                                        ConnectionManager.fuelCalTable)
                        }
            }

            Table2DPage {
                anchors.fill: parent
                anchors.margins: 16
                anchors.leftMargin: 0
                anchors.rightMargin: 0
                anchors.topMargin: 0
                anchors.bottomMargin: 0
                title:      "Pressure"
                xAxisLabel: "V (0-5)"
                yAxisLabel: "Бар"
                xMin: 0
                xMax: 5
                yMin: 0
                yMax: 10
                rawX:   0

               // rawX:   3

                    dataReady: false
                 //   values: [0,50,100,150,200,250,300,350,400,450,500,550,600,650,700,750]

               // onReadRequested:         ConnectionManager.requestFuelCalibration()
               // onSendRequested: (v) =>  ConnectionManager.applyFuelCalibration(v)


               // onSaveRequested:         ConnectionManager.saveFuelCalibration()
             }

        }

        Item {
            x: 412
            y: 16
            anchors.fill: parent
            visible: root.calibIndex === 0



            Connections {
                target: ConnectionManager

                // когда бэкенд получил новую таблицу калибровки топлива
                function onFuelCalTableChanged() {
                            console.log("fuelCalTable changed, length =",
                                        ConnectionManager.fuelCalTable.length)
                            console.log("fuelCalTable data =",
                                        ConnectionManager.fuelCalTable)
                        }
            }

            Table2DPage {
                anchors.fill: parent
                anchors.margins: 16
                anchors.leftMargin: 0
                anchors.rightMargin: 0
                anchors.topMargin: 0
                anchors.bottomMargin: 0
                title:      "Fuel level"
                xAxisLabel: "V (0-5)"
                yAxisLabel: "Литры"
                xMin: 0
                xMax: 5
                yMin: 0
                yMax: 150
                rawX:   ConnectionManager.fuelLevel/10*1.22+0.5
                values: ConnectionManager.fuelCalTable
               // rawX:   3

                    dataReady: true
                 //   values: [0,50,100,150,200,250,300,350,400,450,500,550,600,650,700,750]

                onReadRequested:         ConnectionManager.requestFuelCalibration()
                onSendRequested: (v) =>  ConnectionManager.applyFuelCalibration(v)
                onSaveRequested:         ConnectionManager.saveFuelCalibration()

            }
        }
    }


}


