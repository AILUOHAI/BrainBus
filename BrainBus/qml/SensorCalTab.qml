pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls
import BrainBus.Tables
import BrainBus.Widgets

// «Датчики» -> датчик -> «Тарировка и сырые» - как у датчиков GDI-8 (SensorCalTab):
//   сверху слева «Приборы» - величина по тарировке и сырой сигнал входа (живые данные панели);
//   справа «Вход» - откуда сигнал (у топлива - источник: аналог / CAN / радио-ДУТ по RS-485);
//   у ДУТ ниже - «Датчик ДУТ» (связь, температура, батарея); тарировки у ДУТ нет - она в самом датчике;
//   «Топливный компьютер» - соседняя вкладка справа (FuelComputerTab);
//   ниже - «Тарировка»: кривая «сырой сигнал -> величина» (16 точек) в редакторе таблиц
//   BrainBus.Tables, как у GDI-8. Правка уходит в панель сразу, «Сохранить в панель» - в EEPROM.
//   Давление масла - от ЭБУ по CAN, тарировки в панели нет: только прибор.
// Узкое окно: «Вход» уходит под приборы, вкладка прокручивается, у графика - не меньше curveMinH.
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.height
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}
    readonly property int curveMinH: 460

    property string sensor: "fuel"      // fuel / oil / press

    readonly property bool fuel: sensor === "fuel"
    readonly property bool oil: sensor === "oil"
    readonly property bool press: sensor === "press"
    // источник уровня топлива, выбранный на экране (черновик) и применённый в панели
    readonly property bool canSource: DeviceConfig.draftFuelSource === 1
    readonly property bool dutSource: DeviceConfig.draftFuelSource === 2
    readonly property CalibrationTable table: fuel ? Calibration.fuel : oil ? Calibration.oil : null
    readonly property bool have: DeviceLink.connected

    // сервис Fuel опрашивается, пока открыта вкладка топлива (связь и батарея ДУТ)
    Binding { target: Fuel; property: "active"; value: root.visible && root.fuel }

    // сырой сигнал: топливо - напряжение 0..5 В или % от ЭБУ по CAN, масло - напряжение датчика
    readonly property string rawUnit: fuel && canSource ? "%" : qsTr("V")
    readonly property real rawMax: fuel ? (canSource ? 100 : 5) : 10
    // крестик на кривой - только когда в панели применён тот же источник, что выбран на экране
    // (иначе сырое значение - по другой оси)
    readonly property real raw: fuel ? (DeviceConfig.valid && !DeviceConfig.fuelSourceDirty ? LiveData.fuelLevelRaw : -1)
                              : oil ? LiveData.oilLevel : -1

    Binding {
        when: root.table !== null
        target: root.table
        property: "axisTitle"
        value: root.fuel && root.canSource ? qsTr("Level from the ECU, %") : qsTr("Sensor voltage, V")
    }
    Binding { when: root.table !== null; target: root.table; property: "axisMin"; value: 0 }
    Binding { when: root.table !== null; target: root.table; property: "axisMax"; value: root.rawMax }
    Binding { when: root.table !== null; target: root.table; property: "liveX"; value: root.have ? root.raw : -1 }
    Binding { when: root.table !== null; target: root.table; property: "liveUnit"; value: root.rawUnit }

    // шкала прибора величины - по тарировке: от наименьшего до наибольшего значения кривой
    function niceStep(span) {
        const raw = span / 8
        const p = Math.pow(10, Math.floor(Math.log(raw) / Math.LN10))
        const m = raw / p
        return (m < 1.5 ? 1 : m < 3 ? 2 : m < 7 ? 5 : 10) * p
    }
    readonly property real lo: table && table.loaded ? Math.min(0, table.zMin) : 0
    readonly property real hi: press ? 10 : table && table.loaded ? table.zMax : 100
    readonly property real scaleStep: niceStep(Math.max(1, hi - lo))
    readonly property real scaleMin: Math.floor(lo / scaleStep) * scaleStep
    readonly property real scaleMax: Math.max(scaleMin + scaleStep, Math.ceil(hi / scaleStep) * scaleStep)

    readonly property int gaugesW: (press ? 1 : 2) * Theme.gaugeWidth + (press ? 0 : Theme.gaugeGap)
    readonly property int gaugePlateW: gaugesW + 2 * Theme.platePad
    readonly property int inputPlateW: 340
    readonly property bool wide: width >= gaugePlateW + Theme.plateGap + inputPlateW
    readonly property string hint: !DeviceLink.connected ? qsTr("Connect to the dash - the instruments show live values") : ""

    ColumnLayout {
        id: col
        width: root.width
        height: Math.max(root.height, implicitHeight)
        spacing: Theme.plateGap

        // ── сверху: «Приборы» и «Вход» ──
        GridLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: implicitHeight
            Layout.fillHeight: false
            Layout.maximumHeight: implicitHeight
            columns: root.wide ? 2 : 1
            columnSpacing: Theme.plateGap
            rowSpacing: Theme.plateGap

            Plate {
                Layout.preferredWidth: root.gaugePlateW
                Layout.alignment: Qt.AlignTop
                Layout.fillHeight: root.wide
                Layout.preferredHeight: gaugeBox.implicitHeight + 2 * Theme.platePad
                ColumnLayout {
                    id: gaugeBox
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.platePad
                    spacing: 6
                    RowLayout {
                        spacing: 8
                        FormHead { text: qsTr("Instruments") }
                        InfoMark { visible: root.hint !== ""; text: root.hint }
                    }
                    RowLayout {
                        Layout.preferredHeight: Theme.gaugeHeight
                        Layout.minimumHeight: Theme.gaugeHeight
                        Layout.maximumHeight: Theme.gaugeHeight
                        spacing: Theme.gaugeGap
                        Gauge {
                            Layout.preferredWidth: Theme.gaugeWidth
                            Layout.fillHeight: true
                            title: root.fuel ? qsTr("Fuel") : root.oil ? qsTr("Oil") : qsTr("Oil pressure")
                            value: root.press ? LiveData.oilPress
                                 : root.fuel ? LiveData.fuelLevel
                                 : (root.table ? root.table.liveValue : 0)
                            min: root.scaleMin
                            max: root.scaleMax
                            step: root.scaleStep
                            unit: root.press ? qsTr("bar") : qsTr("l")
                            decimals: 1
                            valid: root.have
                        }
                        Gauge {
                            Layout.preferredWidth: Theme.gaugeWidth
                            Layout.fillHeight: true
                            visible: !root.press && !(root.fuel && root.dutSource)
                            title: root.fuel && root.canSource ? qsTr("Level from the ECU") : qsTr("Sensor voltage")
                            value: Math.max(0, root.raw)
                            min: 0
                            max: root.rawMax
                            step: root.rawMax >= 100 ? 10 : root.rawMax >= 10 ? 1 : 0.5
                            unit: root.rawUnit
                            decimals: root.rawMax >= 100 ? 0 : 2
                            valid: root.have && root.raw >= 0
                        }
                    }
                }
            }

            // вход: откуда сигнал
            Plate {
                Layout.fillWidth: root.wide
                Layout.preferredWidth: root.wide ? -1 : root.gaugePlateW
                Layout.minimumWidth: root.wide ? root.inputPlateW : 0
                Layout.alignment: Qt.AlignTop
                Layout.fillHeight: root.wide
                Layout.preferredHeight: inputBox.implicitHeight + 2 * Theme.platePad
                ColumnLayout {
                    id: inputBox
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.platePad
                    spacing: 8

                    FormHead { text: qsTr("Input") }

                    // топливо: источник уровня (уходит в панель «Отправить» / «Сохранить в панель»)
                    Text {
                        visible: root.fuel
                        text: qsTr("Level source")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                    }
                    DropDown {
                        Layout.fillWidth: true
                        visible: root.fuel
                        options: [
                            { text: qsTr("Analog sensor 0-5 V"), value: 0 },
                            { text: qsTr("CAN: level from the ECU, %"), value: 1 },
                            { text: qsTr("RS-485: radio fuel sensor (DUT)"), value: 2 }
                        ]
                        value: DeviceConfig.draftFuelSource
                        onChosen: (v) => DeviceConfig.draftFuelSource = v
                        InfoTip {
                            title: qsTr("Level source")
                            text: qsTr("The curve is one for the analog sensor and CAN: after changing the source calibrate it again. A radio fuel sensor (DUT) sends ready litres through the PRS receiver - its calibration is stored in the sensor itself. The change goes to the dash with «Send» or «Save to dash».")
                        }
                    }
                    HintText {
                        Layout.fillWidth: true
                        visible: root.fuel && DeviceConfig.fuelSourceDirty
                        color: Theme.warning
                        wrapMode: Text.WordWrap
                        text: qsTr("The source is changed but not sent to the dash yet")
                    }

                    // топливо: объём бака - от него проценты для стрелки и полоски бака
                    NumberRow {
                        Layout.fillWidth: true
                        visible: root.fuel
                        onPlate: true
                        label: qsTr("Tank volume")
                        description: qsTr("0 - the largest value of the calibration curve")
                        descriptionTip: true
                        unit: qsTr("l")
                        minValue: 0
                        maxValue: 5000
                        value: DeviceConfig.draftTankLiters
                        onEdited: (v) => DeviceConfig.draftTankLiters = Math.round(v)
                    }
                    HintText {
                        Layout.fillWidth: true
                        visible: root.fuel && DeviceConfig.tankLitersDirty
                        color: Theme.warning
                        wrapMode: Text.WordWrap
                        text: qsTr("The tank volume is changed but not sent to the dash yet")
                    }

                    // масло: аналоговый вход
                    Text {
                        Layout.fillWidth: true
                        visible: root.oil
                        text: qsTr("Analog input of the dash")
                        color: Theme.text
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.WordWrap
                    }
                    // давление: от ЭБУ
                    Text {
                        Layout.fillWidth: true
                        visible: root.press
                        text: qsTr("From the ECU over CAN")
                        color: Theme.text
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.WordWrap
                    }
                    HintText {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: root.press ? qsTr("The ECU sends the pressure ready: the dash has no calibration for it. The CAN protocol is in the «CAN» module.")
                            : root.fuel && root.dutSource ? qsTr("The dash finds the PRS receiver on RS-485 by itself (Modbus or LLS, any address). Recommended receiver table for Modbus: 1 fuel level, 2 fuel temperature, 3 battery and availability monitoring.")
                                         : qsTr("Calibration curve: sensor signal → litres, 16 points. Between the points - a straight line.")
                    }
                }
            }
        }

        // ── топливо: датчик ДУТ (топливный компьютер - на своей вкладке FuelComputerTab) ──
        GridLayout {
            Layout.fillWidth: true
            visible: root.fuel && root.dutSource
            columns: 1
            columnSpacing: Theme.plateGap
            rowSpacing: Theme.plateGap

            PlateGroup {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                visible: root.dutSource
                title: qsTr("DUT sensor")
                tip: qsTr("Radio fuel sensor through the PRS receiver on RS-485 (19200 8N1). The receiver is set up with the radio programmer and ASconfig. Battery and temperature come only if they are in the receiver table (Modbus) - with LLS the temperature comes always, the battery does not.")
                InfoRow { Layout.fillWidth: true; label: qsTr("Link"); value: Fuel.dutLinkText; valueColor: Fuel.dutLink ? Theme.ok : Theme.warning }
                InfoRow { Layout.fillWidth: true; label: qsTr("Receiver"); value: Fuel.dutProtoText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Last answer"); value: Fuel.dutAgeText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Fuel temperature"); value: Fuel.dutTempText }
                InfoRow { Layout.fillWidth: true; label: qsTr("Sensor battery"); value: Fuel.dutBattText; valueColor: Fuel.dutBatt === 2 ? Theme.warning : Theme.text }
            }
        }

        Item {   // давление - места под графиком нет
            Layout.fillHeight: true
            visible: root.press
        }

        // ── график тарировки «сырой сигнал -> величина» ──
        Plate {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: root.curveMinH
            Layout.preferredHeight: root.curveMinH
            visible: root.table !== null && !(root.fuel && root.dutSource)
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.platePad
                spacing: 8
                RowLayout {
                    spacing: 8
                    FormHead { text: qsTr("Calibration") }
                    InfoMark {
                        title: qsTr("Calibration curve")
                        text: qsTr("Select points with the mouse in the table or on the chart, drag a point up and down, wheel or arrows ↑/↓ - ± step. Every change goes to the dash at once; «Save to dash» writes it to the memory.")
                    }
                }
                HintText {
                    visible: root.table !== null && !root.table.loaded
                    text: DeviceLink.connected ? qsTr("Reading from the dash...") : qsTr("Connect to the dash")
                }
                CurveTableEditor {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: root.table !== null && root.table.loaded
                    model: root.table ?? Calibration.fuel
                    editable: DeviceLink.connected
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
