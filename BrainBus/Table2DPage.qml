/*import QtQuick

Item {
    id: root

    enabled: dataReady
    opacity: dataReady ? 1.0 : 0.45

    // ── Публичный API (всё снаружи) ───────────────────────────────────────────
    property string title:      "Кривая калибровки"
    property string xAxisLabel: "X"
    property string yAxisLabel: "Y"

    property real xMin: 0
    property real xMax: 100
    property real yMin: 0
    property real yMax: 150



    // Живое значение датчика в единицах оси X
    property real rawX: -1

    // ── Сигналы ───────────────────────────────────────────────────────────────
    signal readRequested()
    signal sendRequested(var vals)
    signal saveRequested()

    // ── Внутреннее состояние ──────────────────────────────────────────────────
    property int  _sel1:          -1
    property int  _sel2:          -1
    property bool _dragging:      false
    property bool _groupDrag:     false
    property int  _dragIdx:       -1
    property real _groupStartY:   0
    property var  _groupStartVals: []
    property bool _syncMode:      false

    // ── Helpers ───────────────────────────────────────────────────────────────
    function _n() { return values ? values.length : 0 }

    function _xPx(idx, w) {
        var n = _n(); if (n <= 1) return 0
        return idx * w / (n - 1)
    }

    function _yPx(valRaw, h) {
        var valL = valRaw / 10.0
        var yr = yMax - yMin; if (yr === 0) yr = 1
        valL = Math.max(yMin, Math.min(yMax, valL))
        return h - (valL - yMin) / yr * h
    }

    function _idxFromMouseX(mx, w) {
        var n = _n(); if (n === 0) return -1
        return Math.max(0, Math.min(n - 1, Math.round(mx * (n - 1) / w)))
    }

    function _interpolate() {
        var i1 = _sel1, i2 = _sel2, n = _n()
        if (i1 < 0 || i2 < 0 || i1 === i2) return
        if (i1 > i2) { var t = i1; i1 = i2; i2 = t }
        if (i2 - i1 <= 1) return
        var v1 = values[i1], v2 = values[i2]
        var arr = values.slice(0)
        for (var i = i1 + 1; i < i2; ++i) {
            var frac = (i - i1) / (i2 - i1)
            arr[i] = Math.round(Math.max(yMin * 10, Math.min(yMax * 10, v1 + (v2 - v1) * frac)))
        }
        values = arr
        canvas.requestPaint()
    }

    // ── Фон ───────────────────────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 8; color: "#1a1f24"
        border.width: 1; border.color: "#2C353D"
    }

    // ── Левая панель ──────────────────────────────────────────────────────────
    Rectangle {
        id: leftPanel
        anchors.left: parent.left; anchors.top: parent.top
        anchors.bottom: parent.bottom; anchors.margins: 10
        width: 190; color: "#12161A"; radius: 6
        border.width: 1; border.color: "#022c353d"

        Column {
            anchors.fill: parent; anchors.margins: 8; anchors.rightMargin: 8; spacing: 4

            // Заголовок таблицы
            Row {
                width: parent.width; height: 26
                Rectangle {
                    width: parent.width * 0.5; height: parent.height; color: "transparent"
                    Text { anchors.centerIn: parent; text: root.xAxisLabel
                        color: "#596B78"; font.pixelSize: 11; font.bold: true }
                }
                Rectangle {
                    width: parent.width * 0.5; height: parent.height; color: "transparent"
                    Text { anchors.centerIn: parent; text: root.yAxisLabel
                        color: "#596B78"; font.pixelSize: 11; font.bold: true }
                }
            }
            Rectangle { width: parent.width; height: 1; color: "#2C353D" }

            // Строки таблицы
            Repeater {
                model: root._n()
                delegate: Rectangle {
                    property bool isSel1: index === root._sel1
                    property bool isSel2: index === root._sel2
                    property bool inRange: {
                        var a = root._sel1, b = root._sel2
                        if (a < 0 || b < 0) return false
                        if (a > b) { var t = a; a = b; b = t }
                        return index > a && index < b
                    }
                    width: leftPanel.width - 16; height: 22; radius: 3
                    color: isSel1 ? "#1E3A5F" : isSel2 ? "#1A3A3A"
                                                       : inRange ? "#1E2820"
                                                                 : index % 2 === 0 ? "#12161A" : "#161B20"
                    border.width: (isSel1 || isSel2) ? 1 : 0
                    border.color: isSel1 ? "#FFD166" : "#00FFFF"

                    Row {
                        anchors.fill: parent; anchors.leftMargin: 6; anchors.rightMargin: 6
                        Text {
                            width: parent.width * 0.45; height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            text: {
                                var n = root._n(); if (n <= 1) return String(root.xMin)
                                var xv = root.xMin + index * (root.xMax - root.xMin) / (n - 1)
                                return (root.xMax - root.xMin) <= 20
                                        ? xv.toFixed(2) : String(Math.round(xv))
                            }
                            color: "#596B78"; font.pixelSize: 11
                        }
                        Text {
                            width: parent.width * 0.55; height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignRight
                            text: root.values[index] !== undefined
                                  ? (root.values[index] / 10.0).toFixed(1) : "0.0"
                            color: isSel1 ? "#FFD166" : isSel2 ? "#00FFFF"
                                                               : inRange ? "#FFA500" : "#E7ECEF"
                            font.pixelSize: 11; font.bold: isSel1 || isSel2
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: function(mouse) {
                            if (mouse.modifiers & Qt.ControlModifier)
                                root._sel2 = index
                            else { root._sel1 = index; root._sel2 = -1 }
                            canvas.requestPaint()
                        }
                    }
                }
            }

            // ── Кнопки ────────────────────────────────────────────────────────
            Item { width: 1; height: 4 }
            Rectangle { width: parent.width; height: 1; color: "#2C353D" }
            Item { width: 1; height: 4 }

            // Читать
            AppButton {
                width: parent.width
                text: "Читать"
                onClicked: root.readRequested()
            }

            // Отправить
            AppButton {
                width: parent.width
                text: "Отправить"
                onClicked: root.sendRequested(root.values)
            }

            // Сохранить
            AppButton {
                width: 174
                text: " Сохранить"
                colorBorder: "#5bbcc2"
                colorText:   "#c8d8db"
                colorHover:  "#3a5055"
                onClicked: root.saveRequested()
            }

            // Интерполяция
            AppButton {
                width: 174
                text: "∿ Интерполяция"
                enabled: root._sel1 >= 0 && root._sel2 >= 0
                colorBorder: "#7a9aa0"
                colorText:   "#7a9aa0"
                onClicked: root._interpolate()
            }

            // Синхронизация — toggle, скрыта по умолчанию
            AppButton {
                id: syncBtn
                visible: true
                width: parent.width
                text: root._syncMode ? "⟳ Синхр: ВКЛ" : "⟳ Синхр: ВЫКЛ"
                checked: root._syncMode
                colorBorder:        "#596B78"
                colorCheckedBorder: "#4FC861"
                colorText:          "#596B78"
                colorCheckedText:   "#4FC861"
                colorBg:            "#12161A"
                colorChecked:       "#1A2E1A"
                onClicked: root._syncMode = !root._syncMode
            }


        }
    }

    // ── Правая часть: заголовок + график ─────────────────────────────────────
    Column {
        id: column
        anchors.left:         leftPanel.right
        anchors.right:        parent.right
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom
        anchors.leftMargin:   8
        anchors.rightMargin:  8
        anchors.topMargin:    10
        anchors.bottomMargin: 10
        spacing: 6

        Text {
            id: titleText
            text: root.title
            color: "#E7ECEF"; font.pixelSize: 16; font.bold: true
        }

        Text {
            x: 0
            y: 226
            text: root.yAxisLabel
            color: "#596B78"; font.pixelSize: 11
            rotation: -90; transformOrigin: Item.TopLeft
        }

        Item {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 15
            anchors.rightMargin: 0
            anchors.topMargin: 32
            anchors.bottomMargin: 20

            // Подпись Y (вертикальная)

            // 16 подписей оси Y
            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valL: root.yMax - frac * (root.yMax - root.yMin)
                    x: 12
                    y: graphRect.y + 12 + frac * (graphRect.height - 24) - implicitHeight / 2
                    text: valL % 1 === 0 ? String(Math.round(valL)) : valL.toFixed(1)
                    color: "#596B78"; font.pixelSize: 9
                }
            }

            // 16 подписей оси X
            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valX: root.xMin + frac * (root.xMax - root.xMin)
                    x: graphRect.x + 12 + frac * (graphRect.width - 24) - implicitWidth / 2
                    y: graphRect.y + graphRect.height + 2
                    text: (root.xMax - root.xMin) <= 20
                          ? valX.toFixed(1) : String(Math.round(valX))
                    color: "#596B78"; font.pixelSize: 9
                }
            }

            // График
            Rectangle {
                id: graphRect
                anchors.left:        parent.left
                anchors.leftMargin:  34
                anchors.rightMargin: 0
                anchors.right:       parent.right
                anchors.top:         parent.top
                anchors.bottom:      parent.bottom
                anchors.bottomMargin: 18
                radius: 6; color: "#0D1117"
                border.width: 1; border.color: "#1c242b"
                clip: true

                Canvas {
                    id: canvas
                    anchors.fill: parent
                    anchors.margins: 12

                    onPaint: {
                        var ctx = getContext("2d")
                        var w = width, h = height
                        var n = root._n()

                        ctx.reset()
                        ctx.fillStyle = "#0D1117"
                        ctx.fillRect(0, 0, w, h)
                        if (n === 0) return

                        var yRange = root.yMax - root.yMin
                        if (yRange === 0) yRange = 1

                        // Сетка 16×16
                        ctx.strokeStyle = "#1E2830"; ctx.lineWidth = 1
                        for (var gx = 0; gx < n; ++gx) {
                            var gpx = root._xPx(gx, w)
                            ctx.beginPath(); ctx.moveTo(gpx, 0); ctx.lineTo(gpx, h); ctx.stroke()
                        }
                        for (var gy = 0; gy < n; ++gy) {
                            var gpy = gy * h / (n - 1)
                            ctx.beginPath(); ctx.moveTo(0, gpy); ctx.lineTo(w, gpy); ctx.stroke()
                        }

                        // Заливка под кривой
                        ctx.beginPath()
                        ctx.moveTo(root._xPx(0, w), h)
                        for (var fi = 0; fi < n; ++fi)
                            ctx.lineTo(root._xPx(fi, w), root._yPx(root.values[fi], h))
                        ctx.lineTo(root._xPx(n - 1, w), h)
                        ctx.closePath()
                        var grad = ctx.createLinearGradient(0, 0, 0, h)
                        grad.addColorStop(0, "rgba(59,143,212,0.20)")
                        grad.addColorStop(1, "rgba(59,143,212,0.02)")
                        ctx.fillStyle = grad; ctx.fill()

                        // Линия кривой
                        ctx.strokeStyle = "#3B8FD4"; ctx.lineWidth = 2.5
                        ctx.beginPath()
                        for (var i = 0; i < n; ++i) {
                            var px = root._xPx(i, w)
                            var py = root._yPx(root.values[i], h)
                            if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                        }
                        ctx.stroke()

                        // Точки
                        var s1 = root._sel1, s2 = root._sel2
                        var sLo = (s1 >= 0 && s2 >= 0) ? Math.min(s1, s2) : -1
                        var sHi = (s1 >= 0 && s2 >= 0) ? Math.max(s1, s2) : -1

                        for (var p = 0; p < n; ++p) {
                            var ppx = root._xPx(p, w)
                            var ppy = root._yPx(root.values[p], h)
                            var inR = sLo >= 0 && p > sLo && p < sHi

                            var dc = p === s1 ? "#FFD700"
                                              : p === s2 ? "#00FFFF"
                                                         : inR      ? "#FFA500" : "#F0A830"
                            var r = (p === s1 || p === s2) ? 6 : inR ? 5 : 4

                            if (p === s1 || p === s2) {
                                ctx.beginPath(); ctx.arc(ppx, ppy, 11, 0, 2 * Math.PI)
                                ctx.fillStyle = p === s1
                                        ? "rgba(255,215,0,0.15)" : "rgba(0,255,255,0.12)"
                                ctx.fill()
                            }
                            ctx.beginPath(); ctx.arc(ppx, ppy, r, 0, 2 * Math.PI)
                            ctx.fillStyle = dc; ctx.fill()
                        }

                        // Живой крест rawX
                        if (root.rawX >= root.xMin && root.rawX <= root.xMax) {
                            var xr = root.xMax - root.xMin; if (xr === 0) xr = 1
                            var idxF  = (root.rawX - root.xMin) * (n - 1) / xr
                            var rawPx = idxF * w / (n - 1)
                            var idx0  = Math.floor(idxF)
                            var idx1  = Math.min(idx0 + 1, n - 1)
                            var tt    = idxF - idx0
                            var valR  = root.values[idx0] +
                                    (root.values[idx1] - root.values[idx0]) * tt
                            var rawPy = root._yPx(valR, h)

                            ctx.strokeStyle = "#E05050"; ctx.lineWidth = 1.5
                            ctx.setLineDash([5, 5])
                            ctx.beginPath(); ctx.moveTo(rawPx, 0); ctx.lineTo(rawPx, h); ctx.stroke()
                            ctx.beginPath(); ctx.moveTo(0, rawPy); ctx.lineTo(w, rawPy); ctx.stroke()
                            ctx.setLineDash([])
                            ctx.beginPath(); ctx.arc(rawPx, rawPy, 4, 0, 2 * Math.PI)
                            ctx.fillStyle = "#E05050"; ctx.fill()
                        }
                    }
                }

                // ── Мышь ──────────────────────────────────────────────────────
                MouseArea {
                    anchors.fill: canvas
                    hoverEnabled: true

                    function _idx(mx) { return root._idxFromMouseX(mx, canvas.width) }

                    onPressed: function(mouse) {
                        var idx = _idx(mouse.x); if (idx < 0) return

                        if (mouse.modifiers & Qt.ControlModifier) {
                            root._sel2 = idx
                        } else {
                            if (root._sel1 === -1 || (root._sel1 !== -1 && root._sel2 !== -1)) {
                                root._sel1 = idx; root._sel2 = -1
                            } else {
                                root._sel1 = idx
                            }
                        }

                        var i1 = root._sel1, i2 = root._sel2
                        root._groupDrag = false; root._dragIdx = -1

                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            root._groupDrag   = true
                            root._groupStartY = mouse.y
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            var tmp = []
                            for (var k = lo; k <= hi; ++k) tmp.push(root.values[k])
                            root._groupStartVals = tmp
                        } else {
                            root._dragIdx = idx
                        }
                        root._dragging = true
                        canvas.requestPaint()
                    }

                    onPositionChanged: function(mouse) {
                        if (!root._dragging) return
                        var n = root._n(); if (n === 0) return
                        var h = canvas.height
                        var yRange = root.yMax - root.yMin; if (yRange === 0) yRange = 1

                        if (root._groupDrag) {
                            var i1 = root._sel1, i2 = root._sel2
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            var deltaR = -(mouse.y - root._groupStartY) / h * yRange * 10
                            var arr = root.values.slice(0)
                            for (var k = lo; k <= hi; ++k) {
                                var v = Math.round(root._groupStartVals[k - lo] + deltaR)
                                arr[k] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v))
                            }
                            root.values = arr
                        } else {
                            var idx = root._dragIdx
                            if (idx < 0 || idx >= n) return
                            var y = Math.max(0, Math.min(h, mouse.y))
                            var newR = Math.round((root.yMin + (1.0 - y / h) * yRange) * 10)
                            newR = Math.max(root.yMin * 10, Math.min(root.yMax * 10, newR))
                            var arr2 = root.values.slice(0)
                            arr2[idx] = newR
                            root.values = arr2
                        }
                        canvas.requestPaint()
                    }

                    onReleased: {
                        root._dragging = false; root._dragIdx = -1
                        root._groupDrag = false
                        canvas.requestPaint()
                    }

                    onWheel: function(wheel) {
                        var n = root._n(); if (n === 0) return
                        var step = wheel.angleDelta.y > 0 ? 10 : -10
                        var i1 = root._sel1, i2 = root._sel2
                        var arr = root.values.slice(0)
                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            for (var k = lo; k <= hi; ++k) {
                                var v = arr[k] + step
                                arr[k] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v))
                            }
                        } else if (i1 >= 0) {
                            var v1 = arr[i1] + step
                            arr[i1] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v1))
                        } else return
                        root.values = arr
                        canvas.requestPaint()
                        wheel.accepted = true
                    }
                }
            }
        }

        // Подпись оси X снизу
        Text {
            id: xLabelText
            text: root.xAxisLabel
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 0
            color: "#596B78"; font.pixelSize: 11
            anchors.horizontalCenter: parent.horizontalCenter
        }

    }

    Timer {
        id: syncTimer
        interval: 120
        repeat: false
        onTriggered: {
            if (root.syncMode)
                root.sendRequested(root.values)
        }
    }

    onValuesChanged: {
        canvas.requestPaint()
        if (root.syncMode)
            syncTimer.restart()
    }

    onRawXChanged:    canvas.requestPaint()

    onXMinChanged:    canvas.requestPaint()
    onXMaxChanged:    canvas.requestPaint()
    onYMinChanged:    canvas.requestPaint()
    onYMaxChanged:    canvas.requestPaint()
}

































import QtQuick

Item {
    id: root

    // ── Публичный API (всё снаружи) ───────────────────────────────────────────
    property string title:      "Кривая калибровки"
    property string xAxisLabel: "X"
    property string yAxisLabel: "Y"

    property real xMin: 0
    property real xMax: 100
    property real yMin: 0
    property real yMax: 150

    // Таблица приходит извне; значения хранятся ×10
    property var values: []
    property bool dataReady: false

    // Живое значение датчика в единицах оси X
    property real rawX: -1

    enabled: dataReady
    opacity: dataReady ? 1.0 : 0.90

    // ── Сигналы ───────────────────────────────────────────────────────────────
    signal readRequested()
    signal sendRequested(var vals)
    signal saveRequested()

    // ── Внутреннее состояние ──────────────────────────────────────────────────
    property int  _sel1: -1
    property int  _sel2: -1
    property bool _dragging: false
    property bool _groupDrag: false
    property int  _dragIdx: -1
    property real _groupStartY: 0
    property var  _groupStartVals: []
    property bool _syncMode: false

    // ── Helpers ───────────────────────────────────────────────────────────────
    function _n() {
        return values && values.length ? values.length : 0
    }

    function _xPx(idx, w) {
        var n = _n()
        if (n <= 1) return 0
        return idx * w / (n - 1)
    }

    function _yPx(valRaw, h) {
        var valL = valRaw / 10.0
        var yr = yMax - yMin
        if (yr === 0) yr = 1
        valL = Math.max(yMin, Math.min(yMax, valL))
        return h - (valL - yMin) / yr * h
    }

    function _idxFromMouseX(mx, w) {
        var n = _n()
        if (n === 0) return -1
        return Math.max(0, Math.min(n - 1, Math.round(mx * (n - 1) / w)))
    }

    function _interpolate() {
        var i1 = _sel1
        var i2 = _sel2
        var n = _n()

        if (i1 < 0 || i2 < 0 || i1 === i2 || n === 0)
            return

        if (i1 > i2) {
            var t = i1
            i1 = i2
            i2 = t
        }

        if (i2 - i1 <= 1)
            return

        var v1 = values[i1]
        var v2 = values[i2]
        var arr = values.slice(0)

        for (var i = i1 + 1; i < i2; ++i) {
            var frac = (i - i1) / (i2 - i1)
            arr[i] = Math.round(Math.max(yMin * 10, Math.min(yMax * 10, v1 + (v2 - v1) * frac)))
        }

        values = arr
        canvas.requestPaint()
    }

    // ── Фон ───────────────────────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 8
        color: "#1a1f24"
        border.width: 1
        border.color: "#2C353D"
    }

    // ── Левая панель ──────────────────────────────────────────────────────────
    Rectangle {
        id: leftPanel
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 10
        width: 190
        color: "#12161A"
        radius: 6
        border.width: 1
        border.color: "#2C353D"

        Column {
            anchors.fill: parent
            anchors.margins: 8
            anchors.rightMargin: 8
            spacing: 4

            Row {
                width: parent.width
                height: 26

                Rectangle {
                    width: parent.width * 0.5
                    height: parent.height
                    color: "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: root.xAxisLabel
                        color: "#596B78"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }

                Rectangle {
                    width: parent.width * 0.5
                    height: parent.height
                    color: "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: root.yAxisLabel
                        color: "#596B78"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: "#2C353D"
            }

            Repeater {
                model: root._n()

                delegate: Rectangle {
                    property bool isSel1: index === root._sel1
                    property bool isSel2: index === root._sel2
                    property bool inRange: {
                        var a = root._sel1
                        var b = root._sel2
                        if (a < 0 || b < 0) return false
                        if (a > b) {
                            var t = a
                            a = b
                            b = t
                        }
                        return index > a && index < b
                    }

                    width: leftPanel.width - 16
                    height: 22
                    radius: 3
                    color: isSel1 ? "#1E3A5F"
                                  : isSel2 ? "#1A3A3A"
                                  : inRange ? "#1E2820"
                                  : index % 2 === 0 ? "#12161A" : "#161B20"
                    border.width: (isSel1 || isSel2) ? 1 : 0
                    border.color: isSel1 ? "#FFD166" : "#00FFFF"

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6

                        Text {
                            width: parent.width * 0.45
                            height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            text: {
                                var n = root._n()
                                if (n <= 1) return String(root.xMin)
                                var xv = root.xMin + index * (root.xMax - root.xMin) / (n - 1)
                                return (root.xMax - root.xMin) <= 20
                                        ? xv.toFixed(2)
                                        : String(Math.round(xv))
                            }
                            color: "#596B78"
                            font.pixelSize: 11
                        }

                        Text {
                            width: parent.width * 0.55
                            height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignRight
                            text: root.values[index] !== undefined
                                  ? (root.values[index] / 10.0).toFixed(1)
                                  : "0.0"
                            color: isSel1 ? "#FFD166"
                                          : isSel2 ? "#00FFFF"
                                          : inRange ? "#FFA500" : "#E7ECEF"
                            font.pixelSize: 11
                            font.bold: isSel1 || isSel2
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: function(mouse) {
                            if (mouse.modifiers & Qt.ControlModifier)
                                root._sel2 = index
                            else {
                                root._sel1 = index
                                root._sel2 = -1
                            }
                            canvas.requestPaint()
                        }
                    }
                }
            }

            Item { width: 1; height: 4 }

            Rectangle {
                width: parent.width
                height: 1
                color: "#2C353D"
            }

            Item { width: 1; height: 4 }

            AppButton {
                width: parent.width
                text: "Читать"
                onClicked: root.readRequested()
            }

            AppButton {
                width: parent.width
                text: "Отправить"
                onClicked: root.sendRequested(root.values)
            }

            AppButton {
                width: 174
                text: "Сохранить"
                colorText: "#c8d8db"
                colorHover: "#3a5055"
                onClicked: root.saveRequested()
            }

            AppButton {
                width: 174
                text: "∿ Интерполяция"
                enabled: root._sel1 >= 0 && root._sel2 >= 0
                colorText: "#7a9aa0"
                onClicked: root._interpolate()
            }

            AppButton {
                id: syncBtn
                visible: true
                width: parent.width

                checkable: true
                checked: root._syncMode

                text: checked ? "⟳ Синхр: ВКЛ" : "⟳ Синхр: ВЫКЛ"
                colorCheckedBorder: "#006dc0c6"



                colorText: "#596B78"
                colorCheckedText: "#4FC861"
                colorBg: "#1f2830"
                colorChecked: "#2a5c68"

                onClicked: root._syncMode = checked
            }
        }
    }

    // ── Правая часть: заголовок + график ─────────────────────────────────────
    Column {
        id: column
        anchors.left: leftPanel.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 6

        Text {
            id: titleText
            text: root.title
            color: "#E7ECEF"
            font.pixelSize: 16
            font.bold: true
        }

        Text {
            x: 0
            y: 226
            text: root.yAxisLabel
            color: "#596B78"
            font.pixelSize: 11
            rotation: -90
            transformOrigin: Item.TopLeft
        }

        Item {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 15
            anchors.rightMargin: 0
            anchors.topMargin: 32
            anchors.bottomMargin: 20

            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valL: root.yMax - frac * (root.yMax - root.yMin)
                    x: 12
                    y: graphRect.y + 12 + frac * (graphRect.height - 24) - implicitHeight / 2
                    text: valL % 1 === 0 ? String(Math.round(valL)) : valL.toFixed(1)
                    color: "#596B78"
                    font.pixelSize: 9
                }
            }

            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valX: root.xMin + frac * (root.xMax - root.xMin)
                    x: graphRect.x + 12 + frac * (graphRect.width - 24) - implicitWidth / 2
                    y: graphRect.y + graphRect.height + 2
                    text: (root.xMax - root.xMin) <= 20
                          ? valX.toFixed(1) : String(Math.round(valX))
                    color: "#596B78"
                    font.pixelSize: 9
                }
            }

            Rectangle {
                id: graphRect
                anchors.left: parent.left
                anchors.leftMargin: 34
                anchors.rightMargin: 0
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 18
                radius: 6
                color: "#0D1117"
                border.width: 1
                border.color: "#1c242b"
                clip: true

                Canvas {
                    id: canvas
                    anchors.fill: parent
                    anchors.margins: 12

                    onPaint: {
                        var ctx = getContext("2d")
                        var w = width, h = height
                        var n = root._n()

                        ctx.reset()
                        ctx.fillStyle = "#0D1117"
                        ctx.fillRect(0, 0, w, h)
                        if (n === 0) return

                        var yRange = root.yMax - root.yMin
                        if (yRange === 0) yRange = 1

                        // Сетка 16×16
                        ctx.strokeStyle = "#1E2830"; ctx.lineWidth = 1
                        for (var gx = 0; gx < n; ++gx) {
                            var gpx = root._xPx(gx, w)
                            ctx.beginPath(); ctx.moveTo(gpx, 0); ctx.lineTo(gpx, h); ctx.stroke()
                        }
                        for (var gy = 0; gy < n; ++gy) {
                            var gpy = gy * h / (n - 1)
                            ctx.beginPath(); ctx.moveTo(0, gpy); ctx.lineTo(w, gpy); ctx.stroke()
                        }

                        // Заливка под кривой
                        ctx.beginPath()
                        ctx.moveTo(root._xPx(0, w), h)
                        for (var fi = 0; fi < n; ++fi)
                            ctx.lineTo(root._xPx(fi, w), root._yPx(root.values[fi], h))
                        ctx.lineTo(root._xPx(n - 1, w), h)
                        ctx.closePath()
                        var grad = ctx.createLinearGradient(0, 0, 0, h)
                        grad.addColorStop(0, "rgba(59,143,212,0.20)")
                        grad.addColorStop(1, "rgba(59,143,212,0.02)")
                        ctx.fillStyle = grad; ctx.fill()

                        // Линия кривой
                        ctx.strokeStyle = "#3B8FD4"; ctx.lineWidth = 2.5
                        ctx.beginPath()
                        for (var i = 0; i < n; ++i) {
                            var px = root._xPx(i, w)
                            var py = root._yPx(root.values[i], h)
                            if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                        }
                        ctx.stroke()

                        // Точки
                        var s1 = root._sel1, s2 = root._sel2
                        var sLo = (s1 >= 0 && s2 >= 0) ? Math.min(s1, s2) : -1
                        var sHi = (s1 >= 0 && s2 >= 0) ? Math.max(s1, s2) : -1

                        for (var p = 0; p < n; ++p) {
                            var ppx = root._xPx(p, w)
                            var ppy = root._yPx(root.values[p], h)
                            var inR = sLo >= 0 && p > sLo && p < sHi

                            var dc = p === s1 ? "#FFD700"
                                              : p === s2 ? "#00FFFF"
                                              : inR ? "#FFA500" : "#F0A830"
                            var r = (p === s1 || p === s2) ? 6 : inR ? 5 : 4

                            if (p === s1 || p === s2) {
                                ctx.beginPath(); ctx.arc(ppx, ppy, 11, 0, 2 * Math.PI)
                                ctx.fillStyle = p === s1
                                        ? "rgba(255,215,0,0.15)"
                                        : "rgba(0,255,255,0.12)"
                                ctx.fill()
                            }
                            ctx.beginPath(); ctx.arc(ppx, ppy, r, 0, 2 * Math.PI)
                            ctx.fillStyle = dc; ctx.fill()
                        }

                        // Живой крест rawX
                        if (root.rawX >= root.xMin && root.rawX <= root.xMax) {
                            var xr = root.xMax - root.xMin
                            if (xr === 0) xr = 1
                            var idxF = (root.rawX - root.xMin) * (n - 1) / xr
                            var rawPx = idxF * w / (n - 1)
                            var idx0 = Math.floor(idxF)
                            var idx1 = Math.min(idx0 + 1, n - 1)
                            var tt = idxF - idx0
                            var valR = root.values[idx0] +
                                    (root.values[idx1] - root.values[idx0]) * tt
                            var rawPy = root._yPx(valR, h)

                            ctx.strokeStyle = "#E05050"
                            ctx.lineWidth = 1.5
                            ctx.setLineDash([5, 5])
                            ctx.beginPath(); ctx.moveTo(rawPx, 0); ctx.lineTo(rawPx, h); ctx.stroke()
                            ctx.beginPath(); ctx.moveTo(0, rawPy); ctx.lineTo(w, rawPy); ctx.stroke()
                            ctx.setLineDash([])
                            ctx.beginPath(); ctx.arc(rawPx, rawPy, 4, 0, 2 * Math.PI)
                            ctx.fillStyle = "#E05050"; ctx.fill()
                        }
                    }
                }

                MouseArea {
                    anchors.fill: canvas
                    hoverEnabled: true

                    function _idx(mx) { return root._idxFromMouseX(mx, canvas.width) }

                    onPressed: function(mouse) {
                        var idx = _idx(mouse.x)
                        if (idx < 0) return

                        if (mouse.modifiers & Qt.ControlModifier) {
                            root._sel2 = idx
                        } else {
                            if (root._sel1 === -1 || (root._sel1 !== -1 && root._sel2 !== -1)) {
                                root._sel1 = idx
                                root._sel2 = -1
                            } else {
                                root._sel1 = idx
                            }
                        }

                        var i1 = root._sel1
                        var i2 = root._sel2
                        root._groupDrag = false
                        root._dragIdx = -1

                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            root._groupDrag = true
                            root._groupStartY = mouse.y
                            var lo = Math.min(i1, i2)
                            var hi = Math.max(i1, i2)
                            var tmp = []
                            for (var k = lo; k <= hi; ++k)
                                tmp.push(root.values[k])
                            root._groupStartVals = tmp
                        } else {
                            root._dragIdx = idx
                        }

                        root._dragging = true
                        canvas.requestPaint()
                    }

                    onPositionChanged: function(mouse) {
                        if (!root._dragging) return
                        var n = root._n()
                        if (n === 0) return
                        var h = canvas.height
                        var yRange = root.yMax - root.yMin
                        if (yRange === 0) yRange = 1

                        if (root._groupDrag) {
                            var i1 = root._sel1
                            var i2 = root._sel2
                            var lo = Math.min(i1, i2)
                            var hi = Math.max(i1, i2)
                            var deltaR = -(mouse.y - root._groupStartY) / h * yRange * 10
                            var arr = root.values.slice(0)
                            for (var k = lo; k <= hi; ++k) {
                                var v = Math.round(root._groupStartVals[k - lo] + deltaR)
                                arr[k] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v))
                            }
                            root.values = arr
                        } else {
                            var idx = root._dragIdx
                            if (idx < 0 || idx >= n) return
                            var y = Math.max(0, Math.min(h, mouse.y))
                            var newR = Math.round((root.yMin + (1.0 - y / h) * yRange) * 10)
                            newR = Math.max(root.yMin * 10, Math.min(root.yMax * 10, newR))
                            var arr2 = root.values.slice(0)
                            arr2[idx] = newR
                            root.values = arr2
                        }

                        canvas.requestPaint()
                    }

                    onReleased: {
                        root._dragging = false
                        root._dragIdx = -1
                        root._groupDrag = false
                        canvas.requestPaint()
                    }

                    onWheel: function(wheel) {
                        var n = root._n()
                        if (n === 0) return
                        var step = wheel.angleDelta.y > 0 ? 10 : -10
                        var i1 = root._sel1
                        var i2 = root._sel2
                        var arr = root.values.slice(0)

                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            var lo = Math.min(i1, i2)
                            var hi = Math.max(i1, i2)
                            for (var k = lo; k <= hi; ++k) {
                                var v = arr[k] + step
                                arr[k] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v))
                            }
                        } else if (i1 >= 0) {
                            var v1 = arr[i1] + step
                            arr[i1] = Math.max(root.yMin * 10, Math.min(root.yMax * 10, v1))
                        } else {
                            return
                        }

                        root.values = arr
                        canvas.requestPaint()
                        wheel.accepted = true
                    }
                }
            }
        }

        Text {
            id: xLabelText
            text: root.xAxisLabel
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 0
            color: "#596B78"
            font.pixelSize: 11
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }

    Timer {
        id: syncTimer
        interval: 120
        repeat: false
        onTriggered: {
            if (root._syncMode)
                root.sendRequested(root.values)
        }
    }

    onValuesChanged: {
        canvas.requestPaint()
        if (root._syncMode)
            syncTimer.restart()
    }

    onRawXChanged: canvas.requestPaint()
    onXMinChanged: canvas.requestPaint()
    onXMaxChanged: canvas.requestPaint()
    onYMinChanged: canvas.requestPaint()
    onYMaxChanged: canvas.requestPaint()
}

*/

