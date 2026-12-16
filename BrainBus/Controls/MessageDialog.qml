import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

// Модальное окно с вопросом и двумя кнопками, по центру главного окна.
//   MessageDialog {
//       title: qsTr("Ошибка"); text: "..."
//       acceptText: qsTr("Повторить"); rejectText: qsTr("Выйти")
//       onAccepted: ...; onRejected: ...
//   }
// Закрывается только кнопками (не по клику мимо и не по Esc).
// autoClose: false - окно не закрывается само, видимость задаёт привязка visible:
// (например, visible: FirmwareManager.failed).
T.Popup {
    id: root

    property string title: ""
    property string text: ""
    property string acceptText: qsTr("OK")
    property string rejectText: ""          // пусто - одна кнопка
    property int acceptKind: ButtonBase.Accent
    property bool danger: false              // рамка и заголовок цветом ошибки
    property bool autoClose: true

    signal accepted()
    signal rejected()

    parent: T.Overlay.overlay
    anchors.centerIn: parent
    width: 520
    modal: true
    closePolicy: T.Popup.NoAutoClose
    padding: 20

    implicitHeight: implicitContentHeight + topPadding + bottomPadding

    T.Overlay.modal: Rectangle { color: "#99000000" }

    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.surface
        border.width: 1
        border.color: root.danger ? Theme.error : Theme.borderFocus
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            Layout.fillWidth: true
            visible: root.title !== ""
            text: root.title
            color: root.danger ? Theme.error : Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontLarge
            font.bold: true
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            text: root.text
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 6
            spacing: Theme.spacing

            MediumButton {
                Layout.preferredWidth: Theme.buttonWidth
                visible: root.rejectText !== ""
                text: root.rejectText
                onClicked: {
                    if (root.autoClose)
                        root.close()
                    root.rejected()
                }
            }

            MediumButton {
                Layout.preferredWidth: Theme.buttonWidth
                kind: root.acceptKind
                text: root.acceptText
                onClicked: {
                    if (root.autoClose)
                        root.close()
                    root.accepted()
                }
            }
        }
    }
}
