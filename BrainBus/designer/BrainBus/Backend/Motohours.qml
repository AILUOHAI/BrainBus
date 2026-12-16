pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property bool valid: true
    property real internalH: 1234.5
    property bool loaded: true
    property real rate: 1.25
    property real abitEngineH: 0.8
    property real abitTotalH: 1530.2
    property real displayH: 1234.5
    property bool lastOk: true
    property string statusText: "Engine hours read."

    property string displayText: "1234.5 h"
    property string internalText: "1234.5 h"
    property string rateText: "× 1.25"
    property string abitEngineText: "0.8 h"
    property string abitTotalText: "1530.2 h"
    property real draftHours: 1234.5
    property bool resetArmed: false

    function request() {}
    function write(password, hours) {}
    function reset(password) {}
    function writeDraft(password) {}
    function resetPressed(password) {}
}
