pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls
import BrainBus.Widgets

// Вкладка «Обзор» - первая при запуске (владелец 2026-12-16: «как вкладка «Двигатель» в GDI-8, только попроще»).
// Сверху - плитки состояния: связь с ЭБУ, ошибка, которая сейчас в окне ошибок панели, детонация.
// Ниже - приборы 270×300 (как в GDI-8): обороты, зажигание, впуск, лямбда, ОЖ, масло, АКБ, топливо.
// Ещё ниже - графики за последнюю минуту (какие - галочки слева).
// Только вид - значения и история в C++: backend/LiveData (команда 34), график - widgets/LiveChart.
SectionPanel {
    id: root

    // Значения от ЭБУ верные, только когда панель на связи и ЭБУ отвечает по CAN
    readonly property bool linked: DeviceLink.connected
    readonly property bool ecu: linked && LiveData.canLink
    readonly property bool hasError: linked && LiveData.errCode !== ""

    // Плитка состояния: подпись, значение, цвет (норма - обычный текст, авария - жёлтый / красный)
    component StatusTile: Card {
        id: tile
        property string label: ""
        property string value: ""
        property string note: ""
        property color valueColor: Theme.text
        implicitWidth: 260
        implicitHeight: 92
        color: Theme.surface
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: tile.label
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: tile.value
                color: tile.valueColor
                font.family: Theme.fontFamily
                font.pixelSize: 26
                font.bold: true
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: tile.note !== ""
                text: tile.note
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
        }
    }

    // ── меню слева ──
    SectionMenu {
        title: qsTr("Overview")
        subtitle: qsTr("Live ECU data")

        SectionTitle { text: qsTr("Charts") }

        Repeater {
            model: LiveData.channels

            delegate: CheckBox {
                required property var modelData
                Layout.fillWidth: true
                text: modelData.key
                markColor: modelData.color
                checked: modelData.chart
                onToggled: LiveData.setChartVisible(modelData.key, checked)
            }
        }

        Item { Layout.fillHeight: true }
    }

    // ── справа: содержимое на подложках ──
    Flickable {
        id: page
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 10
        contentWidth: width
        contentHeight: content.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            id: content
            width: page.width - 12
            spacing: Theme.plateGap

            // ── состояние ──
            PlateGroup {
                title: qsTr("State")
                Flow {
                    Layout.fillWidth: true
                    spacing: 10
                    StatusTile {
                        label: qsTr("ECU link")
                        value: !root.linked ? "—" : LiveData.canLink ? qsTr("OK") : qsTr("No CAN")
                        valueColor: !root.linked ? Theme.textMuted : LiveData.canLink ? Theme.ok : Theme.error
                    }
                    StatusTile {
                        width: 520
                        alert: root.hasError
                        label: qsTr("Error")
                        value: !root.linked ? "—" : root.hasError ? LiveData.errCode : qsTr("None")
                        note: root.hasError ? LiveData.errText : ""
                        valueColor: !root.linked ? Theme.textMuted : root.hasError ? Theme.warning : Theme.ok
                    }
                    StatusTile {
                        label: qsTr("Knock")
                        value: root.ecu ? String(LiveData.knockCount) : "—"
                        note: root.ecu ? qsTr("events counted by the ECU") : ""
                        valueColor: !root.ecu ? Theme.textMuted : LiveData.knockCount > 0 ? Theme.warning : Theme.text
                    }
                }
            }

            // ── журнал ошибок: что видела панель (хранится в EEPROM панели, команды 79 / 80) ──
            PlateGroup {
                title: qsTr("Error log")
                tip: qsTr("Every error the dash has seen, kept in the dash memory: ECU codes, CAN loss, output faults, fuel sensor. Active ones are on top, then the latest. Engine hours - when it appeared first and last time.")

                Binding { target: ErrLog; property: "active"; value: root.visible }

                HintText {
                    Layout.fillWidth: true
                    visible: root.linked && !ErrLog.available
                    text: qsTr("The dash firmware has no error log yet - update the firmware.")
                }
                HintText {
                    Layout.fillWidth: true
                    visible: root.linked && ErrLog.available && ErrLog.total === 0 && !ErrLog.loading
                    text: qsTr("No errors recorded.")
                }

                // строки журнала
                Repeater {
                    model: ErrLog.items
                    delegate: RowLayout {
                        id: errRow
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        spacing: 14
                        StatusDot {
                            color: errRow.modelData.active ? Theme.warning : Theme.textMuted
                        }
                        Text {
                            Layout.preferredWidth: 80
                            text: errRow.modelData.code
                            color: errRow.modelData.active ? Theme.warning : Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontNormal
                            font.bold: true
                        }
                        Text {
                            Layout.fillWidth: true
                            text: errRow.modelData.text
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontNormal
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.preferredWidth: 110
                            text: errRow.modelData.active ? qsTr("active now") : ""
                            color: Theme.warning
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSmall
                        }
                        Text {
                            Layout.preferredWidth: 90
                            horizontalAlignment: Text.AlignRight
                            text: "×" + errRow.modelData.count
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSmall
                        }
                        Text {
                            Layout.preferredWidth: 260
                            horizontalAlignment: Text.AlignRight
                            text: errRow.modelData.count > 1
                                  ? qsTr("first %1 h, last %2 h").arg(Number(errRow.modelData.first).toFixed(1))
                                                                 .arg(Number(errRow.modelData.last).toFixed(1))
                                  : qsTr("at %1 h").arg(Number(errRow.modelData.last).toFixed(1))
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    spacing: 10
                    visible: root.linked && ErrLog.available
                    MediumButton {
                        text: qsTr("Refresh")
                        enabled: !ErrLog.loading
                        onClicked: ErrLog.refresh()
                    }
                    MediumButton {
                        id: clearLogBtn
                        property bool armed: false
                        enabled: ErrLog.total > 0
                        kind: armed ? ButtonBase.Danger : ButtonBase.Normal
                        text: armed ? qsTr("Really clear?") : qsTr("Clear log")
                        onClicked: {
                            if (armed) {
                                armed = false
                                ErrLog.clear()
                            } else {
                                armed = true
                                clearDisarm.restart()
                            }
                        }
                        Timer { id: clearDisarm; interval: 3000; onTriggered: clearLogBtn.armed = false }
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: ErrLog.statusText
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            // ── приборы: стандартный размер 270×300 (как «Датчики» GDI-8), ряды растут вправо ──
            PlateGroup {
                title: qsTr("Gauges")
                Flow {
                    Layout.fillWidth: true
                    spacing: 10
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Engine speed")
                        value: LiveData.rpm; min: 0; max: 8000; step: 1000
                        unit: qsTr("rpm"); decimals: 0; valid: root.ecu
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Ignition")
                        value: LiveData.ignTiming; min: -10; max: 50; step: 10
                        unit: "°"; decimals: 1; valid: root.ecu
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Intake pressure")
                        value: LiveData.map; min: 0; max: 300; step: 50
                        unit: qsTr("kPa"); decimals: 0; valid: root.ecu
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Lambda")
                        value: LiveData.afr; min: 0.6; max: 1.4; step: 0.2
                        unit: "λ"; decimals: 2; valid: root.ecu
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Coolant")
                        value: LiveData.clt; min: 0; max: 130; step: 20
                        unit: "°C"; decimals: 0; valid: root.ecu
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Oil pressure")
                        value: LiveData.oilPress; min: 0; max: 10; step: 2
                        unit: qsTr("bar"); decimals: 1; valid: root.linked
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Battery")
                        value: LiveData.battVolt; min: 8; max: 16; step: 2
                        unit: qsTr("V"); decimals: 1; valid: root.linked
                    }
                    Gauge {
                        width: 270; height: 300
                        title: qsTr("Fuel")
                        value: LiveData.fuelLevel; min: 0
                        max: DeviceConfig.tankLiters > 0 ? DeviceConfig.tankLiters : 100
                        unit: qsTr("L"); decimals: 0; valid: root.linked
                    }
                }
            }

            // ── графики за последнюю минуту ──
            Repeater {
                model: LiveData.channels
                delegate: PlateGroup {
                    id: chartPlate
                    required property var modelData
                    visible: modelData.chart
                    title: qsTr("%1 - last minute").arg(modelData.key)
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 180
                        radius: Theme.radiusSmall
                        color: Theme.plot
                        LiveChart {
                            anchors.fill: parent
                            anchors.margins: 6
                            visible: chartPlate.visible
                            samples: visible ? (LiveData.history[chartPlate.modelData.key] ?? []) : []
                            maxValue: chartPlate.modelData.max
                            lineColor: chartPlate.modelData.color
                            windowSeconds: LiveData.historySeconds
                            stepMs: LiveData.historyStepMs
                            backgroundColor: Theme.plot
                        }
                    }
                }
            }
        }
    }
}
