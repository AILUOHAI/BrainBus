cmake_minimum_required(VERSION 3.16)

project(BrainBus VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick)
find_package(Qt6 REQUIRED COMPONENTS WebSockets)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(appBrainBus
    main.cpp
)

qt_add_qml_module(appBrainBus
    URI BrainBus
    VERSION 1.0
    QML_FILES
        Main.qml
    RESOURCES
        resources/icons/BrainBus.png

        resources/icons/param.png
        resources/icons/connect_green.png
        resources/icons/connect_red.png
        resources/icons/config.png
        resources/icons/ConfigPan.png
        resources/icons/Prog.png

        resources/images/BarBatan.png
        resources/images/Group.png
        resources/images/Fon.png

        QML_FILES SidebarButton.qml
        QML_FILES SettingsPanel.qml
        QML_FILES ParamsPage.qml
        QML_FILES Table2DPage.qml
        QML_FILES CalibrationPanel.qml
        QML_FILES FirmwarePanel.qml
        QML_FILES AppButton.qml
        QML_FILES MenuButton.qml
        SOURCES ConnectionManager.h
        SOURCES ConnectionManager.cpp
        SOURCES FirmwareManager.h
        SOURCES FirmwareManager.cpp

)

target_link_libraries(appBrainBus
    PRIVATE Qt6::Core Qt6::Quick  Qt6::WebSockets

)

set_target_properties(appBrainBus PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

install(TARGETS appBrainBus
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)