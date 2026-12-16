#pragma once

#include <QObject>
#include <QString>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// Язык интерфейса: русский (по умолчанию) или английский.
// Строки в коде - на английском (qsTr / tr), русский - перевод i18n/BrainBus_ru.ts.
// Выбор запоминается (QSettings) и применяется сразу, без перезапуска.
//
// В QML (import BrainBus.Backend):  LanguageManager.language = "en"
class LanguageManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)

public:
    // Без аргумента по умолчанию: иначе QML создал бы свою копию singleton'а
    // вместо экземпляра из Backend (см. create())
    explicit LanguageManager(QObject *parent);

    // Движок QML запоминаем здесь - для перерисовки текстов при смене языка
    static LanguageManager *create(QQmlEngine *qmlEngine, QJSEngine *);

    QString language() const { return m_language; }
    void setLanguage(const QString &code);

    // Применить сохранённый язык - вызывать до загрузки QML
    void applySaved();

signals:
    void languageChanged();

private:
    bool install(const QString &code);

    QQmlEngine *m_engine = nullptr;
    QTranslator m_translator;
    QString m_language;
};
