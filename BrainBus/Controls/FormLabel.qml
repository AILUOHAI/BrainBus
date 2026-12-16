import QtQuick
import QtQuick.Layouts

// Подпись строки в сетке «подпись | поле» (GridLayout columns: 2): одна ширина у всех строк
// вкладки, чтобы поля стояли ровно (владелец 2026-11-10). w - ширина колонки подписей.
//
//   GridLayout { columns: 2; FormLabel { text: qsTr("Type") } DropDown { ... } }
Text {
    property int w: 130
    Layout.preferredWidth: w
    Layout.alignment: Qt.AlignVCenter
    elide: Text.ElideRight
    color: Theme.textSecondary
    font.pixelSize: Theme.fontBody
}
