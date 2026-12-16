import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import BrainBus.Backend
import BrainBus.Controls

// Главное окно: слева полоса значков (подключение + вкладки), справа вкладки.
Window {
    id: window

    width: 1920
    height: 1080
    // как у GDI-8: всё помещается от 1536 x 864
    minimumWidth: 1024
    minimumHeight: 640
    visible: true
    color: Theme.window
    title: "BrainBus"

    // Вкладки (порядок = индекс в StackLayout)
    enum Tab { Params, Calibration, Firmware, Settings, Gps }
    property int currentTab: Main.Tab.Params

    readonly property bool connected: DeviceLink.connected

    // Во время прошивки связь с панелью приостановлена (DeviceLink.state "Updating"),
    // остальные вкладки и подключение заблокированы - работает только "Прошивка"
    readonly property bool updating: FirmwareManager.sessionActive
    onUpdatingChanged: if (updating) currentTab = Main.Tab.Firmware

    Image {
        anchors.fill: parent
        source: "../resources/images/Fon.png"
        fillMode: Image.Stretch
    }

    // ── Левая полоса ──────────────────────────────────────────────────────────
    Rectangle {
        id: sidebar
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 67   // как у GDI-8 (полоса на 20 % уже)
        opacity: 0.724
        color: Theme.sidebar
        border.color: "#E7000000"
    }

    ColumnLayout {
        anchors.fill: sidebar
        anchors.topMargin: Theme.spacing
        anchors.bottomMargin: Theme.spacing
        spacing: 6

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            enabled: !window.updating
            icon.source: window.connected ? Qt.resolvedUrl("../resources/icons/connect_green.png")
                                          : Qt.resolvedUrl("../resources/icons/connect_red.png")
            HoverTip { text: window.connected ? qsTr("Disconnect") : qsTr("Connect") }
            onClicked: window.connected ? DeviceLink.disconnectFromDevice()
                                        : DeviceLink.connectToDevice()
        }

        Item { Layout.preferredHeight: 67 }

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            icon.source: Icons.url("live")
            checked: window.currentTab === Main.Tab.Params
            enabled: !window.updating
            HoverTip { text: qsTr("Overview - live data") }
            onClicked: window.currentTab = Main.Tab.Params
        }
        IconButton {
            Layout.alignment: Qt.AlignHCenter
            icon.source: Icons.url("maps")
            checked: window.currentTab === Main.Tab.Calibration
            enabled: !window.updating
            HoverTip { text: qsTr("Dash configuration") }
            onClicked: window.currentTab = Main.Tab.Calibration
        }

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            icon.source: "../resources/icons/Spu.svg"
            checked: window.currentTab === Main.Tab.Gps
            enabled: !window.updating
            HoverTip { text: qsTr("GPS / GNSS") }
            onClicked: window.currentTab = Main.Tab.Gps
        }

        // черта: ниже - прошивка панели
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            Layout.preferredWidth: 40
            Layout.preferredHeight: 1
            color: "#55FFFFFF"
        }

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            icon.source: Icons.url("update")
            checked: window.currentTab === Main.Tab.Firmware
            HoverTip { text: qsTr("Firmware update") }
            onClicked: window.currentTab = Main.Tab.Firmware
        }

        Item { Layout.fillHeight: true }

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            icon.source: Icons.url("device")
            checked: window.currentTab === Main.Tab.Settings
            enabled: !window.updating
            HoverTip { text: qsTr("Settings") }
            onClicked: window.currentTab = Main.Tab.Settings
        }
    }

    // ── Логотип ───────────────────────────────────────────────────────────────
    Image {
        x: sidebar.width + 14
        y: 15
        source: "../resources/images/Group.png"
        fillMode: Image.PreserveAspectFit
    }

    // ── Плашка "идёт обновление" ──────────────────────────────────────────────
    Card {
        anchors.right: parent.right
        anchors.rightMargin: 12
        y: 16
        width: updatingRow.implicitWidth + 2 * Theme.padding
        height: 40
        visible: window.updating
        color: "#2B2520"
        border.color: Theme.warning

        RowLayout {
            id: updatingRow
            anchors.centerIn: parent
            spacing: 10

            StatusDot { color: Theme.warning }
            Text {
                text: FirmwareManager.busy
                      ? qsTr("Firmware update in progress: %1 %  ·  other tabs are locked, the connection will be restored automatically")
                        .arg(FirmwareManager.progress)
                      : qsTr("Firmware update failed  ·  retry or exit")
                color: Theme.warning
                font.pixelSize: Theme.fontNormal
            }
        }
    }

    // ── Плашка "панель ждёт прошивку" ─────────────────────────────────────────
    // Загрузчик сообщает, что прошивка была прервана и панель ждёт новую
    Card {
        anchors.right: parent.right
        anchors.rightMargin: 12
        y: 12
        width: bootloaderRow.implicitWidth + 2 * Theme.padding
        height: 48
        visible: DeviceLink.deviceInBootloader && !window.updating
        color: "#2B2520"
        border.color: Theme.warning

        RowLayout {
            id: bootloaderRow
            anchors.centerIn: parent
            spacing: 12

            StatusDot { color: Theme.warning }
            Text {
                text: qsTr("The dash is waiting for firmware - the previous update was interrupted")
                color: Theme.warning
                font.pixelSize: Theme.fontNormal
            }
            SmallButton {
                kind: ButtonBase.Accent
                text: qsTr("Open firmware")
                visible: window.currentTab !== Main.Tab.Firmware
                onClicked: window.currentTab = Main.Tab.Firmware
            }
        }
    }

    // ── Вкладки ───────────────────────────────────────────────────────────────
    StackLayout {
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        anchors.topMargin: 70
        anchors.bottomMargin: 6
        currentIndex: window.currentTab

        ParamsPanel {}
        CalibrationPanel {}
        FirmwarePanel {}
        SettingsPanel {}
        GpsPanel {}
    }
}
