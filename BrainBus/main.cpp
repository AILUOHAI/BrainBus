#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QCoreApplication>

#include "ConnectionManager.h"
#include "FirmwareManager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // Иконка окна
    app.setWindowIcon(QIcon(":/qt/qml/BrainBus/resources/icons/BrainBus.png"));

    // Движок QML
    QQmlApplicationEngine engine;

    // Глобальный ConnectionManager, доступен во всех QML как ConnectionManager
    ConnectionManager cm;
    engine.rootContext()->setContextProperty("ConnectionManager", &cm);  // важно: до loadFromModule()[web:1388]
    FirmwareManager fm;
    engine.rootContext()->setContextProperty("FirmwareManager", &fm);
    // Обработка ошибки создания корневого объекта
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // Загрузка QML-модуля BrainBus и типа Main
    engine.loadFromModule("BrainBus", "Main");  // URI и Main должны совпадать с qt_add_qml_module[web:1458][web:1462]

    return app.exec();
}


/*
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QIcon>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setWindowIcon(QIcon(":/qt/qml/BrainBus/resources/icons/BrainBus.png"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("BrainBus", "Main");

    return app.exec();
}
*/