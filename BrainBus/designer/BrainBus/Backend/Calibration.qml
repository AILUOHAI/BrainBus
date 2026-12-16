pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// backend/Calibration: две таблицы тарировки (CalibrationTable = TableModel + чтение / запись в панель).
// Значения - примеры, чтобы вкладка «Датчики» выглядела заполненной.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property CalibrationTable fuel: CalibrationTable {}
    property CalibrationTable oil: CalibrationTable {
        title: "Oil level"
        xTitle: "Sensor voltage, V"
        values: [1, 1.5, 2, 2.4, 2.8, 3.2, 3.6, 4, 4.5, 5, 5.5, 6, 6.6, 7.2, 7.8, 8.4]
        zMin: 1
        zMax: 8.4
        decimals: 1
        step: 0.1
        liveValue: 3.4
        cursorText: "Sensor now: 1.83 V → 3.4 l"
    }
}
