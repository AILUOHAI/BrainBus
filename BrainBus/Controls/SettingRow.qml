import QtQuick
import QtQuick.Layouts

// Строка настройки: слева название и пояснение, справа - элемент управления
// (то, что положено внутрь строки). Основа ToggleRow / NumberRow / TextRow.
// descriptionTip: true - пояснение не под названием, а во всплывающей подсказке значка «i» (строка
// короче, подробности - по наведению; так - во вкладках «от простого к сложному»).
//
//   SettingRow {
//       label: qsTr("Скорость")
//       MediumButton { text: "..." }
//   }
Card {
    id: root

    property string label: ""
    property string description: ""
    property bool descriptionTip: false
    // на подложке (PlateGroup ставит сам): без своей карточки - подпись и поле прямо на подложке
    property bool onPlate: false
    default property alias control: slot.data
    color: onPlate ? "transparent" : Theme.card

    implicitWidth: Theme.contentMaxWidth
    implicitHeight: onPlate ? Theme.rowHeight - 8 : Theme.rowHeight

    RowLayout {
        anchors.fill: parent
        // на подложке - ровно по заголовку части, без своего отступа
        anchors.leftMargin: root.onPlate ? 0 : Theme.padding
        anchors.rightMargin: root.onPlate ? 0 : 10
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text {
                    Layout.fillWidth: !root.descriptionTip || root.description === ""
                    text: root.label
                    color: root.enabled ? Theme.text : Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    elide: Text.ElideRight
                }
                InfoMark {
                    visible: root.descriptionTip && root.description !== ""
                    title: root.label
                    text: root.description
                }
                Item {
                    Layout.fillWidth: true
                    visible: root.descriptionTip && root.description !== ""
                }
            }
            Text {
                Layout.fillWidth: true
                visible: !root.descriptionTip && root.description !== ""
                text: root.description
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontTiny
                elide: Text.ElideRight
            }
        }

        Item {
            id: slot
            Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
            implicitWidth: childrenRect.width
            implicitHeight: childrenRect.height
        }
    }
    // на подложке - тонкая линия под строкой (как в образце владельца 2026-11-10)
    Rectangle {
        visible: root.onPlate
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.plateLine
    }
}
