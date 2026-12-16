import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс tables/TableModel
// (у панели - backend/Calibration: CalibrationTable). Значения - пример: кривая на 16 точек.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property string title: "Fuel level"
    property string unit: "l"
    property string xTitle: "Sensor voltage, V"
    property string yTitle: ""
    property bool isMap: false
    property bool readOnly: false
    property int nx: 16
    property int ny: 1
    property bool loaded: true
    property var xAxis: [0, 0.33, 0.67, 1, 1.33, 1.67, 2, 2.33, 2.67, 3, 3.33, 3.67, 4, 4.33, 4.67, 5]
    property var yAxis: []
    property var values: [0, 6, 12, 19, 26, 34, 42, 50, 58, 66, 75, 84, 93, 102, 111, 120]
    property real zMin: 0
    property real zMax: 120
    property real valueMin: 0
    property real valueMax: 3000
    property int decimals: 0
    property real step: 1
    property int selX0: -1
    property int selY0: -1
    property int selX1: -1
    property int selY1: -1
    property bool hasSelection: false
    property int selCount: 0
    property int selRevision: 0
    property string selectionText: ""
    property real cursorX: 5.5
    property real cursorY: -1
    property string cursorText: "Sensor now: 1.83 V → 38 l"
    property string statusText: "Read from the dash"
    property bool lastOk: true
    // у CalibrationTable
    property string axisTitle: xTitle
    property real axisMin: 0
    property real axisMax: 5
    property real liveX: 1.83
    property string liveUnit: "V"
    property real liveValue: 38

    function select(x0, y0, x1, y1) {}
    function selectRect(x0, y0, x1, y1, add) {}
    function selectCell(ix, iy, on) {}
    function selectPolygon(pts, add) {}
    function beginStroke(add) {}
    function clearSelection() {}
    function selectAll() {}
    function isSelected(ix, iy) { return false }
    function clearTrail() {}
    function interpolateH() {}
    function interpolateV() {}
    function smooth() {}
    function stepBy(steps) {}
    function shiftBy(delta) {}
    function setValue(text) {}
    function applyOp(op, text) {}
    function undo() { return false }
    function value(ix, iy) { return values[ix] ?? 0 }
    function valueText(cell) { return String(values[cell] ?? "") }
    function request() {}
    function save() {}
    function valueAt(x) { return liveValue }
}
