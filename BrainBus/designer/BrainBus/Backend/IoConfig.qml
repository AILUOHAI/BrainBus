pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property bool valid: true
    property bool saved: false
    property bool lastOk: true
    property string statusText: "Settings read."

    property var draft: ({
        dim: 30,
        "in": [ { func: 1, mode: 1, level: 0, ind: 0 },
                { func: 3, mode: 0, level: 0, ind: 0 } ],
        out: { ctrl: 1, imin: 5, imax: 150, delay: 300, trim: 100, load: 1, err: 3 },
        ss: { id: 0x700, dlc: 1, data: [1, 0, 0, 0, 0, 0, 0, 0] }
    })
    property var config: draft
    property bool dirty: false
    property bool anyStartStop: true
    property string ssIdText: "0x700"
    property string ssDataText: "01"
    property real minCurrent: 0.5
    property real maxCurrent: 15.0
    property var loadOptions: [
        { text: "Load", value: 0 }, { text: "Headlight", value: 1 }, { text: "Light", value: 2 },
        { text: "Fan", value: 3 }, { text: "Pump", value: 4 }, { text: "Starter", value: 5 }
    ]

    property bool in1: true
    property bool in2: false
    property bool outOn: true
    property int outFault: 0
    property real outCurrent: 4.3
    property int ssCount: 2
    property string faultText: "None"

    function request() {}
    function apply(pairs) {}
    function save() {}
    function send() {}
    function resetFault() {}
    function setInput(index, key, value) {}
    function setOutput(key, value) {}
    function setOutputCurrent(key, amps) {}
    function setDim(percent) {}
    function setStartStopIdText(text) {}
    function setStartStopDataText(text) {}
    function setErrorFlag(bit, on) {}
}
