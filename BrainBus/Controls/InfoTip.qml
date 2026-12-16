pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import QtQuick.Templates as T

// Подсказка-карточка: крупно полное название, ниже - короткое описание и строка подробностей
// (имя параметра, единицы, пределы). Появляется при наведении мыши через delay мс (уходит вместе
// с мышью) или сразу по правой кнопке - тогда закреплена до щелчка мимо / Esc / правой кнопки.
// Нажатие левой - подсказка убирается и до ухода мыши с элемента не появляется.
// url - страница описания на сайте: внизу кнопка «Описание на сайте» (открывает браузер). Пока мышь на самой
// подсказке, она не закрывается - до кнопки можно дойти. Пути к файлам репозитория (docs/....md) в тексте
// не показываются: у человека их не открыть (они для AI и разработчика).
// Кладётся внутрь элемента (кнопки, вкладки, строки) и занимает его целиком; левые нажатия не
// перехватывает.
//
//   ModuleButton { InfoTip { title: "Датчики"; text: "Температуры, давления ..." } }
Item {
    id: root

    property string title: ""
    property string text: ""
    property string details: ""
    property string url: ""
    readonly property string shownText: root.text.replace(/\s*\(?\b(?:docs|tools|lib|firmware)\/[^\s()]+\.(?:md|cpp|hpp|py)\)?/g, "").trim()
    property int delay: 700
    // показывать под элементом (true) или справа от него
    property bool below: true

    anchors.fill: parent
    readonly property bool hasContent: title !== "" || shownText !== ""

    // открыта правой кнопкой - «закреплена»: не закрывается уходом мыши, только щелчком мимо
    property bool pinned: false

    // нажали левой (выбрали, открыли список) - подсказка закрывается и больше не появляется,
    // пока мышь не уйдёт с элемента: не перегораживает то, с чем работают
    property bool used: false
    HoverHandler {
        id: hover
        onHoveredChanged: if (!hovered) root.used = false
    }
    PointHandler {
        acceptedButtons: Qt.LeftButton
        onActiveChanged: if (active) {
            root.used = true
            if (!root.pinned) tip.close()
        }
    }
    Timer {
        interval: root.delay
        running: hover.hovered && root.hasContent && !tip.opened && !root.used
        onTriggered: tip.open()
    }
    // мышь ушла и с элемента, и с подсказки - закрыть с небольшой задержкой (без мигания на границе;
    // успеть перевести мышь с элемента на подсказку)
    Timer {
        interval: 300
        running: tip.opened && !root.pinned && !hover.hovered && !tipHover.hovered
        onTriggered: tip.close()
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: {
            if (tip.opened && root.pinned) { tip.close(); return }
            if (!root.hasContent) return
            root.pinned = true
            tip.open()
        }
    }

    T.ToolTip {
        id: tip
        x: root.below ? 0 : root.width + 8
        y: root.below ? root.height + 6 : 0
        padding: 14
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
        onClosed: root.pinned = false
        implicitWidth: Math.min(440, Math.max(titleText.implicitWidth + 28, bodyText.implicitWidth, detailsText.implicitWidth,
                                              siteButton.visible ? siteButton.implicitWidth : 0) + 2 * padding)
        implicitHeight: col.implicitHeight + 2 * padding

        contentItem: Column {
            id: col
            spacing: 8
            // заголовок со значком «i» в кружке
            Row {
                spacing: 8
                visible: root.title !== ""
                Rectangle {
                    width: 20
                    height: 20
                    radius: 10
                    color: Theme.accentHover
                    Text {
                        anchors.centerIn: parent
                        text: "i"
                        color: "#FFFFFF"
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }
                }
                Text {
                    id: titleText
                    width: Math.min(implicitWidth, 388)
                    text: root.title
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontNormal + 3
                    font.bold: true
                    wrapMode: Text.WordWrap
                }
            }
            Text {
                id: bodyText
                width: Math.min(implicitWidth, 416)
                text: root.shownText
                visible: text !== ""
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontNormal
                wrapMode: Text.WordWrap
                lineHeight: 1.15
            }
            Text {
                id: detailsText
                width: Math.min(implicitWidth, 416)
                text: root.details
                visible: text !== ""
                color: Theme.accentBright
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            // описание на сайте: кнопка (не ссылка в тексте - её в подсказке не нажать)
            SmallButton {
                id: siteButton
                visible: root.url !== ""
                text: qsTr("Description on the site") + "  ↗"
                onClicked: {
                    Qt.openUrlExternally(root.url)
                    tip.close()
                }
                HoverTip { text: root.url }
            }
        }

        // без рамки (владелец 2026-11-10): светлая подложка с тенью
        background: Item {
            HoverHandler { id: tipHover }   // мышь на подсказке - не закрывать
            Rectangle {
                anchors.fill: parent
                radius: Theme.plateRadius
                color: Theme.tipPlate
                layer.enabled: true
                layer.effect: MultiEffect {
                    shadowEnabled: true
                    shadowColor: "#E0000000"
                    shadowBlur: 0.9
                    shadowVerticalOffset: 6
                    shadowHorizontalOffset: 2
                }
            }
        }
    }
}
