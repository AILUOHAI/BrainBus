pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Предупреждения» -> «Лампы»: какие лампы и окно ошибок показывает панель.
// Подложки как у GDI-8: «Лампы предупреждений», «Окно ошибок». Изменения - черновик DeviceConfig,
// в панель - «Отправить» / «Сохранить в панель» (левое меню).
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 120)
        spacing: Theme.plateGap

        PlateGroup {
            title: qsTr("Warning lamps")
            tip: qsTr("A lamp lights on the dash when its value leaves the normal range")
            Repeater {
                model: DeviceConfig.lamps
                delegate: ToggleRow {
                    required property var modelData
                    Layout.fillWidth: true
                    label: modelData.label
                    description: modelData.description
                    descriptionTip: true
                    checked: modelData.on
                    onToggled: (on) => DeviceConfig.setFeature(modelData.bit, on)
                }
            }
        }

        PlateGroup {
            title: qsTr("Error window")
            ToggleRow {
                Layout.fillWidth: true
                label: DeviceConfig.dtcWindow.label
                description: DeviceConfig.dtcWindow.description
                descriptionTip: true
                checked: DeviceConfig.dtcWindow.on
                onToggled: (on) => DeviceConfig.setFeature(DeviceConfig.dtcWindow.bit, on)
            }
        }

        HintText {
            Layout.fillWidth: true
            visible: !DeviceConfig.valid
            text: DeviceLink.connected ? qsTr("Reading from the dash...") : qsTr("Connect to the dash")
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:860;width:1260}
}
##^##*/
