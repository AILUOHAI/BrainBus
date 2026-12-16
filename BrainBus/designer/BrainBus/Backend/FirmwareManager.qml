pragma Singleton
import QtQuick

// ЗАГЛУШКА ТОЛЬКО ДЛЯ ДИЗАЙНЕРА Qt Creator (в приложении - C++ FirmwareManager, backend/).
QtObject {
    property string status: "Programming 42 / 118 blocks"
    property int progress: 36
    property bool busy: false
    property string errorString: ""
    property bool failed: false
    property bool sessionActive: busy || failed
    property var log: ["Opening package: ota_package.bin", "OTA package: flash=679 KB, qspi=4313 KB", "Package loaded"]
    property string packagePath: "F:/firmware/ota_package.bin"
    property bool packageFlashed: false
    property bool canFlash: true

    signal finished(bool success)
    signal logMessage(string line)

    function setPackagePath(path) {}
    function setPackageUrl(url) {}
    function firmwareArchive() { return "" }
    function startUpdate() {}
    function abort() {}
    function dismissFailure() {}
    function retry() {}
}
