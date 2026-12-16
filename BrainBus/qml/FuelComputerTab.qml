pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Датчики» -> «Уровень топлива» -> вкладка «Топливный компьютер» (справа от «Тарировки и сырых»,
// горизонтальные вкладки как у GDI-8, владелец 2026-12-16).
//   Вход: данные панели через сервис Fuel (команды 76 fuel_info / 77 сброс поездки / 78 бензин).
//   Слева «Топливный компьютер»: в баке, запас хода, поездка, расход, кнопка «Сбросить поездку».
//   Справа «Бензин»: марка топлива, хранится в панели (EEPROM).
//   Выход: сброс поездки и марка бензина уходят в панель сразу.
// Узкое окно: «Бензин» уходит под компьютер, вкладка прокручивается.
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.height
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    // топливный компьютер опрашивается, пока открыта вкладка
    Binding { target: Fuel; property: "active"; value: root.visible }

    readonly property int computerW: 520
    readonly property int gradeW: 500      // пять кнопок бензина в один ряд
    readonly property bool wide: width >= computerW + Theme.plateGap + gradeW

    ColumnLayout {
        id: col
        width: root.width
        spacing: Theme.plateGap

        GridLayout {
            Layout.fillWidth: true
            columns: root.wide ? 2 : 1
            columnSpacing: Theme.plateGap
            rowSpacing: Theme.plateGap

            PlateGroup {
                Layout.fillWidth: false
                Layout.preferredWidth: root.wide ? root.computerW : root.width
                Layout.alignment: Qt.AlignTop
                title: qsTr("Fuel computer")
                tip: qsTr("Used fuel is counted by the level (smoothed ~30 s against waves); a rise of 3 l for 30 s is a refuelling. Distance - by GPS. Range - by the consumption of the last ~2 km, until then - by the trip average. Time left - by the ECU consumption, otherwise the last ~10 min. The trip is kept in the dash memory.")
                InfoRow { Layout.fillWidth: true; label: qsTr("In the tank"); value: Fuel.levelOk ? Fuel.litersText + "  ·  " + Math.round(Fuel.percent) + " %" : Fuel.litersText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Range"); value: Fuel.rangeText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Trip: used"); value: Fuel.usedText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Trip: distance"); value: Fuel.distText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Trip: engine time"); value: Fuel.timeText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Consumption: trip average"); value: Fuel.l100Text }
                InfoRow { Layout.fillWidth: true; label: qsTr("Consumption: last 2 km"); value: Fuel.l100NowText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Per hour: now"); value: Fuel.lhText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Per hour: trip average"); value: Fuel.lhAvgText }
                RowLayout {
                    spacing: Theme.spacingSmall + 2
                    MediumButton {
                        id: resetTripBtn
                        property bool armed: false
                        implicitWidth: Theme.buttonWidth
                        kind: armed ? ButtonBase.Danger : ButtonBase.Normal
                        text: armed ? qsTr("Really reset?") : qsTr("Reset trip")
                        enabled: DeviceLink.connected && Fuel.available
                        onClicked: {
                            if (armed) {
                                armed = false
                                Fuel.resetTrip()
                            } else {
                                armed = true
                                disarm.restart()
                            }
                        }
                        Timer { id: disarm; interval: 3000; onTriggered: resetTripBtn.armed = false }
                    }
                    HintText { text: Fuel.statusText }
                }
                HintText {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    visible: !DeviceLink.connected || !Fuel.available
                    color: DeviceLink.connected ? Theme.warning : Theme.textMuted
                    text: DeviceLink.connected ? qsTr("The dash does not answer: update the dash firmware")
                                               : qsTr("Connect to the dash")
                }
            }

            PlateGroup {
                Layout.fillWidth: false
                Layout.preferredWidth: root.wide ? root.gradeW : root.width
                Layout.alignment: Qt.AlignTop
                title: qsTr("Fuel grade")
                ChoiceGroup {
                    Layout.fillWidth: true
                    buttonWidth: 80
                    options: Fuel.gradeOptions
                    value: Fuel.grade
                    enabled: DeviceLink.connected && Fuel.available
                    onChosen: (v) => Fuel.setGrade(v)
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
