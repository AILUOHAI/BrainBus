pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property real rpm: 2450
    property real map: 98
    property real tps: 12.5
    property real afr: 14.7
    property real ignTiming: 18
    property real speed: 63
    property real clt: 87
    property real iat: 31
    property real oilTemp: 92
    property real oilPress: 3.2
    property real oilLevel: 1.8
    property real fuelLevelRaw: 2.4
    property real fuelLevel: 48
    property real battVolt: 13.9
    property real fuelUsed: 0
    property int pps: 0
    property int knockCount: 0
    property bool canLink: true
    property string errCode: ""
    property string errText: ""
    property bool pollingEnabled: true

    property var channels: [
        { key: "RPM", prop: "rpm", unit: "rpm", decimals: 0, max: 8000, color: "#35DCC7", chart: true },
        { key: "MAP", prop: "map", unit: "kPa", decimals: 0, max: 300, color: "#5AA9FF", chart: false },
        { key: "TPS", prop: "tps", unit: "%", decimals: 1, max: 100, color: "#F7B955", chart: false },
        { key: "AFR", prop: "afr", unit: "", decimals: 1, max: 25, color: "#C678DD", chart: false },
        { key: "CLT", prop: "clt", unit: "°C", decimals: 0, max: 150, color: "#FF6B6B", chart: false },
        { key: "IAT", prop: "iat", unit: "°C", decimals: 0, max: 100, color: "#7ED957", chart: false },
        { key: "Oil Press", prop: "oilPress", unit: "bar", decimals: 1, max: 10, color: "#FF8C42", chart: false },
        { key: "Batt Volt", prop: "battVolt", unit: "V", decimals: 1, max: 18, color: "#E6E66B", chart: false }
    ]
    property var history: ({ "RPM": [800, 900, 1500, 2400, 3100, 2800, 2450] })
    property int historyStepMs: 100
    property int historySeconds: 60

    function setChartVisible(key, visible) {}
}
