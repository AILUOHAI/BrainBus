pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс backend/DashConfig:
// общее состояние вкладки «Конфигурация» и кнопки Прочитать / Отправить / Сохранить в панель.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property int state: 3            // 0 не прочитано, 1 изменено, 2 отправлено, 3 сохранено
    property bool dirty: false
    property string stateText: "Saved in the dash"
    property string statusText: "Configuration read"
    property bool lastOk: true
    function readAll() {}
    function sendAll() {}
    function saveAll() {}
}
