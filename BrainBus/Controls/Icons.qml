pragma Singleton
import QtQuick

// Значки приложения (resources/icons/*.svg) по имени: Icons.url("sensors").
// Адрес - от этого файла: в приложении это ресурс (qrc:/qt/qml/BrainBus/resources/icons/...),
// в дизайнере Qt Creator - файл исходников (BrainBus/resources/icons/...). Поэтому значки видны
// и там, и там.
QtObject {
    function url(name) {
        return name ? Qt.resolvedUrl("../resources/icons/" + name + ".svg") : ""
    }
}
