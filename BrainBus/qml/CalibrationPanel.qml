pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BrainBus.Backend
import BrainBus.Controls

// Вкладка «Конфигурация» - устроена как «Калибровки» приложения GDI-8 (один вид у обоих):
//   слева - модули панели (Датчики, Предупреждения, CAN, Входы / выходы, Сервис) со значками,
//           внизу - общее состояние и Прочитать / Отправить / Сохранить в панель (DashConfig);
//   справа - окно модуля (ModuleShell): разделы вертикально (у «Датчиков» - каждый датчик),
//           вкладки раздела сверху, под ними - содержимое вкладки по её виду (kind).
// Какие модули, разделы и вкладки - список modules ниже; логика - C++ (backend/DashConfig и сервисы).
SectionPanel {
    id: root
    objectName: "configPanel"

    property int currentModule: 0
    property int currentSection: 0
    property int currentTab: 0

    // Пока вкладка открыта - конфигурация, входы / выходы и таблицы читаются при открытии и
    // после переподключения (backend/DashConfig -> сервисы)
    Binding {
        target: DashConfig
        property: "active"
        value: root.visible
    }

    // модули -> разделы -> вкладки; kind - что показать во вкладке
    readonly property var modules: [
        { title: qsTr("Sensors"), icon: "sensors",
          hint: qsTr("Fuel level, oil level, pressure: calibration curve and live values"),
          sections: [
              { title: qsTr("Fuel level"), tabs: [{ title: qsTr("Calibration and raw"), icon: "calib", kind: "sensor", sensor: "fuel" },
                                                  { title: qsTr("Fuel computer"), icon: "fuel", kind: "fuelComputer" }] },
              { title: qsTr("Oil level"),  tabs: [{ title: qsTr("Calibration and raw"), icon: "calib", kind: "sensor", sensor: "oil" }] },
              { title: qsTr("Oil pressure"), tabs: [{ title: qsTr("Readings"), icon: "live", kind: "sensor", sensor: "press" }] }
          ] },
        { title: qsTr("Warnings"), icon: "errors",
          hint: qsTr("Warning lamps and the error window on the dash"),
          sections: [
              { title: qsTr("Lamps and errors"), tabs: [{ title: qsTr("Lamps"), icon: "errors", kind: "lamps" }] }
          ] },
        { title: "CAN", icon: "can",
          hint: qsTr("ECU communication protocol"),
          sections: [
              { title: qsTr("ECU link"), tabs: [{ title: qsTr("Protocol"), icon: "can", kind: "can" }] }
          ] },
        { title: qsTr("Inputs / outputs"), icon: "actuators",
          hint: qsTr("Two inputs (buttons, light signal) and a smart switch with current monitoring"),
          sections: [
              { title: qsTr("Input 1"), tabs: [{ title: qsTr("Settings"), icon: "params", kind: "input", index: 0 }] },
              { title: qsTr("Input 2"), tabs: [{ title: qsTr("Settings"), icon: "params", kind: "input", index: 1 }] },
              { title: qsTr("Output"),  tabs: [{ title: qsTr("Settings"), icon: "params", kind: "output" }] }
          ] },
        { title: qsTr("Service"), icon: "device",
          hint: qsTr("Engine hours, touch screen calibration"),
          sections: [
              { title: qsTr("Engine hours"), tabs: [{ title: qsTr("Engine hours"), icon: "live", kind: "moto" }] },
              { title: qsTr("Touch screen"), tabs: [{ title: qsTr("Calibration"), icon: "calib", kind: "touch" }] }
          ] }
    ]
    readonly property var module: modules[currentModule] ?? ({ sections: [] })
    readonly property var section: module.sections[currentSection] ?? ({ tabs: [] })
    readonly property var tab: section.tabs[currentTab] ?? ({})

    // ── меню слева ──
    SectionMenu {
        title: qsTr("Configuration")
        subtitle: DeviceLink.connected ? qsTr("Dash connected") : qsTr("Connect to the dash")
        Layout.preferredWidth: 218
        implicitWidth: 218

        Repeater {
            model: root.modules
            delegate: ModuleButton {
                required property int index
                required property var modelData
                Layout.fillWidth: true
                icon.source: Icons.url(modelData.icon)
                text: modelData.title
                checked: index === root.currentModule
                tipTitle: modelData.title
                tipText: modelData.hint
                onClicked: {
                    root.currentModule = index
                    root.currentSection = 0
                    root.currentTab = 0
                }
            }
        }

        Item { Layout.fillHeight: true }

        // состояние относительно панели
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            StatusDot {
                color: DashConfig.state === 0 ? Theme.textMuted
                     : DashConfig.state === 3 ? Theme.ok : Theme.warning
            }
            Text {
                Layout.fillWidth: true
                text: DashConfig.stateText
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
        }
        HintText {
            Layout.fillWidth: true
            visible: text !== ""
            text: DashConfig.statusText
            color: DashConfig.lastOk ? Theme.textMuted : Theme.error
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing
            MediumButton {
                Layout.fillWidth: true
                text: qsTr("Read")
                enabled: DeviceLink.connected
                onClicked: DashConfig.readAll()
                InfoTip { text: qsTr("Read all settings and calibration curves from the dash") }
            }
            MediumButton {
                Layout.fillWidth: true
                text: qsTr("Send")
                enabled: DeviceLink.connected && DashConfig.dirty
                onClicked: DashConfig.sendAll()
                InfoTip { text: qsTr("Apply the changed settings in the dash now (until power-off). Calibration curves are sent by themselves on every edit.") }
            }
        }
        LargeButton {
            Layout.fillWidth: true
            kind: ButtonBase.Accent
            text: qsTr("Save to dash")
            enabled: DeviceLink.connected
            onClicked: DashConfig.saveAll()
            InfoTip { text: qsTr("Write everything to the dash memory (EEPROM): settings and calibration curves") }
        }
    }

    // ── справа: окно модуля ──
    ModuleShell {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 10

        title: root.module.title ?? ""
        subtitle: root.module.hint ?? ""
        icon: Icons.url(root.module.icon ?? "")
        sections: root.module.sections.map(s => ({ title: s.title }))
        currentSection: root.currentSection
        tabs: root.section.tabs.map(t => ({ title: t.title, icon: Icons.url(t.icon) }))
        currentTab: root.currentTab
        onSectionActivated: (i) => { root.currentSection = i; root.currentTab = 0 }
        onTabActivated: (i) => root.currentTab = i

        Loader {
            anchors.fill: parent
            sourceComponent: {
                switch (root.tab.kind) {
                case "sensor": return sensorTab
                case "fuelComputer": return fuelComputerTab
                case "lamps":  return lampsTab
                case "can":    return canTab
                case "input":  return inputTab
                case "output": return outputTab
                case "moto":   return motoTab
                case "touch":  return touchTab
                default:       return null
                }
            }
        }
    }

    Component { id: sensorTab; SensorCalTab { sensor: root.tab.sensor ?? "fuel" } }
    Component { id: fuelComputerTab; FuelComputerTab {} }
    Component { id: lampsTab;  WarningsTab {} }
    Component { id: canTab;    CanTab {} }
    Component { id: inputTab;  InputTab { index: root.tab.index ?? 0 } }
    Component { id: outputTab; OutputTab {} }
    Component { id: motoTab;   ServiceTab {} }
    Component { id: touchTab;  TouchCalTab {} }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:1004;width:1824}
}
##^##*/
