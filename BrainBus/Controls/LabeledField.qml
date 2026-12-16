pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Поле с подписью сверху (узкой колонке так удобнее, чем подпись слева). Ввод - сигнал
// edited(text); после ввода поле снова показывает text (то, что принял блок / модель).
ColumnLayout {
    id: fld
    property string label: ""
    property string hint: ""
    property string text: ""
    property alias validator: input.validator   // например IntValidator - только цифры в пределах
    property bool readOnly: false                 // только показать (без рамки ввода)
    signal edited(string text)
    // вложенная подсказка (InfoTip) - на поле ввода, а не в раскладку: занимает поле, раскладку не ломает
    Component.onCompleted: {
        const tips = []
        for (let i = 0; i < fld.children.length; i++) {
            const c = fld.children[i]
            if (c !== input && c.hasContent !== undefined && c.pinned !== undefined) tips.push(c)
        }
        for (const c of tips) c.parent = input
    }
    Layout.fillWidth: true
    spacing: 2
    Text {
        Layout.fillWidth: true
        text: fld.label
        color: Theme.textSecondary
        font.pixelSize: Theme.fontSmall
        elide: Text.ElideRight
    }
    InputField {
        id: input
        Layout.fillWidth: true
        visible: !fld.readOnly
        text: fld.text
        placeholderText: fld.hint
        onEditingFinished: {
            const t = text
            text = Qt.binding(() => fld.text)   // показывать то, что принял блок / модель
            if (t !== fld.text) fld.edited(t)
        }
    }
    // только просмотр: значение в тонкой рамке, без заливки поля и курсора
    Rectangle {
        Layout.fillWidth: true
        visible: fld.readOnly
        implicitHeight: Theme.buttonMedium
        radius: Theme.radius
        color: "transparent"
        border.width: 1
        border.color: Theme.border
        Text {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: Text.AlignVCenter
            text: fld.text
            color: Theme.text
            font.pixelSize: Theme.fontBody
            elide: Text.ElideRight
        }
    }
}
