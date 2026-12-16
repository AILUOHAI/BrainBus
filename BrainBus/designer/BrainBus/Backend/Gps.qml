pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property bool uartFound: true
    property bool scanBusy: false
    property bool configBusy: false
    property int uartBaud: 115200
    property int periodMs: 100
    property bool fixValid: true
    property int fixQuality: 1
    property int satellites: 9
    property real hdop: 0.9
    property real speedKph: 63.4
    property int nmeaOk: 18342
    property int checksumErrors: 0
    property string antenna: "OK"
    property string statusText: "GPS configured successfully."
    property bool lastOperationOk: true

    property bool busy: scanBusy || configBusy
    property bool canConfigure: uartFound && !busy
    property bool antennaFault: false
    property string antennaText: "OK"
    property string fixText: "VALID  •  Q1"
    property string periodText: "100 ms"
    property string rateText: "10 Hz"
    property int selectedBaud: 115200
    property int selectedPeriodMs: 100
    property var baudOptions: [
        { text: "9600", value: 9600 },
        { text: "19200", value: 19200 }, { text: "38400", value: 38400 },
        { text: "57600", value: 57600 }, { text: "115200", value: 115200 }
    ]
    property var rateOptions: [
        { text: "1 Hz", value: 1000 }, { text: "2 Hz", value: 500 },
        { text: "5 Hz", value: 200 }, { text: "10 Hz", value: 100 }
    ]

    // навигация и небо (пример)
    property string timeText: "10:42:17"
    property string dateText: "03.12.2026"
    property bool hasPosition: true
    property real latitude: 55.7558
    property real longitude: 37.6173
    property string positionText: "55.75580° N, 37.61730° E"
    property string altitudeText: "152 m"
    property string courseText: "245° SW"
    property int satsInView: 14
    property int satsHeard: 9
    property string fixAgeText: "now"
    property var sats: [
        { system: 0, systemName: "GPS", prn: 5, elevation: 61, azimuth: 120, snr: 42 },
        { system: 0, systemName: "GPS", prn: 12, elevation: 44, azimuth: 250, snr: 38 },
        { system: 0, systemName: "GPS", prn: 25, elevation: 20, azimuth: 30, snr: 27 },
        { system: 1, systemName: "BeiDou", prn: 7, elevation: 55, azimuth: 200, snr: 36 },
        { system: 1, systemName: "BeiDou", prn: 10, elevation: 30, azimuth: 90, snr: 22 },
        { system: 0, systemName: "GPS", prn: 29, elevation: 8, azimuth: 330, snr: 0 }
    ]

    signal statusChanged()
    signal statusRead()
    signal scanFinished()
    signal configFinished()

    // MAX-M10S (UBX)
    property bool ubx: true
    property string fixTypeText: "3D"
    property int satsUsed: 14
    property string hAccText: "± 1.4 m"
    property string vAccText: "± 2.1 m"
    property string sAccText: "± 0.25 km/h"
    property string headAccText: "± 0.8°"
    property string pdopText: "1.3"
    property string preciseSpeedText: "45.27 km/h"
    property string utcText: "15.12.2026  03:12:01.300"
    property int jamming: 1
    property string jammingText: "None"
    property int noise: 92
    property int agc: 4800
    property int cw: 12
    property real ubxFrames: 12345
    property real ubxBad: 0
    property int systems: 0
    property int dynModel: 0
    property var systemsOptions: [ { text: "GPS + Galileo, 10 Hz", value: 0 }, { text: "GPS + Galileo + GLONASS, 5 Hz", value: 1 },
                                   { text: "GPS + Galileo + BeiDou, 8 Hz", value: 2 }, { text: "All four systems, 4 Hz", value: 3 } ]
    property var dynModelOptions: [ { text: "Automotive", value: 0 }, { text: "Sea", value: 1 }, { text: "Portable", value: 2 } ]
    property bool settingsBusy: false
    property string settingsText: ""
    property bool settingsOk: true
    signal infoChanged()
    function applySettings(systems, dynModel) {}

    property var imuAxes: []
    property bool imuZeroActive: false
    property string imuZeroStatus: ""
    property real imuRoll: 0
    property real imuPitch: 0
    function startImuZero() {}
    function cancelImuZero() {}
    property bool recording: false
    property var logLines: []
    signal logEntryAdded()
    property string logError: ""
    property string logPath: ""
    function startLog(destination) {}
    function stopLog() {}

    function requestStatus() {}
    function poll() {}
    function scan() {}
    function apply(baud, periodMs, save) {}
    function applySelected() {}
}
