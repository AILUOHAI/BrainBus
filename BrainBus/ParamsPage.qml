import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property double timeSec: 0

    property var enabledCharts: ({
        "RPM": true,
        "MAP": false,
        "TPS": false,
        "AFR": false,
        "CLT": false,
        "IAT": false,
        "Oil Press": false,
        "Batt Volt": false
    })

    property var history: ({
        "RPM": [],
        "MAP": [],
        "TPS": [],
        "AFR": [],
        "CLT": [],
        "IAT": [],
        "Oil Press": [],
        "Batt Volt": []
    })

    function chartNames() {
        return [
            "RPM",
            "MAP",
            "TPS",
            "AFR",
            "CLT",
            "IAT",
            "Oil Press",
            "Batt Volt"
        ]
    }

    function currentValueByName(name) {
        switch (name) {
        case "RPM":       return ConnectionManager.rpm
        case "MAP":       return ConnectionManager.map
        case "TPS":       return ConnectionManager.tps
        case "AFR":       return ConnectionManager.afr
        case "CLT":       return ConnectionManager.clt
        case "IAT":       return ConnectionManager.iat
        case "Oil Press": return ConnectionManager.oilPress
        case "Batt Volt": return ConnectionManager.battVolt
        }
        return 0
    }

    function unitByName(name) {
        switch (name) {
        case "RPM":       return "rpm"
        case "MAP":       return "kPa"
        case "TPS":       return "%"
        case "AFR":       return ""
        case "CLT":       return "°C"
        case "IAT":       return "°C"
        case "Oil Press": return "bar"
        case "Batt Volt": return "V"
        }
        return ""
    }

    function formatByName(name, value) {
        if (value === undefined || value === null)
            return "--"

        value = Number(value)

        if (name === "RPM" || name === "MAP" || name === "CLT" || name === "IAT")
            return Math.round(value).toString()

        if (name === "TPS" || name === "Oil Press" || name === "Batt Volt" || name === "AFR")
            return value.toFixed(1)

        return value.toString()
    }

    function axisMaxFor(name) {
        switch (name) {
        case "RPM":       return 8000
        case "MAP":       return 300
        case "TPS":       return 100
        case "AFR":       return 25
        case "CLT":       return 150
        case "IAT":       return 100
        case "Oil Press": return 10
        case "Batt Volt": return 18
        }
        return 100
    }

    function colorFor(name) {
        switch (name) {
        case "RPM":       return "#35DCC7"
        case "MAP":       return "#5AA9FF"
        case "TPS":       return "#F7B955"
        case "AFR":       return "#C678DD"
        case "CLT":       return "#FF6B6B"
        case "IAT":       return "#7ED957"
        case "Oil Press": return "#FF8C42"
        case "Batt Volt": return "#E6E66B"
        }
        return "#35DCC7"
    }

    function pushHistorySample(name, value) {
        if (value === undefined || value === null)
            return

        var arr = history[name] ? history[name].slice() : []
        arr.push({ "x": timeSec, "y": Number(value) })

        while (arr.length > 0 && arr[0].x < timeSec - 60)
            arr.shift()

        var h = Object.assign({}, history)
        h[name] = arr
        history = h
    }

    function toggleChart(name, enabled) {
        var map = Object.assign({}, enabledCharts)
        map[name] = enabled
        enabledCharts = map
    }

    Timer {
        id: sampleTimer
        interval: 200
        running: true
        repeat: true

        onTriggered: {
            timeSec += 0.2

            pushHistorySample("RPM", ConnectionManager.rpm)
            pushHistorySample("MAP", ConnectionManager.map)
            pushHistorySample("TPS", ConnectionManager.tps)
            pushHistorySample("AFR", ConnectionManager.afr)
            pushHistorySample("CLT", ConnectionManager.clt)
            pushHistorySample("IAT", ConnectionManager.iat)
            pushHistorySample("Oil Press", ConnectionManager.oilPress)
            pushHistorySample("Batt Volt", ConnectionManager.battVolt)
        }
    }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        Column {
            id: pageColumn
            width: root.width
            spacing: 18
            padding: 18



            Rectangle {
                width: pageColumn.width - pageColumn.padding * 2
                height: 360
                radius: 8
                color: "#1B2025"
                border.width: 1
                border.color: "#2E3942"

                Column {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 16

                    Text {
                        text: "Live parameters"
                        color: "#E7ECEF"
                        font.pixelSize: 26
                    }

                    GridLayout {
                        columns: 4
                        columnSpacing: 14
                        rowSpacing: 14

                        Repeater {
                            model: root.chartNames()

                            delegate: Rectangle {
                                width: 220
                                height: 110
                                radius: 12
                                color: "#11161B"
                                border.width: 1
                                border.color: "#2B3740"

                                property real liveNumber: root.currentValueByName(modelData)
                                property string liveText: root.formatByName(modelData, liveNumber)
                                property string liveUnitText: root.unitByName(modelData)

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 14
                                    spacing: 8

                                    Text {
                                        text: modelData
                                        color: "#9EABB6"
                                        font.pixelSize: 15
                                    }

                                    Row {
                                        spacing: 8

                                        Text {
                                            text: liveText
                                            color: root.colorFor(modelData)
                                            font.pixelSize: 30
                                            font.bold: true
                                        }

                                        Text {
                                            text: liveUnitText
                                            color: "#9EABB6"
                                            font.pixelSize: 16
                                            anchors.verticalCenter: parent.verticalCenter
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                width: pageColumn.width - pageColumn.padding * 2
                height: 680
                radius: 8
                color: "#1B2025"
                border.width: 1
                border.color: "#2E3942"

                Row {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 18

                    Rectangle {
                        width: 240
                        height: parent.height
                        radius: 12
                        color: "#11161B"
                        border.width: 1
                        border.color: "#2B3740"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 10

                            Text {
                                text: "Charts"
                                color: "#E7ECEF"
                                font.pixelSize: 22
                            }

                            Repeater {
                                model: root.chartNames()

                                delegate: Rectangle {
                                    width: parent.width
                                    height: 42
                                    radius: 8
                                    color: root.enabledCharts[modelData] ? "#24333C" : "transparent"
                                    border.width: root.enabledCharts[modelData] ? 1 : 0
                                    border.color: "#35515B"

                                    Row {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 10

                                        Rectangle {
                                            width: 12
                                            height: 12
                                            radius: 6
                                            color: root.colorFor(modelData)
                                            anchors.verticalCenter: parent.verticalCenter
                                        }

                                        CheckBox {
                                            id: chartCheck
                                            checked: root.enabledCharts[modelData] === true
                                            anchors.verticalCenter: parent.verticalCenter

                                            onToggled: {
                                                root.toggleChart(modelData, checked)
                                            }
                                        }

                                        Text {
                                            text: modelData
                                            color: "#DCE3E8"
                                            font.pixelSize: 15
                                            anchors.verticalCenter: parent.verticalCenter
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        width: parent.width - 258
                        height: parent.height
                        radius: 12
                        color: "#11161B"
                        border.width: 1
                        border.color: "#2B3740"

                        ScrollView {
                            anchors.fill: parent
                            clip: true
                            contentWidth: availableWidth

                            Column {
                                id: chartsColumn
                                width: parent.width
                                spacing: 12
                                padding: 14

                                Repeater {
                                    model: root.chartNames()

                                    delegate: Item {
                                        width: chartsColumn.width - 28
                                        height: root.enabledCharts[modelData] ? 220 : 0
                                        visible: root.enabledCharts[modelData]

                                        Rectangle {
                                            anchors.fill: parent
                                            radius: 10
                                            color: "#0D1318"
                                            border.width: 1
                                            border.color: "#253039"

                                            Column {
                                                anchors.fill: parent
                                                anchors.margins: 10
                                                spacing: 8

                                                Row {
                                                    spacing: 8

                                                    Rectangle {
                                                        width: 12
                                                        height: 12
                                                        radius: 6
                                                        color: root.colorFor(modelData)
                                                        anchors.verticalCenter: parent.verticalCenter
                                                    }

                                                    Text {
                                                        text: modelData + " - last 1 minute"
                                                        color: "#E7ECEF"
                                                        font.pixelSize: 18
                                                    }
                                                }

                                                Canvas {
                                                    id: chartCanvas
                                                    anchors.left: parent.left
                                                    anchors.right: parent.right
                                                    anchors.top: parent.top
                                                    anchors.bottom: parent.bottom
                                                    anchors.topMargin: 34

                                                    Connections {
                                                        target: root
                                                        function onTimeSecChanged() {
                                                            chartCanvas.requestPaint()
                                                        }
                                                    }

                                                    onPaint: {
                                                        var ctx = getContext("2d")
                                                        ctx.reset()

                                                        var w = width
                                                        var h = height

                                                        var leftPad = 52
                                                        var rightPad = 12
                                                        var topPad = 12
                                                        var bottomPad = 28

                                                        var plotW = w - leftPad - rightPad
                                                        var plotH = h - topPad - bottomPad

                                                        ctx.fillStyle = "#0D1318"
                                                        ctx.fillRect(0, 0, w, h)

                                                        ctx.strokeStyle = "#253039"
                                                        ctx.lineWidth = 1

                                                        for (var i = 0; i <= 6; ++i) {
                                                            var gx = leftPad + (plotW / 6) * i
                                                            ctx.beginPath()
                                                            ctx.moveTo(gx, topPad)
                                                            ctx.lineTo(gx, topPad + plotH)
                                                            ctx.stroke()
                                                        }

                                                        for (var j = 0; j <= 5; ++j) {
                                                            var gy = topPad + (plotH / 5) * j
                                                            ctx.beginPath()
                                                            ctx.moveTo(leftPad, gy)
                                                            ctx.lineTo(leftPad + plotW, gy)
                                                            ctx.stroke()
                                                        }

                                                        ctx.strokeStyle = "#4B5A64"
                                                        ctx.lineWidth = 1.2
                                                        ctx.beginPath()
                                                        ctx.moveTo(leftPad, topPad)
                                                        ctx.lineTo(leftPad, topPad + plotH)
                                                        ctx.lineTo(leftPad + plotW, topPad + plotH)
                                                        ctx.stroke()

                                                        ctx.fillStyle = "#93A1AD"
                                                        ctx.font = "12px Segoe UI"
                                                        ctx.textAlign = "center"

                                                        for (var sx = 0; sx <= 6; ++sx) {
                                                            var sec = 60 - sx * 10
                                                            var tx = leftPad + (plotW / 6) * sx
                                                            ctx.fillText(sec.toString(), tx, topPad + plotH + 18)
                                                        }

                                                        var ymax = root.axisMaxFor(modelData)
                                                        if (ymax <= 0)
                                                            ymax = 1

                                                        ctx.textAlign = "right"
                                                        for (var sy = 0; sy <= 5; ++sy) {
                                                            var yVal = Math.round(ymax - (ymax / 5) * sy)
                                                            var ty = topPad + (plotH / 5) * sy + 4
                                                            ctx.fillText(yVal.toString(), leftPad - 8, ty)
                                                        }

                                                        var arr = root.history[modelData]
                                                        if (!arr || arr.length < 2)
                                                            return

                                                        var minTime = Math.max(0, root.timeSec - 60)

                                                        ctx.strokeStyle = root.colorFor(modelData)
                                                        ctx.lineWidth = 2
                                                        ctx.beginPath()

                                                        var started = false
                                                        for (var k = 0; k < arr.length; ++k) {
                                                            var p = arr[k]
                                                            var normX = (p.x - minTime) / 60.0
                                                            var normY = p.y / ymax

                                                            if (normX < 0 || normX > 1)
                                                                continue

                                                            if (normY < 0)
                                                                normY = 0
                                                            if (normY > 1)
                                                                normY = 1

                                                            var px = leftPad + normX * plotW
                                                            var py = topPad + plotH - (normY * plotH)

                                                            if (!started) {
                                                                ctx.moveTo(px, py)
                                                                started = true
                                                            } else {
                                                                ctx.lineTo(px, py)
                                                            }
                                                        }

                                                        ctx.stroke()
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}