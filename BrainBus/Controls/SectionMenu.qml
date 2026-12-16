import QtQuick
import QtQuick.Layouts

// Левое меню панели вкладки (внутри SectionPanel): сверху заголовок и подзаголовок, ниже - то,
// что вложено, колонкой. Прижать к низу - распорка Item { Layout.fillHeight: true } перед
// нижними элементами. Элементам ставьте Layout.fillWidth: true.
//
//   SectionMenu {
//       title: qsTr("ЭБУ");  subtitle: EcuLink.statusText
//       SectionTitle { text: qsTr("Подключение") }
//       LargeButton { Layout.fillWidth: true }
//       Item { Layout.fillHeight: true }
//       HintText { Layout.fillWidth: true }
//   }
Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    default property alias content: column.data

    Layout.preferredWidth: Theme.menuWidth
    Layout.fillHeight: true
    implicitWidth: Theme.menuWidth
    implicitHeight: 400
    radius: Theme.radius
    color: Theme.surface

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: Theme.spacing

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 4
            visible: root.title !== ""
            text: root.title
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontHeader
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            visible: root.subtitle !== ""
            text: root.subtitle
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        Item { Layout.preferredHeight: 8 }

        ColumnLayout {
            id: column
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacing
        }
    }
}
