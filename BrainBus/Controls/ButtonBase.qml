import QtQuick
import QtQuick.Effects
import QtQuick.Templates as T

// Общая основа всех кнопок приложения. Напрямую не используется -
// берите LargeButton / MediumButton / SmallButton (отличаются только размером).
//
//   kind     - вид: Normal (обычная), Accent (главное действие),
//              Danger (опасное: обнулить, сбросить), Flat (пункт меню)
//   checked  - выбранное состояние (вариант в ChoiceGroup, пункт меню, ВКЛ)
//   icon.source - необязательная картинка слева от текста
//
// Если checkable = false, а checked привязан снаружи - клик не переключает
// кнопку сам, состояние хранит страница (так сделаны выбор и ВКЛ/ВЫКЛ).
T.Button {
    id: control

    enum Kind { Normal, Accent, Danger, Flat }

    property int kind: ButtonBase.Normal
    property int fontSize: Theme.fontNormal
    property int radius: Theme.radius

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Theme.buttonMedium

    leftPadding: 14
    rightPadding: 14
    topPadding: 4
    bottomPadding: 4

    hoverEnabled: true
    font.family: Theme.fontFamily
    font.pixelSize: control.fontSize
    icon.width: 16
    icon.height: 16

    readonly property bool _flat: kind === ButtonBase.Flat

    // ── Цвета по виду и состоянию ─────────────────────────────────────────────
    readonly property color backgroundColor: {
        if (!enabled)
            return _flat ? "transparent" : Theme.buttonDisabledBg
        switch (kind) {
        case ButtonBase.Accent:
            return down ? Theme.accentPressed : hovered ? Theme.accentHover : Theme.accent
        case ButtonBase.Danger:
            return down ? Theme.buttonPressed : hovered ? Theme.dangerHover : Theme.dangerBg
        case ButtonBase.Flat:
            return down ? Theme.flatPressed : checked ? Theme.accentHover
                 : hovered ? Theme.flatHover : "transparent"
        default:
            return down ? Theme.buttonPressed : checked ? Theme.accentHover
                 : hovered ? Theme.buttonHover : Theme.buttonBg
        }
    }

    // обводки нет ни у какой кнопки (владелец 2026-11-10 и 2026-11-13: «обводку не используем, под кнопками
    // тень»): кнопка выделяется заливкой и тенью, опасная - красным текстом, выключенная - бледной заливкой
    readonly property color borderColor: "transparent"

    readonly property color textColor: {
        if (!enabled)
            return _flat ? Theme.textMuted : Theme.buttonDisabledText
        switch (kind) {
        case ButtonBase.Accent: return "#FFFFFF"
        case ButtonBase.Danger: return Theme.error
        case ButtonBase.Flat:   return checked ? "#FFFFFF" : Theme.flatText
        default:                return checked ? "#FFFFFF" : Theme.buttonText
        }
    }

    // ── Внешний вид ───────────────────────────────────────────────────────────
    background: Rectangle {
        implicitWidth: 80
        implicitHeight: control.implicitHeight
        radius: control.radius
        antialiasing: true
        color: control.backgroundColor
        border.width: control.borderColor.a > 0 ? 1 : 0
        border.color: control.borderColor
        // тень под каждой кнопкой, и под выключенной тоже (нет только у пустого пункта меню)
        layer.enabled: control.backgroundColor.a > 0
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: "#A0000000"
            shadowBlur: control.hovered || control.checked ? 0.7 : 0.45
            shadowVerticalOffset: control.down ? 1 : 3
            shadowHorizontalOffset: 1
        }
    }

    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight

        Row {
            id: row
            anchors.centerIn: parent
            spacing: control.icon.source.toString() !== "" && control.text !== "" ? 6 : 0

            Image {
                visible: control.icon.source.toString() !== ""
                anchors.verticalCenter: parent.verticalCenter
                width: visible ? control.icon.width : 0
                height: control.icon.height
                source: control.icon.source
                fillMode: Image.PreserveAspectFit
                opacity: control.enabled ? 1.0 : 0.45
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                font: control.font
                color: control.textColor
                elide: Text.ElideRight
            }
        }
    }

    HoverHandler {
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
}
