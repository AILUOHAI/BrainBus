# Библиотека элементов интерфейса BrainBus.Controls
# Тема (цвета, размеры, шрифты) + кнопки трёх размеров + поля/строки/карточки.
# Те же элементы, что в приложении GDI-8 (gdi8-ecu/app/qml/controls) - один вид у обоих приложений:
# подложки (Plate, PlateGroup), меню модулей (ModuleButton, SectionMenu), окно модуля (ModuleShell:
# разделы + вкладки), выпадающие списки, панель инструментов (ToolGroup, ToolIconButton).
# Не зависит от C++-части приложения: только внешний вид и поведение элементов,
# поэтому открывается в дизайнере Qt Creator без подключения к панели.

set(CONTROLS_QML
    Theme.qml
    Icons.qml
    ActionPage.qml
    AppScrollBar.qml
    BrowserTabs.qml
    ButtonBase.qml
    Card.qml
    CheckBox.qml
    ChoiceGroup.qml
    CounterRow.qml
    DropDown.qml
    FormHead.qml
    FormLabel.qml
    HintText.qml
    HoverTip.qml
    IconButton.qml
    InfoMark.qml
    InfoRow.qml
    InfoTip.qml
    InputField.qml
    LabeledField.qml
    LargeButton.qml
    MediumButton.qml
    MessageDialog.qml
    ModuleButton.qml
    ModuleShell.qml
    MoreToggle.qml
    NumberRow.qml
    Plate.qml
    PlateGroup.qml
    ProgressBar.qml
    SectionMenu.qml
    SectionPanel.qml
    SectionTitle.qml
    SettingRow.qml
    SmallButton.qml
    StatusDot.qml
    TextRow.qml
    ToggleRow.qml
    ToolGroup.qml
    ToolIcon.qml
    ToolIconButton.qml
    ValueCard.qml
)

qt_add_library(BrainBusControls STATIC)

set_source_files_properties(Theme.qml Icons.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(BrainBusControls
    URI BrainBus.Controls
    VERSION 1.0
    QML_FILES ${CONTROLS_QML}
)

target_link_libraries(BrainBusControls PRIVATE Qt6::Quick Qt6::QuickTemplates2)

# ── Импорт для дизайнера ─────────────────────────────────────────────────────
# Дизайнер Qt Creator - отдельная программа, статический плагин приложения ему
# недоступен. Для него пишем qmldir, который ссылается прямо на исходные .qml
# этой папки: правки в дизайнере идут в исходники, пересборка не нужна.
set(_designer_dir ${CMAKE_BINARY_DIR}/designer/BrainBus/Controls)
file(RELATIVE_PATH _rel ${_designer_dir} ${CMAKE_CURRENT_SOURCE_DIR})
set(_qmldir "module BrainBus.Controls\n")
foreach(_f IN LISTS CONTROLS_QML)
    get_filename_component(_name ${_f} NAME_WE)
    get_source_file_property(_singleton ${_f} QT_QML_SINGLETON_TYPE)
    if(_singleton)
        string(APPEND _qmldir "singleton ")
    endif()
    string(APPEND _qmldir "${_name} 1.0 ${_rel}/${_f}\n")
endforeach()
file(CONFIGURE OUTPUT ${_designer_dir}/qmldir CONTENT "${_qmldir}" @ONLY)
