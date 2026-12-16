import QtQuick

// «Подробнее» - от простого к сложному: на вкладке сначала главное (автокалибровка, состояние),
// остальные настройки - после нажатия. open - показаны ли подробности (хранит вкладка).
//
//   MoreToggle { id: more }
//   ColumnLayout { visible: more.open; ... }
MediumButton {
    id: root
    property bool open: false
    // что прячется (видно на кнопке): «PID, трение, ШИМ»; пусто - «Подробнее»
    property string what: ""
    text: (what !== "" ? what : qsTr("Details")) + (open ? "  ▴" : "  ▾")
    onClicked: open = !open
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:28;width:160}
}
##^##*/
