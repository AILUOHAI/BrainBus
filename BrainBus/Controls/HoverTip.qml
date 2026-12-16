import QtQuick
import QtQuick.Effects
import QtQuick.Templates as T

// Всплывающая подсказка справа от элемента при наведении мыши.
// Положить внутрь кнопки:  IconButton { HoverTip { text: qsTr("Настройки") } }
T.ToolTip {
    id: control

    x: parent ? parent.width + 6 : 0
    y: parent ? (parent.height - implicitHeight) / 2 : 0
    visible: (parent as T.AbstractButton)?.hovered === true && text !== ""
    delay: 500
    padding: 6
    leftPadding: 10
    rightPadding: 10

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: implicitContentHeight + topPadding + bottomPadding

    contentItem: Text {
        text: control.text
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }

    background: Item {
        Rectangle {
            anchors.fill: parent
            radius: Theme.radiusLarge
            color: Theme.tipPlate
            layer.enabled: true
            layer.effect: MultiEffect {
                shadowEnabled: true
                shadowColor: "#E0000000"
                shadowBlur: 0.8
                shadowVerticalOffset: 4
                shadowHorizontalOffset: 1
            }
        }
    }
}
