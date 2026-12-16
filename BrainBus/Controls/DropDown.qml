pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T

// Выпадающий список. Варианты - options: [{text, value, enabled}], выбранное - value
// (хранит страница, как у ChoiceGroup); выбор - сигнал chosen(value).
//
//   DropDown { options: [{text: "8", value: 8}, ...]; value: 8; onChosen: (v) => ... }
T.ComboBox {
    id: control

    property var options: []
    property var value
    signal chosen(var value)

    model: options
    textRole: "text"
    valueRole: "value"
    currentIndex: {
        for (let i = 0; i < options.length; i++)
            if (options[i].value === value) return i
        return -1
    }
    onActivated: (i) => control.chosen(options[i].value)

    implicitWidth: 220
    implicitHeight: Theme.buttonMedium
    leftPadding: 12
    rightPadding: 34
    hoverEnabled: true
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontNormal

    background: Rectangle {
        radius: Theme.radius
        color: control.down ? Theme.buttonPressed : control.hovered ? Theme.buttonHover : Theme.field
        border.width: 1
        border.color: control.visualFocus || control.popup.visible ? Theme.accentBright : Theme.border
    }

    contentItem: Text {
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.text : Theme.textMuted
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // стрелка вниз
    indicator: Canvas {
        x: control.width - width - 12
        y: (control.height - height) / 2
        width: 12
        height: 8
        contextType: "2d"
        onPaint: {
            const c = getContext("2d")
            c.reset()
            c.strokeStyle = Theme.textSecondary
            c.lineWidth = 2
            c.beginPath()
            c.moveTo(1, 1); c.lineTo(6, 6); c.lineTo(11, 1)
            c.stroke()
        }
    }

    delegate: T.ItemDelegate {
        id: item
        required property int index
        required property var modelData
        width: ListView.view ? ListView.view.width : control.width
        implicitHeight: 32
        enabled: modelData.enabled !== false
        highlighted: control.highlightedIndex === index
        leftPadding: 12
        contentItem: Text {
            text: item.modelData.text
            font: control.font
            color: !item.enabled ? Theme.textMuted
                 : item.index === control.currentIndex ? Theme.accentBright : Theme.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            color: item.highlighted ? Theme.flatChecked : "transparent"
        }
    }

    popup: T.Popup {
        y: control.height + 2
        width: Math.max(control.width, 280)
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 420)
        padding: 4
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
        }
        background: Rectangle {
            radius: Theme.radius
            color: Theme.card
            border.width: 1
            border.color: Theme.accent
        }
    }
}
