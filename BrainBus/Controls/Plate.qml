import QtQuick
import QtQuick.Effects

// Подложка группы (владелец 2026-11-10): залитый прямоугольник светлее фона вкладки с тенью, без обводки.
// Объединяет то, что относится к одному узлу: приборы датчиков вместе с их выбором, мост мотора,
// упоры, регулятор. Тень - только у подложки (слой на фоне), не у текста внутри.
//
//   Plate { Layout.fillWidth: true; Layout.preferredHeight: box.implicitHeight + 28
//           ColumnLayout { id: box; anchors.fill: parent; anchors.margins: 14 } }
Item {
    id: root
    default property alias content: inner.data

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
    Item {
        id: inner
        anchors.fill: parent
    }
}
