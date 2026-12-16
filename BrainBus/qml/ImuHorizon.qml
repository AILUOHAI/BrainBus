pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import BrainBus.Controls

ColumnLayout {
    id: instrument
    property bool hasData: false
    property real roll: 0
    property real pitch: 0
    property real accelX: 0
    property real accelY: 0

    spacing: Theme.spacing
    component Face: Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: width
        radius: Theme.radiusLarge
        color: Theme.plot
        border.color: Theme.border
    }

    FormHead { text: qsTr("Artificial horizon") }
    Face {
        Item {
            id: attitude
            anchors.fill: parent
            anchors.margins: Theme.spacing
            clip: true

            // Неподвижные риски по краям отмечают нулевую линию панели.
            Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 11; height: 2; color: Theme.textSecondary }
            Rectangle { anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; width: 11; height: 2; color: Theme.textSecondary }
            Item {
                anchors.fill: parent
                anchors.margins: 14
                clip: true
                visible: instrument.hasData
                Item {
                    anchors.fill: parent
                    rotation: instrument.roll
                    Rectangle {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: Math.max(-1, Math.min(1, instrument.pitch / 90)) * (parent.height / 2 - 3)
                        width: parent.width * 2
                        height: 2
                        color: Theme.accentBright
                        antialiasing: true
                    }
                }
            }
            Rectangle {
                anchors.centerIn: parent
                width: 6; height: 6; radius: 3
                color: Theme.text
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: Theme.spacingSmall
        FormHead { text: qsTr("Acceleration") }
        Item { Layout.fillWidth: true }
        HintText { text: "±1 g" }
    }
    Face {
        Item {
            id: plane
            anchors.fill: parent
            anchors.margins: Theme.padding
            Rectangle { anchors.centerIn: parent; width: parent.width; height: 1; color: Theme.borderGrid }
            Rectangle { anchors.centerIn: parent; width: 1; height: parent.height; color: Theme.borderGrid }
            Text { anchors.top: parent.top; anchors.horizontalCenter: parent.horizontalCenter; anchors.horizontalCenterOffset: 12; text: "+Y"; font.pixelSize: Theme.fontTiny; color: Theme.textSecondary }
            Text { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: -10; text: "+X"; font.pixelSize: Theme.fontTiny; color: Theme.textSecondary }
            Rectangle {
                anchors.centerIn: parent
                width: 5; height: 5
                radius: width / 2
                color: Theme.textMuted
            }
            Rectangle {
                // Оси панели: положительный X вправо, положительный Y к носу (вверх на экране).
                // За пределами шкалы метка остаётся на краю, справа выводится полное значение.
                visible: instrument.hasData
                width: 12; height: width; radius: width / 2
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: Math.max(-1, Math.min(1, instrument.accelX)) * (plane.width - width) / 2
                anchors.verticalCenterOffset: -Math.max(-1, Math.min(1, instrument.accelY)) * (plane.height - height) / 2
                color: Theme.accentBright
                border.color: Theme.text
            }
        }
    }
}
