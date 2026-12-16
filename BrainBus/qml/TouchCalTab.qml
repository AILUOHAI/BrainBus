pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// «Сервис» -> «Сенсорный экран»: калибровка сенсора панели «по краям».
//   «Начать» - панель перестаёт нажимать кнопки на экране и запоминает, докуда дошёл палец;
//   пользователь проводит пальцем по всем четырём краям экрана панели;
//   на картинке видно палец, пройденную область и пройденные края (зелёные);
//   «Сохранить» - панель растягивает касания на весь экран и пишет калибровку в EEPROM.
// Ушли со вкладки или пропала связь - панель выходит из калибровки сама, старая остаётся.
// Логика и опрос - C++ (backend/TouchCal), прошивка - touch_cal.c.
Flickable {
    id: root
    contentWidth: width
    contentHeight: col.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    Binding {
        target: TouchCal
        property: "active"
        value: root.visible
    }

    ColumnLayout {
        id: col
        width: Math.min(root.width, Theme.contentMaxWidth + 2 * Theme.platePad + 220)
        spacing: Theme.plateGap

        PlateGroup {
            title: qsTr("Touch screen calibration")
            tip: qsTr("If buttons near the edges of the dash screen respond only when pressed further inside, the touch area is smaller than the screen. Calibration stretches it to the whole screen.")

            HintText {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: TouchCal.calibrating
                      ? qsTr("Run the finger slowly along all four edges of the dash screen, right up to the frame. Edges that are reached turn green. The dash screen does not react to touches meanwhile.")
                      : qsTr("Press «Start», then run the finger along all four edges of the dash screen and press «Save».")
            }

            // ── картинка экрана панели (1280 x 480) ──
            Rectangle {
                id: screen
                Layout.fillWidth: true
                Layout.maximumWidth: 720
                Layout.preferredHeight: width * 480 / 1280
                Layout.topMargin: 6
                color: Theme.plot
                border.color: Theme.border
                border.width: 1
                radius: Theme.radiusSmall

                readonly property int edgeW: 6

                // пройденная область
                Rectangle {
                    visible: TouchCal.hasArea
                    x: TouchCal.areaLeft * screen.width
                    y: TouchCal.areaTop * screen.height
                    width: Math.max(2, (TouchCal.areaRight - TouchCal.areaLeft) * screen.width)
                    height: Math.max(2, (TouchCal.areaBottom - TouchCal.areaTop) * screen.height)
                    color: Qt.rgba(Theme.accentBright.r, Theme.accentBright.g, Theme.accentBright.b, 0.10)
                    border.color: Theme.accentBorder
                    border.width: 1
                }

                // края: серые - ещё нет, зелёные - пройдены
                component Edge: Rectangle {
                    property bool done: false
                    color: !TouchCal.calibrating ? "transparent" : done ? Theme.ok : Theme.warning
                    opacity: done ? 1.0 : 0.6
                }
                Edge { done: TouchCal.edgeLeft;   x: 0; y: 0; width: screen.edgeW; height: screen.height }
                Edge { done: TouchCal.edgeRight;  x: screen.width - width; y: 0; width: screen.edgeW; height: screen.height }
                Edge { done: TouchCal.edgeTop;    x: 0; y: 0; width: screen.width; height: screen.edgeW }
                Edge { done: TouchCal.edgeBottom; x: 0; y: screen.height - height; width: screen.width; height: screen.edgeW }

                // палец
                Rectangle {
                    visible: TouchCal.touchVisible
                    width: 18
                    height: 18
                    radius: 9
                    x: TouchCal.touchX * screen.width - width / 2
                    y: TouchCal.touchY * screen.height - height / 2
                    color: Theme.accentBright
                    border.color: Theme.text
                    border.width: 2
                }

                Text {
                    anchors.centerIn: parent
                    visible: !TouchCal.calibrating && !TouchCal.touchVisible
                    text: qsTr("Dash screen")
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontNormal
                }
            }

            RowLayout {
                Layout.topMargin: 6
                spacing: Theme.spacing
                MediumButton {
                    implicitWidth: Theme.buttonWidth
                    kind: TouchCal.calibrating ? ButtonBase.Normal : ButtonBase.Accent
                    text: TouchCal.calibrating ? qsTr("Start again") : qsTr("Start")
                    enabled: DeviceLink.connected
                    onClicked: TouchCal.start()
                }
                MediumButton {
                    implicitWidth: Theme.buttonWidth
                    kind: ButtonBase.Accent
                    text: qsTr("Save")
                    visible: TouchCal.calibrating
                    enabled: DeviceLink.connected && TouchCal.allEdges
                    onClicked: TouchCal.apply()
                    InfoTip { text: qsTr("Becomes active when all four edges are reached") }
                }
                MediumButton {
                    implicitWidth: Theme.buttonWidth
                    text: qsTr("Cancel")
                    visible: TouchCal.calibrating
                    enabled: DeviceLink.connected
                    onClicked: TouchCal.cancel()
                }
            }
            Text {
                Layout.fillWidth: true
                visible: text !== ""
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSmall
                color: TouchCal.lastOk ? Theme.ok : Theme.error
                text: TouchCal.statusText
            }
        }

        PlateGroup {
            title: qsTr("Current calibration")
            tip: qsTr("Raw values of the touch controller at the screen edges. Default - as in the factory firmware (0..2000).")
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("Calibration")
                value: !TouchCal.valid ? "—" : TouchCal.custom ? qsTr("Own (calibrated)") : qsTr("Default")
            }
            InfoRow {
                Layout.fillWidth: true
                label: qsTr("Edges (raw)")
                value: TouchCal.calText
            }
            MediumButton {
                Layout.topMargin: 6
                implicitWidth: Theme.buttonWidth
                kind: ButtonBase.Danger
                text: TouchCal.resetArmed ? qsTr("Really reset?") : qsTr("Default")
                enabled: DeviceLink.connected && TouchCal.valid && TouchCal.custom
                onClicked: TouchCal.resetPressed()
                InfoTip { text: qsTr("Return the default calibration and write it to the dash") }
            }
        }
    }
}
