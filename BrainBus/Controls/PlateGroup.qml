import QtQuick
import QtQuick.Effects
import QtQuick.Layouts

// Часть вкладки на подложке (владелец 2026-11-10: «как на заслонке - на всех вкладках»):
// залитый прямоугольник с тенью без обводки, сверху заголовок части (FormHead: крупнее, бирюзовый)
// и «i», ниже - строки (SettingRow / TextRow / ParamRow ...) столбиком. Строки внутри подложки
// без своей карточки (onPlate) - только подпись и поле, чтобы не было «рамка в рамке».
// Подложки вкладки стоят столбиком / в ряд со щелью Theme.plateGap, растянуты на всю ширину.
//
//   PlateGroup { title: qsTr("Цилиндры"); SettingRow { ... } TextRow { ... } }
Item {
    id: root

    property string title: ""
    property string tip: ""
    default property alias rows: box.data

    Layout.fillWidth: true
    implicitWidth: Theme.contentMaxWidth
    implicitHeight: box.implicitHeight + 2 * Theme.platePad

    Rectangle {
        anchors.fill: parent
        radius: Theme.plateRadius
        color: Theme.plate
        layer.enabled: true
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: "#C0000000"
            shadowBlur: 0.7
            shadowVerticalOffset: 4
            shadowHorizontalOffset: 2
        }
    }
    ColumnLayout {
        id: box
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: Theme.platePad
        spacing: 4
        RowLayout {
            visible: root.title !== ""
            Layout.bottomMargin: 4
            spacing: 8
            FormHead { text: root.title }
            InfoMark { visible: root.tip !== ""; title: root.title; text: root.tip }
        }
    }
    // строки внутри - без своей карточки (и те, что Repeater создаёт позже)
    function mark() {
        for (const c of box.children) if (c && c.onPlate !== undefined) c.onPlate = true
    }
    Component.onCompleted: mark()
    Connections {
        target: box
        function onChildrenChanged() { root.mark() }
    }
}
