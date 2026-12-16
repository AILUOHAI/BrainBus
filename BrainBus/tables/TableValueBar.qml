pragma ComponentBehavior: Bound
import QtQuick
import BrainBus.Controls

// Панель инструментов над таблицей (карта / кривая) - группы крупных кнопок на подложках
// (владелец 2026-11-10: «кнопки побольше, со значками, разбить на группы»):
//   «Выделение» (карта): прямоугольник / кисть / лассо - чем выделяет левая кнопка мыши (tool),
//                        всё, снять. Правая кнопка с протяжкой - всегда кисть, колесо зажато - лассо,
//                        Ctrl - добавить к выделенному.
//   «Правка»: интерполяция ↔ / ↕, сгладить (края выделенного неподвижны), отменить.
//   «Колесо и стрелки»: ± / % / × - что делают колесо над выделенным, ↑/↓ (Shift ×10), PageUp/Down
//                        (±10 шагов); число - шаг (колесо над кнопкой - изменить шаг).
//   «Значение»: поле (25 - задать, +5 - прибавить, 10% - проценты, *1.1 - умножить) и «Применить».
//   Вложенное (extra) - свои группы редактора (у карты - «Вид»: 2D, 3D, 2D+3D, сброс вида).
// Ниже - строка: что выделено и результат операции. Не помещается по ширине - группы переносятся.
//
//   TableValueBar { model: someTableModel; isMap: true; enabled: можно менять; onApplied: фокус таблице }
Item {
    id: root

    required property TableModel model
    property bool isMap: false
    property int tool: 0            // 0 прямоугольник, 1 кисть, 2 лассо (левая кнопка на 2D-сетке)
    default property alias extra: flow.data
    signal applied()   // применили (Enter / кнопка) - фокус вернуть таблице

    property string op: "+"
    // шаги действий (меняются колесом над кнопкой)
    property real addStep: model.step > 0 ? model.step : 1
    property real pctStep: 1
    property real mulStep: 1.05

    onAddStepChanged: if (root.model.step !== addStep) root.model.step = addStep   // шаг перетаскивания на графике

    function fmt(v) { return Number(v.toPrecision(4)).toString() }
    function stepText(o) {
        return o === "+" ? fmt(addStep) : o === "%" ? fmt(pctStep) : o === "*" ? fmt(mulStep) : ""
    }
    // текст поля -> {op, value}: «25» задать, «+5» прибавить, «10%» проценты, «*1.1» / «x1.1» умножить
    function parse(t) {
        let s = t.trim().replace(/,/g, ".").replace(/\s+/g, "")
        if (s === "") return null
        let op = "="
        if (/^[*x×]/i.test(s)) { op = "*"; s = s.slice(1) }
        else if (s.endsWith("%")) { op = "%"; s = s.slice(0, -1) }
        else if (s.startsWith("+")) { op = "+"; s = s.slice(1) }
        const v = Number(s)
        return s === "" || isNaN(v) ? null : { op: op, value: String(v) }
    }
    // выделенным - выбранным действием steps шагов (колесо, стрелки)
    function nudge(steps) {
        if (!root.model.hasSelection) return
        if (op === "%") root.model.applyOp("%", String(pctStep * steps))
        else if (op === "*") root.model.applyOp("*", String(Math.pow(mulStep, steps)))
        else root.model.applyOp("+", String(addStep * steps))
    }
    // колесо над кнопкой: шаг действия (Shift - ×10)
    function adjust(o, up, big) {
        const k = big ? 10 : 1
        if (o === "+") addStep = Math.max(1e-3, Number((addStep + (up ? 1 : -1) * k * stepUnit(addStep)).toPrecision(4)))
        else if (o === "%") pctStep = Math.max(0.1, Number((pctStep + (up ? 1 : -1) * k * (pctStep < 1 ? 0.1 : 1)).toPrecision(3)))
        else if (o === "*") mulStep = Math.max(1.001, Number((mulStep + (up ? 1 : -1) * k * 0.01).toPrecision(4)))
    }
    function stepUnit(v) { return v >= 10 ? 1 : v >= 1 ? (root.model.decimals > 0 ? 0.5 : 1) : 0.1 }
    // ввод с таблицы: первый символ - в поле
    function startTyping(ch) {
        valueInput.text = ch
        valueInput.forceActiveFocus()
        valueInput.cursorPosition = valueInput.text.length
    }
    function run() {
        const c = parse(valueInput.text)
        if (!c) return
        root.model.applyOp(c.op, c.value)
        root.applied()
    }

    implicitHeight: flow.implicitHeight + status.implicitHeight + 8

    Flow {
        id: flow
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Theme.plateGap

        ToolGroup {
            title: qsTr("Selection")
            ToolIconButton {
                visible: root.isMap
                iconName: "t_sel_rect"
                text: qsTr("Rectangle")
                checked: root.tool === 0
                onClicked: root.tool = 0
                InfoTip { text: qsTr("Left button draws a rectangle. Ctrl - add to the selection.") }
            }
            ToolIconButton {
                visible: root.isMap
                iconName: "t_sel_brush"
                text: qsTr("Brush")
                checked: root.tool === 1
                onClicked: root.tool = 1
                InfoTip { text: qsTr("Cells under the mouse are selected while you drag - any shape. The right button with a drag is always the brush. Ctrl - add.") }
            }
            ToolIconButton {
                visible: root.isMap
                iconName: "t_sel_lasso"
                text: qsTr("Lasso")
                checked: root.tool === 2
                onClicked: root.tool = 2
                InfoTip { text: qsTr("Draw a closed line around the area - the cells inside are selected. The wheel button pressed and dragged is always the lasso. Ctrl - add.") }
            }
            ToolIconButton {
                iconName: "t_sel_all"
                text: qsTr("All")
                enabled: root.model.loaded
                onClicked: root.model.selectAll()
            }
            ToolIconButton {
                iconName: "t_sel_clear"
                text: qsTr("Clear")
                enabled: root.model.hasSelection
                onClicked: root.model.clearSelection()
            }
        }

        ToolGroup {
            title: qsTr("Edit")
            ToolIconButton {
                iconName: "t_interp_h"
                text: root.isMap ? qsTr("Interp. ↔") : qsTr("Interpolate")
                enabled: root.enabled && root.model.hasSelection
                onClicked: root.model.interpolateH()
                InfoTip { text: root.isMap ? qsTr("Horizontal: straight line between the left and right cells of each selected piece of a row")
                                           : qsTr("Straight line between the first and last selected points") }
            }
            ToolIconButton {
                visible: root.isMap
                iconName: "t_interp_v"
                text: qsTr("Interp. ↕")
                enabled: root.enabled && root.model.hasSelection
                onClicked: root.model.interpolateV()
                InfoTip { text: qsTr("Vertical: straight line between the top and bottom cells of each selected piece of a column") }
            }
            ToolIconButton {
                iconName: "t_smooth"
                text: qsTr("Smooth")
                enabled: root.enabled && root.model.hasSelection
                onClicked: root.model.smooth()
                InfoTip { text: qsTr("Smoothing inside the selection: the edge of the selected area stays in place, only the inside moves. Click several times for more.") }
            }
            ToolIconButton {
                iconName: "t_undo"
                text: qsTr("Undo")
                enabled: root.enabled && root.model.loaded
                onClicked: root.model.undo()
            }
        }

        // шаг колеса и стрелок: выбранное - залито, шаг - числом под знаком
        ToolGroup {
            title: qsTr("Wheel and arrows")
            Repeater {
                model: [{ op: "+", icon: "±" }, { op: "%", icon: "%" }, { op: "*", icon: "×" }]
                delegate: ButtonBase {
                    id: opBtn
                    required property var modelData
                    implicitWidth: Theme.toolButtonW
                    implicitHeight: Theme.toolButtonH
                    checked: root.op === modelData.op
                    enabled: root.enabled
                    onClicked: root.op = opBtn.modelData.op
                    contentItem: Column {
                        spacing: 0
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: opBtn.modelData.icon
                            color: opBtn.textColor
                            font.pixelSize: Theme.fontTitle
                            font.bold: true
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.stepText(opBtn.modelData.op)
                            color: opBtn.textColor
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                    WheelHandler {
                        onWheel: (w) => {
                            root.op = opBtn.modelData.op
                            root.adjust(opBtn.modelData.op, w.angleDelta.y > 0, (w.modifiers & Qt.ShiftModifier) !== 0)
                        }
                    }
                    InfoTip {
                        title: opBtn.modelData.op === "+" ? qsTr("± add") : opBtn.modelData.op === "%" ? qsTr("% percent") : qsTr("× multiply")
                        text: qsTr("Pressed - the wheel over the selection and the arrows ↑/↓ use this action with its step. Wheel over this button - change the step (Shift - ×10).")
                    }
                }
            }
        }

        // поле и «Применить» - того же размера, что кнопки соседних групп
        ToolGroup {
            title: qsTr("Value")
            InputField {
                id: valueInput
                width: 2 * Theme.toolButtonW + 6
                height: Theme.toolButtonH
                monospace: true
                font.pixelSize: Theme.fontLarge
                enabled: root.enabled && root.model.hasSelection
                placeholderText: "25 +5 10% *1.1"
                onAccepted: root.run()
                InfoTip {
                    title: qsTr("Value for the selected cells")
                    text: qsTr("25 - set · +5 or +-5 - add · 10% or -10% - percent · *1.1 or x1.1 - multiply. Enter or «Apply». Typing on the table starts here.")
                }
            }
            ToolIconButton {
                kind: ButtonBase.Accent
                iconName: "t_apply"
                text: qsTr("Apply")
                enabled: root.enabled && root.model.hasSelection && root.parse(valueInput.text) !== null
                onClicked: root.run()
            }
        }
    }
    HintText {
        id: status
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: flow.bottom
        anchors.topMargin: 6
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        // рабочая точка («● Двигатель сейчас: ...»), выделенное, результат операции
        text: (root.model.cursorText !== "" ? "●  " + root.model.cursorText + "     " : "")
              + (root.model.hasSelection ? root.model.selectionText + (root.model.statusText !== "" ? "  ·  " + root.model.statusText : "")
                                         : root.model.statusText)
        color: root.model.lastOk ? Theme.textSecondary : Theme.error
    }
}
