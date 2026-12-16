pragma Singleton
import QtQuick

// Заглушка для дизайнера Qt Creator: журнал ошибок панели (backend/ErrLog.h)
QtObject {
    property bool active: false
    property bool available: true
    property bool loading: false
    property int total: 3
    property int activeCount: 1
    property string statusText: ""
    property var items: [
        { src: 1, code: "P0130", text: "Лямбда 1 нет сигнала", count: 3, first: 120.4, last: 152.9, active: true },
        { src: 2, code: "CAN", text: "Обрыв CAN: нет данных от ЭБУ", count: 1, first: 150.2, last: 150.2, active: false },
        { src: 4, code: "DUT", text: "ДУТ: нет связи", count: 2, first: 98.0, last: 140.1, active: false }
    ]
    function refresh() {}
    function clear() {}
}
