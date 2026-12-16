import QtQuick
import QtQuick.Templates as T

// Флажок в стиле приложения. markColor - цвет галочки (например, цвет графика).
T.CheckBox {
    id: control

    property color markColor: Theme.ok

    implicitWidth: implicitIndicatorWidth + leftPadding + rightPadding
                   + (text.length > 0 ? spacing + implicitContentWidth : 0)
    implicitHeight: Math.max(implicitIndicatorHeight, implicitContentHeight) + topPadding + bottomPadding
    padding: 4
    spacing: 8
    hoverEnabled: true
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontBody

    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        x: control.leftPadding
        y: (control.height - height) / 2
        radius: Theme.radiusSmall
        color: Theme.field
        border.width: 1
        border.color: control.checked ? control.markColor
                    : control.hovered ? Theme.accentBright : Theme.border

        Rectangle {
            anchors.centerIn: parent
            width: 10
            height: 10
            radius: 2
            visible: control.checked
            color: control.markColor
        }
    }

    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        verticalAlignment: Text.AlignVCenter
        text: control.text
        font: control.font
        color: control.enabled ? Theme.text : Theme.textMuted
    }
}
