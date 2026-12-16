pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts

// Шаблон окна модуля: заголовок, слева столбец разделов (сверху - главные) и под ним панель
// модуля (sectionFooter, тёмная подложка), сверху вкладки
// выбранного раздела (как в браузере), под ними - содержимое вкладки (default-слот).
// Сколько разделов и вкладок - решает модель (данные), не шаблон.
//
//   ModuleShell {
//       title: "Датчики";  subtitle: "..."
//       sections: [{title, enabled, reason}, ...];  currentSection: 0
//       tabs:     [{title, icon, enabled, reason}, ...];  currentTab: 0
//       onSectionActivated: (i) => ...;  onTabActivated: (i) => ...
//       Item { ... содержимое вкладки ... }
//   }
Item {
    id: root

    property string title: ""
    property string subtitle: ""
    property url icon: ""
    property var sections: []
    property int currentSection: 0
    property var tabs: []
    property int currentTab: 0
    property int sectionWidth: 208      // постоянная (кнопка раздела 192 + поля подложки), не меняется
    default property alias content: body.data
    // под кнопками разделов - своя панель модуля (у «Триггера» - сообщения, запись, фильтры):
    // компонент, null - нет. Компонент, а не список элементов - дизайнер рисует шаблон как есть.
    property Component sectionFooter: null
    // внизу панели модуля - действия («Записать в блок»), всегда на одном месте; null - нет
    property Component sectionActions: null
    // вид: простой / подробный (подробные вкладки - карты регуляторов и т.п.); показывать переключатель
    property bool detailed: false
    property bool showDetailed: true
    signal detailedToggled(bool on)

    signal sectionActivated(int index)
    signal tabActivated(int index)

    // ── заголовок модуля ─────────────────────────────────────────────────────
    RowLayout {
        id: header
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 44
        spacing: 12

        Image {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            visible: root.icon.toString() !== ""
            source: root.icon
            sourceSize: Qt.size(60, 60)
        }
        Text {
            text: root.title
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontTitle
        }
        Text {
            Layout.fillWidth: true
            text: root.subtitle
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
    }

    // ── разделы (вертикально) и панель модуля под ними ───────────────────────
    // Обе - на тёмной подложке (как меню слева), каждая своя: кнопки разделов отдельно, панель
    // модуля отдельно. Внизу панели - действия модуля (sectionActions: «Записать в блок», над
    // ней при необходимости «Прочитать из блока») - всегда в одном месте, в любом разделе.
    ColumnLayout {
        id: sectionList
        anchors.left: parent.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 6
        width: root.sectionWidth
        spacing: 8

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: buttons.implicitHeight + 16
            radius: Theme.radius
            color: Theme.surface
            ColumnLayout {
                id: buttons
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 8
                spacing: 6
                Repeater {
                    model: root.sections
                    delegate: ModuleButton {
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        compact: true
                        text: modelData.title
                        checked: index === root.currentSection
                        available: modelData.enabled !== false
                        disabledReason: modelData.reason ?? ""
                        onClicked: root.sectionActivated(index)
                    }
                }
            }
        }
        // панель модуля: сверху - содержимое (прокрутка), снизу - действия
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.sectionFooter !== null || root.sectionActions !== null
            radius: Theme.radius
            color: Theme.surface
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 8
                Flickable {
                    ScrollBar.vertical: AppScrollBar {}   // ползунок сбоку (длинная страница)
                    id: footerScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: width
                    contentHeight: footer.item ? footer.item.implicitHeight : 0
                    interactive: contentHeight > height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    Loader {
                        id: footer
                        width: footerScroll.width
                        active: root.sectionFooter !== null
                        sourceComponent: root.sectionFooter
                        onItemChanged: if (item) item.width = Qt.binding(() => footer.width)
                    }
                }
                Loader {
                    id: actions
                    Layout.fillWidth: true
                    Layout.preferredHeight: item ? item.implicitHeight : 0
                    active: root.sectionActions !== null
                    sourceComponent: root.sectionActions
                    onItemChanged: if (item) item.width = Qt.binding(() => actions.width)
                }
            }
        }
        Item {
            Layout.fillHeight: true
            visible: root.sectionFooter === null && root.sectionActions === null
        }
    }

    // ── вкладки (горизонтально) + содержимое ─────────────────────────────────
    // Тень: силуэт «панель + выбранная вкладка» позади (сами вкладки и панель - без эффектов,
    // интерактивное содержимое не проходит через слой)
    Item {
        id: silhouette
        visible: false
        anchors.fill: card
        Rectangle {
            x: 0
            y: tabBar.height - tabBar.barH
            width: parent.width
            height: parent.height - y
            radius: Theme.radius
            color: Theme.card
        }
        Rectangle {
            x: tabBar.activeX
            y: 0
            width: tabBar.activeW
            height: tabBar.height - tabBar.barH + Theme.radius
            radius: 8
            color: Theme.card
        }
    }
    MultiEffect {
        source: silhouette
        anchors.fill: silhouette
        shadowEnabled: true
        shadowColor: "#D0000000"
        shadowBlur: 0.9
        shadowVerticalOffset: 5
        shadowHorizontalOffset: 2
    }
    Item {
        id: card
        anchors.left: sectionList.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 10
        anchors.topMargin: 2
    }

    BrowserTabs {
        id: tabBar
        z: 1                           // полоса вкладок поверх верха панели
        anchors.left: card.left
        anchors.right: card.right
        anchors.top: card.top
        model: root.tabs
        currentIndex: root.currentTab
        contentColor: Theme.card
        onActivated: (i) => root.tabActivated(i)
    }

    // панель содержимого - продолжение полосы вкладок (без обводки, тень - у силуэта)
    Rectangle {
        anchors.left: tabBar.left
        anchors.right: parent.right
        anchors.top: tabBar.bottom
        anchors.topMargin: -tabBar.barH   // верх панели = полоса вкладок
        anchors.bottom: parent.bottom
        color: Theme.card
        radius: Theme.radius

        Item {
            id: body
            anchors.fill: parent
            anchors.margins: 12
            anchors.topMargin: 12 + tabBar.barH
        }
    }
}
