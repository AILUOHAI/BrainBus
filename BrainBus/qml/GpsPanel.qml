pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// Вкладка "GPS / GNSS" - экран данных приёмника. Модуль панель находит и настраивает сама
// при включении (115200 бод, UBX, 10 Гц), кнопки поиска нет (владелец 2026-12-15).
//   Приём       - есть ли решение, сколько спутников в решении / видно / слышно, HDOP, антенна
//   Положение   - время и дата (UTC), координаты, высота, скорость, курс
//   Точность    - оценка самого модуля (только MAX-M10S, UBX)
//   Помехи      - помехи, шум, усиление по MON-RF (только MAX-M10S)
//   Спутники    - сила сигнала (SNR) каждого видимого спутника: по ней видно, ловит ли антенна
//   Приёмник    - системы спутников и модель движения (только MAX-M10S), пишутся в EEPROM панели
//   Связь       - скорость порта, частота, принятые пакеты и ошибки
// Только вид - тексты и разбор ответа в C++: backend/Gps.
SectionPanel {
    id: root

    property bool showImu: false

    // Пока вкладка открыта или идёт запись, Gps опрашивает панель дважды в секунду.
    Binding {
        target: Gps
        property: "active"
        value: root.visible || Gps.recording
    }

    FileDialog {
        id: gpsLogDialog
        title: qsTr("Save GPS log")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "jsonl"
        nameFilters: [qsTr("GPS status log (*.jsonl)")]
        onAccepted: Gps.startLog(selectedFile)
    }

    // цвет системы спутников (столбики)
    function systemColor(sys) {
        switch (sys) {
        case 0: return "#4FA3E0"   // GPS
        case 1: return "#E0A040"   // BeiDou
        case 2: return "#5FC48A"   // ГЛОНАСС
        case 3: return "#B080E0"   // Galileo
        }
        return Theme.textMuted
    }

    // ── меню слева ──
    SectionMenu {
        title: qsTr("GPS / GNSS")
        subtitle: root.showImu ? qsTr("Speedometer") : qsTr("Receiver data")

        LargeButton {
            Layout.fillWidth: true
            text: qsTr("Satellites")
            checked: !root.showImu
            onClicked: root.showImu = false
        }
        LargeButton {
            Layout.fillWidth: true
            text: qsTr("IMU calibration")
            checked: root.showImu
            onClicked: root.showImu = true
        }

        Card {
            id: stateCard
            Layout.fillWidth: true
            Layout.preferredHeight: 74
            color: Theme.cardAlt

            readonly property color stateColor: Gps.fixValid ? Theme.ok
                                              : Gps.uartFound ? Theme.warning : Theme.error

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6
                RowLayout {
                    spacing: 8
                    StatusDot { color: stateCard.stateColor }
                    Text {
                        text: Gps.fixValid ? qsTr("POSITION FOUND")
                            : Gps.uartFound ? qsTr("SEARCHING") : qsTr("NO GPS")
                        color: stateCard.stateColor
                        font.pixelSize: Theme.fontNormal
                        font.bold: true
                    }
                }
                Text {
                    text: Gps.uartFound ? qsTr("In solution: %1, heard: %2").arg(Gps.satellites).arg(Gps.satsHeard)
                                        : qsTr("The module does not answer")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                }
            }
        }

        Item { Layout.fillHeight: true }

        HintText {
            Layout.fillWidth: true
            font.pixelSize: Theme.fontSmall
            text: qsTr("The dash finds and sets up the module by itself at power-up and when it reappears.")
        }
    }

    // ── справа: данные на подложках ──
    Flickable {
        id: page
        visible: !root.showImu
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 6
        contentWidth: width
        contentHeight: col.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            id: col
            width: Math.min(page.width - 12, 2 * Theme.contentMaxWidth + Theme.plateGap)
            spacing: 6

            readonly property int cellColumns: Math.max(1, Math.floor((width - 2 * Theme.platePad + 6) / 152))

            component Cell: Card {
                id: metric
                property string label
                property string value
                property color valueColor: Theme.text
                Layout.fillWidth: true
                Layout.preferredWidth: 146
                implicitHeight: 42
                color: Theme.surface

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    anchors.topMargin: 3
                    anchors.bottomMargin: 3
                    spacing: 0

                    Text {
                        Layout.fillWidth: true
                        text: metric.label
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: metric.value
                        color: metric.valueColor
                        font.pixelSize: 15
                        font.bold: true
                        elide: Text.ElideRight
                    }
                }
                HoverHandler { id: metricHover }
                ToolTip.visible: metricHover.hovered
                ToolTip.text: metric.label + "  " + metric.value
            }

            // ── приём ──
            PlateGroup {
                title: qsTr("Reception")
                tip: qsTr("In solution - satellites used for the position. Visible - the module knows they are above the horizon. Heard - their signal is received (SNR above 0). HDOP - accuracy: up to 2 good, above 5 poor.")
                GridLayout {
                    Layout.fillWidth: true
                    columns: col.cellColumns
                    columnSpacing: 6
                    rowSpacing: 4
                    Cell {
                        label: qsTr("Position")
                        value: Gps.fixText
                        valueColor: Gps.fixValid ? Theme.ok : Theme.warning
                    }
                    Cell {
                        label: qsTr("Satellites in solution")
                        value: String(Gps.satellites)
                        valueColor: Gps.fixValid ? Theme.ok : Theme.textSecondary
                    }
                    Cell {
                        label: qsTr("Visible / heard")
                        value: Gps.satsInView + " / " + Gps.satsHeard
                    }
                    Cell {
                        label: qsTr("HDOP")
                        value: Gps.fixValid ? Number(Gps.hdop).toFixed(1) : "—"
                        valueColor: Gps.hdop > 0 && Gps.hdop <= 2.5 ? Theme.ok : Theme.warning
                    }
                    Cell {
                        // MAX-M10S без схемы контроля антенны состояние не знает - не показываем
                        visible: !Gps.ubx || Gps.antenna !== "UNKNOWN"
                        label: qsTr("Antenna")
                        alert: Gps.antennaFault
                        value: Gps.antennaText
                        valueColor: Gps.antenna === "OK" ? Theme.ok
                                  : Gps.antennaFault ? Theme.error : Theme.textSecondary
                    }
                    Cell {
                        label: qsTr("Last position")
                        value: Gps.fixAgeText
                    }
                }
            }

            // ── положение и время ──
            PlateGroup {
                title: qsTr("Position and time")
                tip: qsTr("Time and date - UTC from the satellites. Course - direction of movement over the ground (shown while moving).")
                GridLayout {
                    Layout.fillWidth: true
                    columns: col.cellColumns
                    columnSpacing: 6
                    rowSpacing: 4
                    Cell {
                        label: qsTr("Time (UTC)")
                        value: Gps.ubx && Gps.utcText !== "—" ? Gps.utcText.split("  ")[1]
                                                              : (Gps.timeText !== "" ? Gps.timeText : "—")
                    }
                    Cell { label: qsTr("Date"); value: Gps.dateText !== "" ? Gps.dateText : "—" }
                    Cell {
                        Layout.columnSpan: Math.min(2, col.cellColumns)
                        label: qsTr("Coordinates")
                        value: Gps.positionText
                    }
                    Cell { label: qsTr("Altitude"); value: Gps.altitudeText }
                    Cell {
                        label: qsTr("Speed")
                        value: Gps.ubx ? Gps.preciseSpeedText : qsTr("%1 km/h").arg(Number(Gps.speedKph).toFixed(1))
                    }
                    Cell { label: qsTr("Course"); value: Gps.courseText }
                }
            }

            // ── точность (MAX-M10S) ──
            PlateGroup {
                visible: Gps.ubx
                title: qsTr("Accuracy")
                tip: qsTr("The receiver's own estimate (about 68 % of fixes are within it). Speed accuracy shows how much the speedometer can be trusted. PDOP - satellite geometry: up to 2 good, above 5 poor.")
                GridLayout {
                    Layout.fillWidth: true
                    columns: col.cellColumns
                    columnSpacing: 6
                    rowSpacing: 4
                    Cell { label: qsTr("Fix type"); value: Gps.fixTypeText; valueColor: Gps.fixTypeText === "3D" ? Theme.ok : Theme.warning }
                    Cell { label: qsTr("Horizontal"); value: Gps.hAccText }
                    Cell { label: qsTr("Vertical"); value: Gps.vAccText }
                    Cell { label: qsTr("Speed"); value: Gps.sAccText }
                    Cell { label: qsTr("Course"); value: Gps.headAccText }
                    Cell { label: qsTr("PDOP"); value: Gps.pdopText }
                }
            }

            // ── помехи (MAX-M10S, MON-RF) ──
            PlateGroup {
                visible: Gps.ubx
                title: qsTr("Interference")
                tip: qsTr("From the receiver's RF monitor. Interference - its own verdict. Noise and AGC: compare with the screen dimmed or the engine off - if they change a lot, the dash or the wiring disturbs the antenna. CW - narrow-band interference, 0 - none, 255 - strong.")
                GridLayout {
                    Layout.fillWidth: true
                    columns: col.cellColumns
                    columnSpacing: 6
                    rowSpacing: 4
                    Cell {
                        label: qsTr("Interference")
                        value: Gps.jammingText
                        alert: Gps.jamming >= 2
                        valueColor: Gps.jamming === 1 ? Theme.ok : Gps.jamming >= 2 ? Theme.error : Theme.textSecondary
                    }
                    Cell { label: qsTr("Noise"); value: Gps.noise >= 0 ? String(Gps.noise) : "—" }
                    Cell { label: qsTr("AGC"); value: Gps.agc >= 0 ? qsTr("%1 %").arg(Math.round(Gps.agc * 100 / 8191)) : "—" }
                    Cell { label: qsTr("CW"); value: Gps.cw >= 0 ? String(Gps.cw) : "—" }
                }
            }

            // ── сигналы спутников ──
            PlateGroup {
                title: qsTr("Satellite signals")
                tip: qsTr("Bar height - signal strength (SNR, dB-Hz) of each visible satellite. Above 35 - good, 25..35 - fair, below 20 - almost no reception. If all satellites are weak or there are none at all, look for interference near the antenna (display, power supplies) or an antenna fault.")

                Item {
                    id: signalPlot
                    Layout.fillWidth: true
                    Layout.preferredHeight: 170
                    readonly property real barSlot: Math.min(34, Math.max(1,
                        (width - 6 * (Gps.sats.length - 1)) / Math.max(1, Gps.sats.length)))

                    // линии 20 / 35 дБГц
                    Repeater {
                        model: [20, 35]
                        delegate: Rectangle {
                            required property int modelData
                            x: 0
                            width: parent.width
                            y: 130 - 130 * modelData / 50
                            height: 1
                            color: Theme.plateLine
                            Text {
                                anchors.right: parent.right
                                anchors.bottom: parent.top
                                text: parent.modelData
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontTiny
                            }
                        }
                    }
                    Row {
                        spacing: 6
                        Repeater {
                            model: Gps.sats
                            delegate: Item {
                                id: bar
                                required property var modelData
                                width: signalPlot.barSlot
                                height: signalPlot.height
                                Rectangle {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    y: 130 - height
                                    width: Math.min(22, Math.max(1, parent.width - 2))
                                    height: Math.max(2, 130 * Math.min(50, bar.modelData.snr) / 50)
                                    radius: Theme.radiusSmall
                                    color: bar.modelData.snr > 0 ? root.systemColor(bar.modelData.system) : Theme.border
                                    // в решении - ярко, слышен, но не в решении - бледно
                                    opacity: bar.modelData.used && bar.modelData.snr >= 20 ? 1.0 : 0.45
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    y: 134
                                    text: bar.modelData.snr > 0 ? bar.modelData.snr : "—"
                                    color: Theme.text
                                    font.pixelSize: Theme.fontTiny
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    y: 150
                                    text: bar.modelData.prn
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.fontTiny
                                }
                                HoverHandler { id: barHover }
                                ToolTip.visible: barHover.hovered
                                ToolTip.text: qsTr("%1 #%2: SNR %3 dB-Hz, elevation %4°, azimuth %5°")
                                              .arg(bar.modelData.systemName).arg(bar.modelData.prn)
                                              .arg(bar.modelData.snr).arg(bar.modelData.elevation)
                                              .arg(bar.modelData.azimuth)
                                              + (Gps.ubx ? (bar.modelData.used ? qsTr(", in solution") : qsTr(", not in solution")) : "")
                            }
                        }
                    }

                    HintText {
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 24, 420)
                        horizontalAlignment: Text.AlignHCenter
                        visible: Gps.sats.length === 0
                        text: !Gps.uartFound ? qsTr("No data from the module.")
                                             : qsTr("The module reports no visible satellites yet (after power-up without backup it can take minutes; if it lasts long - interference or antenna).")
                        wrapMode: Text.WordWrap
                    }
                }
                // подписи систем
                Row {
                    spacing: 16
                    Repeater {
                        model: [ { n: "GPS", s: 0 }, { n: "BeiDou", s: 1 }, { n: qsTr("GLONASS"), s: 2 }, { n: "Galileo", s: 3 } ]
                        delegate: Row {
                            required property var modelData
                            spacing: 6
                            Rectangle { width: 10; height: 10; radius: 2; anchors.verticalCenter: parent.verticalCenter; color: root.systemColor(parent.modelData.s) }
                            Text { text: parent.modelData.n; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
                        }
                    }
                }
            }

            // ── настройки приёмника (MAX-M10S) ──
            PlateGroup {
                id: receiverGroup
                visible: Gps.ubx
                title: qsTr("Receiver")
                tip: qsTr("Saved in the dash and set in the module at every power-up. More systems - more satellites in a river valley, but a lower update rate: the speedometer is smoothest with GPS + Galileo at 10 Hz. After changing systems the module searches for satellites again (up to a minute).")

                property int pickSystems: Gps.systems
                property int pickDyn: Gps.dynModel
                Connections {
                    target: Gps
                    function onInfoChanged() {
                        if (!Gps.settingsBusy && !applyRow.edited) {
                            receiverGroup.pickSystems = Gps.systems
                            receiverGroup.pickDyn = Gps.dynModel
                        }
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    onPlate: true
                    label: qsTr("Satellite systems")
                    description: qsTr("The rate is the most the module keeps with these systems.")
                    descriptionTip: true
                    DropDown {
                        implicitWidth: 300
                        options: Gps.systemsOptions
                        value: receiverGroup.pickSystems
                        onChosen: (v) => { receiverGroup.pickSystems = v; applyRow.edited = true }
                    }
                }
                SettingRow {
                    Layout.fillWidth: true
                    onPlate: true
                    label: qsTr("Motion model")
                    description: qsTr("How the receiver filters the movement. Automotive - for a boat on a river. Sea - assumes height near sea level and no vertical speed. Portable - module default.")
                    descriptionTip: true
                    DropDown {
                        implicitWidth: 300
                        options: Gps.dynModelOptions
                        value: receiverGroup.pickDyn
                        onChosen: (v) => { receiverGroup.pickDyn = v; applyRow.edited = true }
                    }
                }
                RowLayout {
                    id: applyRow
                    property bool edited: false
                    Layout.fillWidth: true
                    MediumButton {
                        text: Gps.settingsBusy ? qsTr("Applying...") : qsTr("Save to dash")
                        enabled: DeviceLink.connected && !Gps.settingsBusy &&
                                 (receiverGroup.pickSystems !== Gps.systems || receiverGroup.pickDyn !== Gps.dynModel)
                        onClicked: { applyRow.edited = false; Gps.applySettings(receiverGroup.pickSystems, receiverGroup.pickDyn) }
                    }
                    HintText {
                        Layout.fillWidth: true
                        text: Gps.settingsText
                        color: Gps.settingsOk ? Theme.textSecondary : Theme.error
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ── связь с модулем ──
            PlateGroup {
                title: qsTr("Module link")
                GridLayout {
                    Layout.fillWidth: true
                    columns: col.cellColumns
                    columnSpacing: 6
                    rowSpacing: 4
                    Cell {
                        label: qsTr("UART")
                        value: Gps.uartFound ? qsTr("%1 baud").arg(Gps.uartBaud) : qsTr("Not found")
                        valueColor: Gps.uartFound ? Theme.ok : Theme.warning
                    }
                    Cell { label: qsTr("Update rate"); value: Gps.rateText }
                    Cell {
                        label: Gps.ubx ? qsTr("UBX packets") : qsTr("NMEA valid")
                        value: String(Gps.ubx ? Gps.ubxFrames : Gps.nmeaOk)
                        valueColor: Theme.ok
                    }
                    Cell {
                        label: qsTr("Checksum errors")
                        value: String(Gps.ubx ? Gps.ubxBad : Gps.checksumErrors)
                        valueColor: (Gps.ubx ? Gps.ubxBad : Gps.checksumErrors) > 0 ? Theme.error : Theme.ok
                    }
                }
            }
            // ── запись в файл: для разбора поездки (скорость, точность, спутники) ──
            // Ленту строк на экране убрали (владелец 2026-12-15): смысла в ней не было.
            PlateGroup {
                title: qsTr("Recording to file")
                tip: qsTr("Writes the GPS replies from the dash to a file twice a second: speed, accuracy, satellites, interference. Use it for a test drive and send the file for analysis.")
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    MediumButton {
                        text: Gps.recording ? qsTr("Stop recording") : qsTr("Start recording")
                        onClicked: Gps.recording ? Gps.stopLog() : gpsLogDialog.open()
                    }
                    HintText {
                        Layout.fillWidth: true
                        text: Gps.logError !== "" ? qsTr("Log file error: %1").arg(Gps.logError)
                            : Gps.recording ? qsTr("Recording: %1").arg(Gps.logPath)
                            : qsTr("Not recording")
                        color: Gps.logError !== "" ? Theme.error
                             : Gps.recording ? Theme.ok : Theme.textSecondary
                        wrapMode: Text.WrapAnywhere
                    }
                }
            }
        }
    }

    Flickable {
        id: imuScroll
        visible: root.showImu
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 10
        clip: true
        contentWidth: width
        contentHeight: imuContent.implicitHeight
        flickableDirection: Flickable.VerticalFlick
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            id: imuContent
            width: imuScroll.width - 12
            spacing: Theme.plateGap
            readonly property bool have: DeviceLink.connected && Gps.imuAxes.length === 6
            GridLayout {
                Layout.fillWidth: true
                columns: imuContent.width >= 640 ? 2 : 1
                columnSpacing: Theme.plateGap
                rowSpacing: Theme.plateGap
                PlateGroup {
                    Layout.fillWidth: false
                    Layout.preferredWidth: 222
                    Layout.alignment: Qt.AlignTop | Qt.AlignLeft
                    ImuHorizon {
                        Layout.fillWidth: true
                        hasData: imuContent.have
                        roll: Gps.imuRoll
                        pitch: Gps.imuPitch
                        accelX: hasData ? Gps.imuAxes[0] : 0
                        accelY: hasData ? Gps.imuAxes[1] : 0
                    }
                }
                PlateGroup {
                    Layout.alignment: Qt.AlignTop
                    title: qsTr("IMU calibration")
                    tip: qsTr("Dash axes: X across, Y forward, Z up.")
                    RowLayout {
                        Layout.fillWidth: true
                        MediumButton {
                            text: Gps.imuZeroActive ? qsTr("Cancel") : qsTr("Set dash zero")
                            enabled: DeviceLink.connected && (Gps.imuZeroActive || Gps.imuAxes.length === 6)
                            onClicked: Gps.imuZeroActive ? Gps.cancelImuZero() : Gps.startImuZero()
                        }
                        HintText {
                            Layout.fillWidth: true
                            text: Gps.imuZeroStatus
                            wrapMode: Text.WordWrap
                        }
                    }
                    HintText {
                        Layout.fillWidth: true
                        visible: !DeviceLink.connected || Gps.imuAxes.length !== 6
                        wrapMode: Text.WordWrap
                        text: qsTr("Waiting for IMU data from the dash.")
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        MediumButton {
                            text: qsTr("Start recording")
                            enabled: !Gps.recording && DeviceLink.connected && Gps.imuAxes.length === 6
                            onClicked: gpsLogDialog.open()
                        }
                        MediumButton {
                            text: qsTr("Stop recording")
                            enabled: Gps.recording
                            onClicked: Gps.stopLog()
                        }
                    }
                    HintText {
                        Layout.fillWidth: true
                        visible: text !== ""
                        text: Gps.logError !== "" ? qsTr("Log file error: %1").arg(Gps.logError) : Gps.logPath
                        color: Gps.logError !== "" ? Theme.error : Theme.textSecondary
                        wrapMode: Text.WrapAnywhere
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        ValueCard { Layout.fillWidth: true; Layout.preferredWidth: 140; label: qsTranslate("ImuHorizon", "Roll"); value: imuContent.have ? Gps.imuRoll.toFixed(1) : "—"; unit: "°" }
                        ValueCard { Layout.fillWidth: true; Layout.preferredWidth: 140; label: qsTranslate("ImuHorizon", "Pitch"); value: imuContent.have ? Gps.imuPitch.toFixed(1) : "—"; unit: "°" }
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: width >= 460 ? 3 : 2
                        Repeater {
                            model: [qsTr("Acceleration X"), qsTr("Acceleration Y"), qsTr("Acceleration Z"),
                                    qsTr("Gyroscope X"), qsTr("Gyroscope Y"), qsTr("Gyroscope Z")]
                            delegate: ValueCard {
                                required property int index
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.preferredWidth: 146
                                label: modelData
                                unit: index < 3 ? "g" : "°/s"
                                value: DeviceLink.connected && Gps.imuAxes.length === 6
                                       ? Number(Gps.imuAxes[index]).toFixed(3) : "—"
                            }
                        }
                    }
                }
            }
            PlateGroup {
                title: qsTr("Speedometer")
                HintText {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Estimate from IMU after a stationary start. Use GNSS to correct the estimate from the first valid speed measurement.")
                }
            }
        }
    }
}
