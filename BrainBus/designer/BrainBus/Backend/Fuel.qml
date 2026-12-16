pragma Singleton
import QtQuick

// Заглушка для дизайнера Qt Creator: топливный компьютер (backend/Fuel.h)
QtObject {
    property bool active: false
    property bool available: true
    property int source: 2
    property bool levelOk: true
    property real liters: 142.6
    property real tankLiters: 200
    property real percent: 71
    property string litersText: "142.6 л"
    property string rangeText: "≈ 405 км · 9.1 ч"
    property string usedText: "18.4 л"
    property string distText: "52.3 км"
    property string timeText: "1:18"
    property string l100Text: "35.2 л/100 км"
    property string l100NowText: "33.9 л/100 км"
    property string lhText: "14.1 л/ч"
    property string lhAvgText: "14.1 л/ч"
    property bool dutFound: true
    property bool dutLink: true
    property string dutLinkText: "на связи"
    property string dutProtoText: "Modbus, адрес 1"
    property string dutTempText: "+18 °C"
    property int dutBatt: 1
    property string dutBattText: "норма"
    property string dutAgeText: "1 с назад"
    property int grade: 2
    property var gradeOptions: [{ text: "Авто", value: 0 }, { text: "92", value: 1 }, { text: "95", value: 2 }, { text: "98", value: 3 }, { text: "100", value: 4 }]
    property string statusText: ""
    function resetTrip() {}
    function setGrade(g) { grade = g }
}
