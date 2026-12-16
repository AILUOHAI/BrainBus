import QtQuick
import QtQuick.Effects
import QtQuick.Templates as T

// Кнопка модуля / раздела: видна всегда (полупрозрачная подложка и тень), при наведении -
// ярче, выбранная - залита бирюзовым; обводки и полоски слева нет (владелец 2026-11-10). Значок слева (icon.source), текст, серая с подсказкой, если
// модуль выключен (available: false, disabledReason).
//
//   ModuleButton { icon.source: ".../sensors.svg"; text: "Датчики"; checked: ...; onClicked: ... }
//   compact: true - ниже и без значка (разделы внутри модуля)
T.Button {
    id: control

    property bool compact: false
    property string disabledReason: ""
    // подсказка (наведение с задержкой / правая кнопка): заголовок и описание
    property string tipTitle: ""
    property string tipText: ""
    property string tipUrl: ""     // описание на сайте (кнопка в подсказке)

    implicitWidth: Math.max(140, contentItem.implicitWidth + leftPadding + rightPadding)
    implicitHeight: compact ? Theme.buttonMedium + 4 : 48
    leftPadding: 12
    rightPadding: 10
    hoverEnabled: true
    // false - модуль выключен (серый, подсказка disabledReason), но нажимается: окно
    // модуля покажет, почему он выключен и где включить
    property bool available: true
    icon.width: compact ? 0 : 26
    icon.height: compact ? 0 : 26
    font.family: Theme.fontFamily
    font.pixelSize: compact ? Theme.fontNormal : Theme.fontNormal + 1

    readonly property color fill: !available ? "#12171B"
                                : checked ? Theme.accentHover
                                : down ? Theme.buttonPressed
                                : hovered ? Theme.buttonHover : Theme.buttonBg

    background: Item {
        implicitHeight: control.implicitHeight

        Rectangle {
            id: plate
            anchors.fill: parent
            radius: Theme.radius
            antialiasing: true
            color: control.fill
            opacity: control.checked || control.hovered ? 1.0 : 0.82
            // без обводки (владелец 2026-11-10): выбранная - залита бирюзовым, у всех - тень
            // тень - всегда (кнопка «приподнята» над панелью), у выбранной - сильнее
            layer.enabled: control.available
            layer.effect: MultiEffect {
                shadowEnabled: true
                shadowColor: "#B0000000"
                shadowBlur: control.checked || control.hovered ? 0.8 : 0.5
                shadowVerticalOffset: control.checked ? 4 : 2
                shadowHorizontalOffset: 1
            }
        }
    }

    contentItem: Row {
        spacing: control.icon.width > 0 ? 10 : 0

        Image {
            anchors.verticalCenter: parent.verticalCenter
            visible: control.icon.width > 0 && control.icon.source.toString() !== ""
            width: visible ? control.icon.width : 0
            height: control.icon.height
            sourceSize: Qt.size(control.icon.width * 2, control.icon.height * 2)
            source: control.icon.source
            fillMode: Image.PreserveAspectFit
            opacity: control.available ? (control.checked || control.hovered ? 1.0 : 0.8) : 0.3
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: control.availableWidth - (control.icon.width > 0 ? control.icon.width + 10 : 0)
            text: control.text
            font: control.font
            color: !control.available ? Theme.textMuted
                 : control.checked ? "#FFFFFF" : control.hovered ? Theme.text : Theme.buttonText
            elide: Text.ElideRight
        }
    }

    HoverTip {
        text: control.disabledReason
        visible: !control.available && control.hovered && control.disabledReason !== ""
    }

    InfoTip {
        below: false
        title: control.tipTitle
        text: control.tipText
        url: control.tipUrl
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
