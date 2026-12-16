pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property string state: "Connected"
    property bool connected: state === "Connected"
    property string statusText: "ws://192.168.4.1:80/ws"
    property string host: "192.168.4.1"
    property int port: 80
    property bool deviceInBootloader: false

    function connectToDevice() {}
    function disconnectFromDevice() {}
}
