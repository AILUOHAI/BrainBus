pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import BrainBus.Controls

// Редактор 2D-таблицы (кривая y(x): характеристика по одной оси) по модели TableModel.
//
//   CurveTableEditor {
//       model: someTableModel      // TableModel (isMap = false)
//       editable: link.connected
//   }
//
//   Сверху - таблица: строка оси X и строка значений; под ней - график (CurveChart).
//   Выделение - мышью в таблице или на графике (нажать в стороне от точек и тянуть); колесо над
//   выделенным или стрелки ↑/↓ - ± шаг (Shift - ×10), PageUp/PageDown - ± 10 шагов. Точку графика можно взять мышью и тянуть вверх-вниз:
//   выделенная тянет все выделенные, иначе - только себя; запись - при отпускании (шаг колеса). Кнопки: интерполяция (между крайними выделенными точками), сгладить,
//   выделить всё, шаг колеса. Вертикальной интерполяции и 3D у кривой нет.
Item {
    id: root
    // подпись: имя таблицы и единицы (у панели словаря нет)
    readonly property string fullTitle: ""
    readonly property string shownTitle: (fullTitle !== "" ? fullTitle : root.model.title) + (root.model.unit !== "" ? ", " + root.model.unit : "")

    required property TableModel model
    property bool editable: true

    // Клавиатура (фокус - после щелчка по таблице/графику): ↑/↓ - выделенным ± шаг
    // (Shift - ×10), PageUp/PageDown - ± 10 шагов; цифра - ввод значения всем выделенным
    // (строка «Выделенное» сверху, Enter - применить)
    activeFocusOnTab: true
    Keys.onPressed: (e) => {
        if (!root.canEdit || !root.model.hasSelection)
            return
        const k = (e.modifiers & Qt.ShiftModifier) ? 10 : 1
        if (e.key === Qt.Key_Up) valueBar.nudge(k)
        else if (e.key === Qt.Key_Down) valueBar.nudge(-k)
        else if (e.key === Qt.Key_PageUp) valueBar.nudge(10)
        else if (e.key === Qt.Key_PageDown) valueBar.nudge(-10)
        else if (/^[0-9.,\-+*]$/.test(e.text)) valueBar.startTyping(e.text === "," ? "." : e.text)   // число / +5 / *1.1 - всем выделенным
        else return
        e.accepted = true
    }

    readonly property int nx: model.nx
    readonly property bool canEdit: model.loaded && editable && !model.readOnly
    readonly property var vals: model.values
    readonly property real headW: 150
    readonly property real cellW: Math.max(44, Math.min(110, (width - headW - 4) / Math.max(1, nx) - 1))

    function heat(v) {
        const t = (Number(v) - model.zMin) / (model.zMax - model.zMin)
        return Qt.hsla(0.58 - 0.5 * Math.max(0, Math.min(1, t)), 0.55, 0.32, 1.0)
    }
    function axisText(v) {
        const n = Number(v)
        return Number.isInteger(n) || Math.abs(n) >= 100 ? n.toFixed(0) : String(Number(n.toPrecision(3)))
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        // ── Инструменты (одна строка): интерполяция, сгладить, выделить всё, действие, значение ──
        TableValueBar {
            id: valueBar
            Layout.fillWidth: true
            visible: root.model.loaded
            model: root.model
            enabled: root.canEdit
            onApplied: root.forceActiveFocus()   // дальше - стрелки и ввод с таблицы
        }

        // ── Таблица: ось X и значения ─────────────────────────────────────────
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 2 * 30 + 1
            visible: root.model.loaded

            Text { // подписи строк
                width: root.headW - 8
                height: 30
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                text: root.model.xTitle
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideLeft
            }
            Text {
                y: 31
                width: root.headW - 8
                height: 30
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                text: root.shownTitle
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideLeft
            }
            Repeater {
                model: root.nx
                delegate: Item {
                    id: col
                    required property int index
                    readonly property bool sel: root.model.hasSelection && index >= root.model.selX0
                                                && index <= root.model.selX1
                    x: root.headW + index * (root.cellW + 1)
                    width: root.cellW
                    height: 61
                    Rectangle {
                        width: parent.width
                        height: 30
                        color: Theme.surface
                        Text {
                            anchors.centerIn: parent
                            text: root.axisText(root.model.xAxis[col.index])
                            color: Theme.accentBright
                            font.pixelSize: Theme.fontSmall
                            font.family: Theme.monoFamily
                        }
                    }
                    Rectangle {
                        y: 31
                        width: parent.width
                        height: 30
                        color: root.heat(root.vals[col.index])
                        Rectangle {
                            anchors.fill: parent
                            visible: col.sel
                            color: "#40FFFFFF"
                            border.width: 2
                            border.color: Theme.text
                        }
                        Text {
                            anchors.centerIn: parent
                            text: Number(root.vals[col.index]).toFixed(root.model.decimals)
                            color: Theme.text
                            font.pixelSize: Theme.fontBody
                            font.family: Theme.monoFamily
                        }
                    }
                }
            }
            MouseArea { // выделение и колесо по строке значений
                x: root.headW
                width: root.nx * (root.cellW + 1)
                height: parent.height
                enabled: root.model.loaded
                property int a: 0
                function ci(px) { return Math.max(0, Math.min(root.nx - 1, Math.floor(px / (root.cellW + 1)))) }
                onPressed: (m) => {
                    root.forceActiveFocus() // стрелки ↑/↓ - к таблице
                    a = ci(m.x)
                    root.model.select(a, 0, a, 0)
                }
                onPositionChanged: (m) => {
                    if (pressed)
                        root.model.select(a, 0, ci(m.x), 0)
                }
                onWheel: (w) => {
                    if (!root.canEdit || !root.model.isSelected(ci(w.x), 0)) {
                        w.accepted = false
                        return
                    }
                    const k = (w.modifiers & Qt.ShiftModifier) ? 10 : 1
                    valueBar.nudge((w.angleDelta.y > 0 ? 1 : -1) * k)
                }
            }
        }

        // ── График ────────────────────────────────────────────────────────────
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.model.loaded
            color: Theme.plot

            CurveChart {
                id: chart
                objectName: "curveChart"
                anchors.fill: parent
                anchors.margins: 8
                xAxis: root.model.xAxis
                values: root.vals
                xTitle: root.model.xTitle
                yTitle: root.shownTitle
                decimals: root.model.decimals
                selFrom: root.model.hasSelection ? root.model.selX0 : -1
                selTo: root.model.hasSelection ? root.model.selX1 : -1
                cursor: root.model.cursorX
                lineColor: Theme.plotLine
                dragEnabled: root.canEdit
                snapStep: root.model.step
                valueMin: root.model.valueMin
                valueMax: root.model.valueMax
                property int anchorPoint: 0
                onPointPressed: (i) => {
                    root.forceActiveFocus()
                    anchorPoint = i
                    root.model.select(i, 0, i, 0)
                }
                onPointDragged: (i) => root.model.select(anchorPoint, 0, i, 0)
                // точку перетащили: невыделенную - выделить, затем сдвинуть выделенное
                onValueDragged: (i, delta) => {
                    root.forceActiveFocus()
                    if (!root.model.isSelected(i, 0))
                        root.model.select(i, 0, i, 0)
                    root.model.shiftBy(delta)
                }
                onWheelStep: (steps, i) => {
                    if (root.canEdit && root.model.isSelected(i, 0))
                        valueBar.nudge(steps)
                }
            }
        }

    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:760;width:1240}
}
##^##*/