import QtQuick

Item {
    id: root

    // ── Публичный API ─────────────────────────────────────────────────────────
    property string title:      "Кривая калибровки"
    property string xAxisLabel: "X"
    property string yAxisLabel: "Y"

    property real xMin: 0
    property real xMax: 100
    property real yMin: 0
    property real yMax: 150

    // Снаружи передаём начальные данные один раз через setValues(),
    // или через values: при первом создании (пока не тронули)
    property var values: []
    property bool dataReady: false
    property real rawX: -1

    enabled: dataReady
    opacity: dataReady ? 1.0 : 0.90

    // ── Сигналы ───────────────────────────────────────────────────────────────
    signal readRequested()
    signal sendRequested(var vals)
    signal saveRequested()

    // ── Внутренняя модель (как в старом коде) ─────────────────────────────────
    ListModel {
        id: internalModel
        property var values: []

        function syncFromExternal(arr) {
            clear()
            internalModel.values = arr.slice(0)
            for (var i = 0; i < arr.length; ++i)
                append({ idx: i, val: arr[i] })
            canvas.requestPaint()
        }

        function syncToValues() {
            var arr = []
            for (var i = 0; i < count; ++i)
                arr.push(get(i).val)
            internalModel.values = arr
            canvas.requestPaint()
        }
    }

    // Когда снаружи меняется values (приходят новые данные из ConnectionManager) —
    // синхронизируем внутреннюю модель, НЕ присваивая ничего обратно
    onValuesChanged: {
        if (values && values.length > 0)
            internalModel.syncFromExternal(values)
    }

    // ── Внутреннее состояние ──────────────────────────────────────────────────
    property int  _sel1: -1
    property int  _sel2: -1
    property bool _dragging: false
    property bool _groupDrag: false
    property int  _dragIdx: -1
    property real _groupStartY: 0
    property var  _groupStartVals: []
    property bool _syncMode: false

    // ── Helpers ───────────────────────────────────────────────────────────────
    function _n() { return internalModel.values.length }

    function _xPx(idx, w) {
        var n = _n()
        if (n <= 1) return 0
        return idx * w / (n - 1)
    }

    function _yPx(val, h) {
        var yr = yMax - yMin
        if (yr === 0) yr = 1
        val = Math.max(yMin, Math.min(yMax, val))
        return h - (val - yMin) / yr * h
    }

    function _idxFromMouseX(mx, w) {
        var n = _n()
        if (n === 0) return -1
        return Math.max(0, Math.min(n - 1, Math.round(mx * (n - 1) / w)))
    }

    function _interpolate() {
        var i1 = _sel1, i2 = _sel2
        if (i1 < 0 || i2 < 0 || i1 === i2) return
        if (i1 > i2) { var t = i1; i1 = i2; i2 = t }
        if (i2 - i1 <= 1) return

        var v1 = internalModel.values[i1]
        var v2 = internalModel.values[i2]
        for (var i = i1 + 1; i < i2; ++i) {
            var frac = (i - i1) / (i2 - i1)
            var v = Math.round(v1 + (v2 - v1) * frac)
            v = Math.max(yMin, Math.min(yMax, v))
            internalModel.set(i, { idx: i, val: v })
        }
        internalModel.syncToValues()
    }

    // ── Фон ───────────────────────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 8
        color: "#1a1f24"
        border.width: 1
        border.color: "#2C353D"
    }

    // ── Левая панель ──────────────────────────────────────────────────────────
    Rectangle {
        id: leftPanel
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 10
        width: 190
        color: "#12161A"
        radius: 6
        border.width: 1
        border.color: "#2C353D"

        Column {
            anchors.fill: parent
            anchors.margins: 8
            anchors.rightMargin: 8
            spacing: 4

            Row {
                width: parent.width
                height: 26
                Rectangle {
                    width: parent.width * 0.5; height: parent.height; color: "transparent"
                    Text { anchors.centerIn: parent; text: root.xAxisLabel; color: "#596B78"; font.pixelSize: 11; font.bold: true }
                }
                Rectangle {
                    width: parent.width * 0.5; height: parent.height; color: "transparent"
                    Text { anchors.centerIn: parent; text: root.yAxisLabel; color: "#596B78"; font.pixelSize: 11; font.bold: true }
                }
            }

            Rectangle { width: parent.width; height: 1; color: "#2C353D" }

            Repeater {
                model: internalModel

                delegate: Rectangle {
                    property bool isSel1: index === root._sel1
                    property bool isSel2: index === root._sel2
                    property bool inRange: {
                        var a = root._sel1, b = root._sel2
                        if (a < 0 || b < 0) return false
                        if (a > b) { var t = a; a = b; b = t }
                        return index > a && index < b
                    }

                    width: leftPanel.width - 16
                    height: 22
                    radius: 3
                    color: isSel1 ? "#1E3A5F" : isSel2 ? "#1A3A3A" : inRange ? "#1E2820" : index % 2 === 0 ? "#12161A" : "#161B20"
                    border.width: (isSel1 || isSel2) ? 1 : 0
                    border.color: isSel1 ? "#FFD166" : "#00FFFF"

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6

                        Text {
                            width: parent.width * 0.45; height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            text: {
                                var n = root._n()
                                if (n <= 1) return String(root.xMin)
                                var xv = root.xMin + index * (root.xMax - root.xMin) / (n - 1)
                                return (root.xMax - root.xMin) <= 20 ? xv.toFixed(2) : String(Math.round(xv))
                            }
                            color: "#596B78"; font.pixelSize: 11
                        }

                        Text {
                            width: parent.width * 0.55; height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignRight
                            text: model.val !== undefined ? model.val.toFixed(1) : "0.0"
                            color: isSel1 ? "#FFD166" : isSel2 ? "#00FFFF" : inRange ? "#FFA500" : "#E7ECEF"
                            font.pixelSize: 11
                            font.bold: isSel1 || isSel2
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: function(mouse) {
                            if (mouse.modifiers & Qt.ControlModifier) root._sel2 = index
                            else { root._sel1 = index; root._sel2 = -1 }
                            canvas.requestPaint()
                        }
                    }
                }
            }

            Item { width: 1; height: 4 }
            Rectangle { width: parent.width; height: 1; color: "#2C353D" }
            Item { width: 1; height: 4 }

            AppButton {
                width: parent.width
                text: "Читать"
                onClicked: root.readRequested()
            }

            AppButton {
                width: parent.width
                text: "Отправить"
                onClicked: root.sendRequested(internalModel.values)
            }

            AppButton {
                width: 174; text: "Сохранить"
                colorText: "#c8d8db"; colorHover: "#3a5055"
                onClicked: root.saveRequested()
            }

            AppButton {
                width: 174; text: "∿ Интерполяция"
                enabled: root._sel1 >= 0 && root._sel2 >= 0
                colorText: "#7a9aa0"
                onClicked: root._interpolate()
            }

            AppButton {
                id: syncBtn
                visible: true
                width: parent.width
                checkable: true
                checked: root._syncMode
                text: checked ? "⟳ Синхр: ВКЛ" : "⟳ Синхр: ВЫКЛ"
                colorCheckedBorder: "#006dc0c6"
                colorText: "#596B78"
                colorCheckedText: "#4FC861"
                colorBg: "#1f2830"
                colorChecked: "#2a5c68"
                onClicked: root._syncMode = checked
            }
        }
    }

    // ── Правая часть ──────────────────────────────────────────────────────────
    Column {
        id: column
        anchors.left: leftPanel.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 8
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 6

        Text { text: root.title; color: "#E7ECEF"; font.pixelSize: 16; font.bold: true }
        Text { x: 0; y: 226; text: root.yAxisLabel; color: "#596B78"; font.pixelSize: 11; rotation: -90; transformOrigin: Item.TopLeft }

        Item {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 15
            anchors.topMargin: 32
            anchors.bottomMargin: 20

            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valL: root.yMax - frac * (root.yMax - root.yMin)
                    x: 12
                    y: graphRect.y + 12 + frac * (graphRect.height - 24) - implicitHeight / 2
                    text: valL % 1 === 0 ? String(Math.round(valL)) : valL.toFixed(1)
                    color: "#596B78"; font.pixelSize: 9
                }
            }

            Repeater {
                model: 16
                delegate: Text {
                    property real frac: index / 15.0
                    property real valX: root.xMin + frac * (root.xMax - root.xMin)
                    x: graphRect.x + 12 + frac * (graphRect.width - 24) - implicitWidth / 2
                    y: graphRect.y + graphRect.height + 2
                    text: (root.xMax - root.xMin) <= 20 ? valX.toFixed(1) : String(Math.round(valX))
                    color: "#596B78"; font.pixelSize: 9
                }
            }

            Rectangle {
                id: graphRect
                anchors.left: parent.left; anchors.leftMargin: 34
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom; anchors.bottomMargin: 18
                radius: 6; color: "#0D1117"
                border.width: 1; border.color: "#1c242b"
                clip: true

                Canvas {
                    id: canvas
                    anchors.fill: parent
                    anchors.margins: 12

                    onPaint: {
                        var ctx = getContext("2d")
                        var w = width, h = height
                        var n = root._n()
                        ctx.reset()
                        ctx.fillStyle = "#0D1117"
                        ctx.fillRect(0, 0, w, h)
                        if (n === 0) return

                        var yr = root.yMax - root.yMin
                        if (yr === 0) yr = 1

                        // Сетка
                        ctx.strokeStyle = "#1E2830"; ctx.lineWidth = 1
                        for (var gx = 0; gx < n; ++gx) {
                            ctx.beginPath(); ctx.moveTo(root._xPx(gx, w), 0); ctx.lineTo(root._xPx(gx, w), h); ctx.stroke()
                        }
                        for (var gy = 0; gy < n; ++gy) {
                            var gpy = gy * h / (n - 1)
                            ctx.beginPath(); ctx.moveTo(0, gpy); ctx.lineTo(w, gpy); ctx.stroke()
                        }

                        // Заливка
                        ctx.beginPath()
                        ctx.moveTo(root._xPx(0, w), h)
                        for (var fi = 0; fi < n; ++fi)
                            ctx.lineTo(root._xPx(fi, w), root._yPx(internalModel.values[fi], h))
                        ctx.lineTo(root._xPx(n - 1, w), h)
                        ctx.closePath()
                        var grad = ctx.createLinearGradient(0, 0, 0, h)
                        grad.addColorStop(0, "rgba(59,143,212,0.20)")
                        grad.addColorStop(1, "rgba(59,143,212,0.02)")
                        ctx.fillStyle = grad; ctx.fill()

                        // Линия
                        ctx.strokeStyle = "#3B8FD4"; ctx.lineWidth = 2.5
                        ctx.beginPath()
                        for (var i = 0; i < n; ++i) {
                            var px = root._xPx(i, w)
                            var py = root._yPx(internalModel.values[i], h)
                            if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                        }
                        ctx.stroke()

                        // Точки
                        var s1 = root._sel1, s2 = root._sel2
                        var sLo = (s1 >= 0 && s2 >= 0) ? Math.min(s1, s2) : -1
                        var sHi = (s1 >= 0 && s2 >= 0) ? Math.max(s1, s2) : -1
                        for (var p = 0; p < n; ++p) {
                            var ppx = root._xPx(p, w)
                            var ppy = root._yPx(internalModel.values[p], h)
                            var inR = sLo >= 0 && p > sLo && p < sHi
                            var dc = p === s1 ? "#FFD700" : p === s2 ? "#00FFFF" : inR ? "#FFA500" : "#F0A830"
                            var r = (p === s1 || p === s2) ? 6 : inR ? 5 : 4
                            if (p === s1 || p === s2) {
                                ctx.beginPath(); ctx.arc(ppx, ppy, 11, 0, 2 * Math.PI)
                                ctx.fillStyle = p === s1 ? "rgba(255,215,0,0.15)" : "rgba(0,255,255,0.12)"; ctx.fill()
                            }
                            ctx.beginPath(); ctx.arc(ppx, ppy, r, 0, 2 * Math.PI)
                            ctx.fillStyle = dc; ctx.fill()
                        }

                        // Крест rawX
                        if (root.rawX >= root.xMin && root.rawX <= root.xMax) {
                            var xr2 = root.xMax - root.xMin
                            if (xr2 === 0) xr2 = 1
                            var idxF = (root.rawX - root.xMin) * (n - 1) / xr2
                            var rawPx = idxF * w / (n - 1)
                            var idx0 = Math.floor(idxF)
                            var idx1 = Math.min(idx0 + 1, n - 1)
                            var tt = idxF - idx0
                            var valR = internalModel.values[idx0] + (internalModel.values[idx1] - internalModel.values[idx0]) * tt
                            var rawPy = root._yPx(valR, h)
                            ctx.strokeStyle = "#E05050"; ctx.lineWidth = 1.5
                            ctx.setLineDash([5, 5])
                            ctx.beginPath(); ctx.moveTo(rawPx, 0); ctx.lineTo(rawPx, h); ctx.stroke()
                            ctx.beginPath(); ctx.moveTo(0, rawPy); ctx.lineTo(w, rawPy); ctx.stroke()
                            ctx.setLineDash([])
                            ctx.beginPath(); ctx.arc(rawPx, rawPy, 4, 0, 2 * Math.PI)
                            ctx.fillStyle = "#E05050"; ctx.fill()
                        }
                    }
                }

                MouseArea {
                    anchors.fill: canvas
                    hoverEnabled: true

                    function _idx(mx) { return root._idxFromMouseX(mx, canvas.width) }

                    onPressed: function(mouse) {
                        var idx = _idx(mouse.x)
                        if (idx < 0) return

                        if (mouse.modifiers & Qt.ControlModifier) {
                            root._sel2 = idx
                        } else {
                            if (root._sel1 === -1 || (root._sel1 !== -1 && root._sel2 !== -1)) {
                                root._sel1 = idx; root._sel2 = -1
                            } else {
                                root._sel1 = idx
                            }
                        }

                        var i1 = root._sel1, i2 = root._sel2
                        root._groupDrag = false; root._dragIdx = -1

                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            root._groupDrag = true
                            root._groupStartY = mouse.y
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            root._groupStartVals = []
                            for (var k = lo; k <= hi; ++k)
                                root._groupStartVals.push(internalModel.values[k])
                        } else {
                            root._dragIdx = idx
                        }

                        root._dragging = true
                        canvas.requestPaint()

                        if (root._syncMode)
                            syncTimer.start()
                    }

                    onPositionChanged: function(mouse) {
                        if (!root._dragging) return
                        var n = root._n()
                        if (n === 0) return
                        var h = canvas.height
                        var yr = root.yMax - root.yMin
                        if (yr === 0) yr = 1

                        if (root._groupDrag) {
                            var i1 = root._sel1, i2 = root._sel2
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            var deltaR = -(mouse.y - root._groupStartY) / h * yr
                            for (var k = lo; k <= hi; ++k) {
                                var v = Math.round(root._groupStartVals[k - lo] + deltaR)
                                v = Math.max(root.yMin, Math.min(root.yMax, v))
                                internalModel.set(k, { idx: k, val: v })
                            }
                        } else {
                            var idx = root._dragIdx
                            if (idx < 0 || idx >= n) return
                            var y = Math.max(0, Math.min(h, mouse.y))
                            var newVal = Math.round(root.yMin + (1.0 - y / h) * yr)
                            newVal = Math.max(root.yMin, Math.min(root.yMax, newVal))
                            internalModel.set(idx, { idx: idx, val: newVal })
                        }

                        internalModel.syncToValues()
                    }

                    onReleased: {
                        root._dragging = false
                        root._dragIdx = -1
                        root._groupDrag = false
                        canvas.requestPaint()
                        syncTimer.stop()
                    }

                    onWheel: function(wheel) {
                        var n = root._n()
                        if (n === 0) return
                        var step = wheel.angleDelta.y > 0 ? 1 : -1
                        var i1 = root._sel1, i2 = root._sel2

                        if (i1 >= 0 && i2 >= 0 && i1 !== i2) {
                            var lo = Math.min(i1, i2), hi = Math.max(i1, i2)
                            for (var k = lo; k <= hi; ++k) {
                                var v = internalModel.values[k] + step
                                v = Math.max(root.yMin, Math.min(root.yMax, v))
                                internalModel.set(k, { idx: k, val: v })
                            }
                        } else if (i1 >= 0) {
                            var v1 = internalModel.values[i1] + step
                            v1 = Math.max(root.yMin, Math.min(root.yMax, v1))
                            internalModel.set(i1, { idx: i1, val: v1 })
                        } else return

                        internalModel.syncToValues()
                        wheel.accepted = true
                    }
                }
            }
        }

        Text {
            text: root.xAxisLabel
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 0
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#596B78"; font.pixelSize: 11
        }
    }

    // ── Таймер синхронизации ──────────────────────────────────────────────────
    Timer {
        id: syncTimer
        interval: 120
        repeat: true
        running: false

        onTriggered: {
            if (root._syncMode && root._dragging)
                root.sendRequested(internalModel.values)
            else
                running = false
        }
    }

    onRawXChanged: canvas.requestPaint()
    onXMinChanged: canvas.requestPaint()
    onXMaxChanged: canvas.requestPaint()
    onYMinChanged: canvas.requestPaint()
    onYMaxChanged: canvas.requestPaint()
    onDataReadyChanged: canvas.requestPaint()
}