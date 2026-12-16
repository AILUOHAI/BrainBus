pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import QtQuick.Shapes
import QtQuick.Templates as T

// Вкладки «как в браузере»: выбранная выше и шире и одной формой переходит в полосу под ней
// (плавные вогнутые скругления у основания), невыбранные - ниже, сидят на полосе. Полоса - верх
// панели содержимого (contentColor). Без обводок - только тени (тень панели с выбранной вкладкой
// рисует ModuleShell по activeX / activeW). Не помещаются - прокрутка стрелками ‹ ›.
//
//   BrowserTabs {
//       model: [{title: "Тарировка", icon: "qrc:/.../calib.svg", enabled: true, reason: "",
//                tipTitle: "...", tipText: "...", tipDetails: "...", tipUrl: "..."}, ...]   // tip* - подсказка (InfoTip)
//       currentIndex: 0
//       onActivated: (i) => ...
//   }
// closable - на выбранной вкладке «✕» (сигнал closeRequested(index); логгер: убрать набор графиков).
Item {
    id: root

    property var model: []
    property int currentIndex: 0
    property color contentColor: Theme.card
    property color outline: Theme.accentBright   // цвет текста выбранной вкладки
    property bool compact: false                  // маленькие вкладки (узкая панель): мельче шрифт и поля
    property bool closable: false                 // «✕» на выбранной вкладке
    signal closeRequested(int index)
    readonly property int fontPx: compact ? Theme.fontSmall : Theme.fontNormal
    // положение выбранной вкладки (для тени снаружи)
    readonly property real activeX: shape.ax
    readonly property real activeW: shape.aw
    signal activated(int index)

    readonly property int barH: 8               // полоса под вкладками (верх панели)
    readonly property int tabH: compact ? 24 : 30   // невыбранная
    readonly property int activeH: height - barH // выбранная - во всю высоту
    readonly property int fillet: 8             // вогнутое скругление у основания выбранной
    readonly property bool overflow: !compact && row.width > root.width - 12
    property real scroll: 0

    implicitHeight: compact ? 34 : 46
    clip: true

    function current() { return tabs.itemAt(root.currentIndex) }
    // выбранная - в видимой части
    function reveal() {
        if (root.compact) {
            scroll = 0
            return
        }
        const it = current()
        if (!it) return
        const room = root.width - (root.overflow ? 70 : 12)
        if (it.x - scroll < 0) scroll = Math.max(0, it.x - 6)
        else if (it.x + it.width - scroll > room) scroll = it.x + it.width - room + 6
    }
    onCurrentIndexChanged: Qt.callLater(reveal)
    onWidthChanged: Qt.callLater(reveal)
    Behavior on scroll { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }

    // ── невыбранные вкладки (под полосой) ────────────────────────────────────
    Row {
        id: row
        z: 1                           // над фигурой: вкладки получают мышь
        x: 6 - root.scroll
        y: 0
        height: root.height
        spacing: 3

        Repeater {
            id: tabs
            model: root.model

            delegate: T.AbstractButton {
                id: tab
                required property int index
                required property var modelData
                readonly property bool current: index === root.currentIndex
                readonly property bool available: modelData.enabled !== false

                y: current ? 0 : root.activeH - root.tabH
                height: current ? root.activeH : root.tabH
                // compact - все вкладки поровну на всю ширину (без прокрутки - не сдвигаются при выборе)
                width: root.compact ? Math.floor((root.width - 12 - row.spacing * Math.max(0, tabs.count - 1)) / Math.max(1, tabs.count))
                                    : Math.min(300, label.implicitWidth + (img.visible ? 24 : 0) + (current ? 46 : 30)
                                                    + (current && root.closable ? 24 : 0))
                hoverEnabled: true
                onClicked: root.activated(index)

                // невыбранная: серый «ярлык» со скруглением сверху, низ - ровно на верхней кромке полосы
                background: Rectangle {
                    visible: !tab.current
                    height: parent.height
                    radius: 7
                    // нижние углы - прямые (ярлык стоит на полосе)
                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 8
                        color: "#2E363C"
                        border.width: 0
                    }
                    gradient: Gradient {
                        GradientStop { position: 0; color: tab.hovered && tab.available ? "#56636D" : "#48535C" }
                        GradientStop { position: 1; color: "#2E363C" }
                    }
                    layer.enabled: true
                    layer.effect: MultiEffect {
                        shadowEnabled: true
                        shadowColor: "#90000000"
                        shadowBlur: 0.45
                        shadowHorizontalOffset: 2
                        shadowVerticalOffset: -1
                    }
                }

                contentItem: Item {
                    Row {
                        visible: !tab.current      // выбранную рисует слой над фигурой
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: tab.current ? -1 : 1
                        spacing: 8
                        Image {
                            id: img
                            anchors.verticalCenter: parent.verticalCenter
                            visible: (tab.modelData.icon ?? "") !== ""
                            width: tab.current ? 18 : 15
                            height: width
                            sourceSize: Qt.size(36, 36)
                            source: tab.modelData.icon ?? ""
                            opacity: tab.available ? (tab.current ? 1.0 : 0.75) : 0.3
                        }
                        Text {
                            id: label
                            anchors.verticalCenter: parent.verticalCenter
                            text: tab.modelData.title ?? ""
                            font.family: Theme.fontFamily
                            font.pixelSize: tab.current ? root.fontPx + 1 : root.fontPx
                            font.bold: tab.current
                            color: !tab.available ? Theme.textMuted
                                 : tab.current ? root.outline : "#C9D3DA"
                            elide: Text.ElideRight
                        }
                    }
                }

                HoverTip {
                    text: tab.modelData.reason ?? ""
                    visible: !tab.available && tab.hovered && text !== ""
                }
                // наведение (с задержкой) или правая кнопка - полное название и описание
                InfoTip {
                    enabled: tab.available
                    title: tab.modelData.tipTitle ?? ""
                    text: tab.modelData.tipText ?? ""
                    details: tab.modelData.tipDetails ?? ""
                    url: tab.modelData.tipUrl ?? ""
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }

    // ── полоса + выбранная вкладка: одна фигура (без обводки) ───────────────
    Shape {
        id: shape
        anchors.fill: parent
        z: 0
        preferredRendererType: Shape.CurveRenderer

        // tabs.count - пересчёт, когда набор вкладок сменился
        readonly property Item cur: tabs.count > 0 ? root.current() : null
        readonly property real ax: cur ? cur.x + row.x : -1000
        readonly property real aw: cur ? cur.width : 0
        readonly property real bt: root.height - root.barH   // верх полосы
        readonly property real r: 8                          // скругление вкладки сверху
        readonly property real f: root.fillet

        ShapePath {
            fillColor: root.contentColor
            strokeColor: "transparent"
            strokeWidth: 0
            joinStyle: ShapePath.RoundJoin
            startX: 0.8
            startY: root.height + 2

            PathLine { x: 0.8; y: shape.bt + 6 }
            PathQuad { x: 6.8; y: shape.bt; controlX: 0.8; controlY: shape.bt }
            PathLine { x: Math.max(6.8, shape.ax - shape.f); y: shape.bt }
            // вогнутое скругление у основания выбранной вкладки
            PathQuad { x: shape.ax; y: shape.bt - shape.f; controlX: shape.ax; controlY: shape.bt }
            PathLine { x: shape.ax; y: shape.r }
            PathQuad { x: shape.ax + shape.r; y: 0.8; controlX: shape.ax; controlY: 0.8 }
            PathLine { x: shape.ax + shape.aw - shape.r; y: 0.8 }
            PathQuad { x: shape.ax + shape.aw; y: shape.r; controlX: shape.ax + shape.aw; controlY: 0.8 }
            PathLine { x: shape.ax + shape.aw; y: shape.bt - shape.f }
            PathQuad { x: shape.ax + shape.aw + shape.f; y: shape.bt; controlX: shape.ax + shape.aw; controlY: shape.bt }
            PathLine { x: root.width - 6.8; y: shape.bt }
            PathQuad { x: root.width - 0.8; y: shape.bt + 6; controlX: root.width - 0.8; controlY: shape.bt }
            PathLine { x: root.width - 0.8; y: root.height + 2 }
        }
    }

    // выбранная вкладка (текст и значок) - поверх фигуры (мышь - у вкладки в row под ней)
    Item {
        z: 2
        x: shape.ax
        width: shape.aw
        height: root.activeH
        visible: shape.cur !== null
        Row {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -1
            spacing: 8
            Image {
                anchors.verticalCenter: parent.verticalCenter
                visible: (root.model[root.currentIndex]?.icon ?? "") !== ""
                width: 18
                height: 18
                sourceSize: Qt.size(36, 36)
                source: root.model[root.currentIndex]?.icon ?? ""
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.model[root.currentIndex]?.title ?? ""
                font.family: Theme.fontFamily
                font.pixelSize: root.fontPx + 1
                font.bold: true
                color: root.outline
            }
            // убрать вкладку
            Text {
                visible: root.closable
                anchors.verticalCenter: parent.verticalCenter
                text: "✕"
                color: closeArea.containsMouse ? Theme.text : Theme.textSecondary
                font.pixelSize: root.fontPx
                MouseArea {
                    id: closeArea
                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.closeRequested(root.currentIndex)
                }
            }
        }
    }

    // ── прокрутка ────────────────────────────────────────────────────────────
    Row {
        z: 3
        visible: root.overflow
        anchors.right: parent.right
        anchors.rightMargin: 4
        y: root.activeH - root.tabH
        spacing: 2
        Repeater {
            model: [-1, 1]
            delegate: T.AbstractButton {
                id: arrow
                required property int modelData
                width: 30
                height: root.tabH - 2
                onClicked: root.scroll = Math.max(0, Math.min(row.width - root.width + 76,
                                                              root.scroll + modelData * root.width * 0.6))
                background: Rectangle {
                    radius: 6
                    color: arrow.hovered ? Theme.buttonHover : "#2A3238"
                }
                contentItem: Text {
                    text: arrow.modelData < 0 ? "‹" : "›"
                    color: Theme.text
                    font.pixelSize: 18
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }
}
