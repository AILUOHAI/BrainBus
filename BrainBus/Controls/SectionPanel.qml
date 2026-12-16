import QtQuick
import QtQuick.Layouts

// Большая панель вкладки главного окна: подложка и ряд, в который кладётся всё, что внутри -
// слева меню (SectionMenu), справа содержимое. Только вложение, без списков-свойств: так
// дизайнер Qt Creator рисует и двигает элементы как есть.
//
//   SectionPanel {
//       SectionMenu {                          // слева
//           title: qsTr("Калибровки")
//           LargeButton { Layout.fillWidth: true }
//           Item { Layout.fillHeight: true }   // ниже - прижато к низу меню
//           HintText { ... }
//       }
//       Flickable {                            // справа
//           Layout.fillWidth: true; Layout.fillHeight: true; Layout.margins: 10
//       }
//   }
Item {
    id: root

    default property alias content: row.data

    implicitWidth: 900
    implicitHeight: 520

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusLarge
        opacity: 0.825
        color: Theme.panel
        border.width: 1
        border.color: Theme.border
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: 6
    }
}
