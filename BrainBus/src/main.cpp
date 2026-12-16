#include <QGuiApplication>
#include <QIcon>

#include <cmath>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QQuickStyle>
#include <QtQml/QQmlExtensionPlugin>

#include "Backend.h"
#include "Calibration.h"

// Модули собраны статически - подключаем их плагины
Q_IMPORT_QML_PLUGIN(BrainBus_ControlsPlugin)
Q_IMPORT_QML_PLUGIN(BrainBus_BackendPlugin)
Q_IMPORT_QML_PLUGIN(BrainBus_WidgetsPlugin)
Q_IMPORT_QML_PLUGIN(BrainBus_TablesPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("BrainBus"));
    QGuiApplication::setApplicationName(QStringLiteral("BrainBus"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/BrainBus/resources/icons/BrainBus.png")));

    // Стиль Basic: наши элементы рисуются сами, системный стиль Windows не нужен
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // C++-часть (связь с панелью, сервисы, прошивка, язык). Создаётся ДО движка QML,
    // чтобы уничтожаться после него: при закрытии привязки QML ещё обращаются к ней.
    Backend backend;

    QQmlApplicationEngine engine;

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("BrainBus", "Main");

    // Снимок окна для проверки без человека (как GDI8_SHOT у приложения GDI-8):
    //   BB_SHOT=файл.png - через 2.5 с сохранить окно и выйти
    //   [BB_SIZE=1536x864] - размер окна; [BB_TAB=0..4] - вкладка главного окна
    //   [BB_MODULE=модуль,раздел,вкладка] - номера в «Конфигурации»
    //   [BB_DEMO=1] - таблицы тарировки с примером значений (без панели)
    const QString shot = qEnvironmentVariable("BB_SHOT");
    if (!shot.isEmpty() && !engine.rootObjects().isEmpty()) {
        auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        const QStringList sz = qEnvironmentVariable("BB_SIZE").split(QLatin1Char('x'));
        if (sz.size() == 2)
            win->resize(sz[0].toInt(), sz[1].toInt());
        if (qEnvironmentVariableIsSet("BB_TAB"))
            win->setProperty("currentTab", qEnvironmentVariableIntValue("BB_TAB"));
        const QStringList mod = qEnvironmentVariable("BB_MODULE").split(QLatin1Char(','), Qt::SkipEmptyParts);
        if (QObject *panel = win->findChild<QObject *>(QStringLiteral("configPanel"))) {
            const char *keys[] = { "currentModule", "currentSection", "currentTab" };
            for (int i = 0; i < mod.size() && i < 3; ++i)
                panel->setProperty(keys[i], mod[i].toInt());
        }
        if (qEnvironmentVariableIntValue("BB_DEMO") == 1) {
            QVariantList fuel, oil;
            for (int i = 0; i < 16; ++i) {
                fuel.append(qRound(120.0 * (1.0 - std::pow(i / 15.0, 1.2)) * 10) / 10.0);
                oil.append(qRound((1.0 + 7.0 * i / 15.0) * 10) / 10.0);
            }
            backend.calibration()->fuel()->setFromDevice(fuel);
            backend.calibration()->oil()->setFromDevice(oil);
        }
        QTimer::singleShot(2500, win, [win, shot]() {
            win->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
