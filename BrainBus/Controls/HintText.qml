import QtQuick

// Пояснение мелким приглушённым текстом, с переносом строк
Text {
    wrapMode: Text.WordWrap
    color: Theme.textMuted
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontTiny
}
