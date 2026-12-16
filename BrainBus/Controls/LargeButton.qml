import QtQuick

// Большая кнопка (44 px): пункты левого меню вкладок, главные действия вкладки.
// Для пункта меню: kind: ButtonBase.Flat; checked: <выбран>
ButtonBase {
    implicitHeight: Theme.buttonLarge
    implicitWidth: 180
    fontSize: Theme.fontLarge
    radius: Theme.radiusLarge
}
