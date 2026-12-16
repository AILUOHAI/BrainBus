import QtQuick
import QtQuick.Controls.Basic as B

// Ползунок прокрутки длинных страниц (владелец 2026-11-28: «устал крутить колесо - нужен ползунок сбоку»):
// виден всегда, когда страница длиннее окна, широкий - удобно взять мышью и тащить; щелчок по дорожке -
// прыжок туда. Подключение во Flickable: ScrollBar.vertical: AppScrollBar {}
B.ScrollBar {
    id: control
    policy: control.size < 1.0 ? B.ScrollBar.AlwaysOn : B.ScrollBar.AlwaysOff
    minimumSize: 0.06
    snapMode: B.ScrollBar.NoSnap
    implicitWidth: 12
    padding: 2
    contentItem: Rectangle {
        implicitWidth: 8
        radius: 4
        color: control.pressed ? Theme.accentBright : control.hovered ? "#7A8794" : "#56616C"
    }
    background: Rectangle {
        implicitWidth: 12
        radius: 6
        color: control.hovered || control.pressed ? "#1F262D" : "transparent"
    }
}
