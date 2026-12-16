pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// backend/TouchCal. Значения - пример: калибровка идёт, пройдены три края.
QtObject {
    property bool active: false
    property bool valid: true
    property bool calibrating: true
    property bool custom: false
    property int samples: 412
    property string calText: "X 0..2000, Y 0..2000"

    property bool touchVisible: true
    property real touchX: 0.93
    property real touchY: 0.55

    property bool hasArea: true
    property real areaLeft: 0.02
    property real areaRight: 0.95
    property real areaTop: 0.03
    property real areaBottom: 0.86
    property bool edgeLeft: true
    property bool edgeRight: true
    property bool edgeTop: true
    property bool edgeBottom: false
    property bool allEdges: false

    property bool resetArmed: false
    property bool lastOk: true
    property string statusText: "Run the finger along all four edges of the dash screen."

    function request() {}
    function start() {}
    function apply() {}
    function cancel() {}
    function resetPressed() {}
}
