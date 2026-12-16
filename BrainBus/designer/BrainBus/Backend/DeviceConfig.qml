pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator - в приложении работает C++-класс
// из backend/ с тем же именем. Значения - примеры, чтобы вкладки выглядели заполненными.
// Добавили свойство в C++ и используете его в QML - добавьте и сюда.
QtObject {
    property bool active: false
    property bool valid: true
    property bool saved: true
    property bool lastOk: true
    property string statusText: "Settings read."

    property int canProtocol: 2
    property int fuelSource: 0
    property int features: 0x1F
    property int motoSource: 0
    property string motoSourceText: "dash"

    property int draftCanProtocol: 2
    property int draftFuelSource: 0
    property int tankLiters: 0
    property int draftTankLiters: 0
    property bool tankLitersDirty: false
    property int draftFeatures: 0x1F
    property int draftMotoSource: 0
    property bool canProtocolDirty: false
    property bool fuelSourceDirty: false
    property bool featuresDirty: false
    property bool motoSourceDirty: false

    property var lamps: [
        { bit: 0, label: "Oil pressure", description: "Low oil pressure lamp", on: true },
        { bit: 1, label: "Fuel reserve", description: "Lamp: blinks below 10 %, lit below 15 %", on: true },
        { bit: 2, label: "Battery", description: "On-board voltage lamp", on: false },
        { bit: 3, label: "Coolant temperature", description: "Overheat and cold engine lamps", on: true }
    ]
    property var dtcWindow: ({ bit: 4, label: "DTC error window",
                               description: "Pop-up window with the error code and text", on: true })

    signal configChanged()

    function request() {}
    function apply(values) {}
    function save() {}
    function send() {}
    function setFeature(bit, on) {}
}
