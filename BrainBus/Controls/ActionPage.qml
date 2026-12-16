import QtQuick
import QtQuick.Layouts

// Страница настройки: слева узкая панель действий (кнопки, состояние),
// справа заголовок и содержимое.
//
//   ActionPage {
//       title: qsTr("CAN")
//       actions: [ MediumButton {...}, ... ]   // в левую панель, сверху вниз
//       Column { ... }                         // содержимое справа
//   }
// Элементам actions ставьте Layout.fillWidth: true.
Item {
    id: root

    property string title: ""
    property string subtitle: ""
    property int actionWidth: Theme.actionWidth

    property alias actions: actionColumn.data
    default property alias content: contentArea.data

    implicitWidth: 900
    implicitHeight: 520

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusLarge
        color: Theme.surface
        border.width: 1
        border.color: Theme.border
    }

    // ── Левая панель действий ─────────────────────────────────────────────────
    Card {
        id: leftPanel
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 10
        width: root.actionWidth

        ColumnLayout {
            id: actionColumn
            anchors.fill: parent
            anchors.margins: Theme.spacing
            spacing: Theme.spacingSmall
        }
    }

    // ── Заголовок ─────────────────────────────────────────────────────────────
    ColumnLayout {
        id: header
        anchors.left: leftPanel.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: Theme.spacingLarge
        anchors.rightMargin: Theme.spacingLarge
        anchors.topMargin: 12
        spacing: Theme.spacingSmall

        Text {
            Layout.fillWidth: true
            text: root.title
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontLarge
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            visible: root.subtitle !== ""
            text: root.subtitle
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
    }

    // ── Содержимое ────────────────────────────────────────────────────────────
    Item {
        id: contentArea
        anchors.left: leftPanel.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.spacingLarge
        anchors.rightMargin: Theme.spacingLarge
        anchors.topMargin: Theme.spacingLarge
        anchors.bottomMargin: 12
    }
}
