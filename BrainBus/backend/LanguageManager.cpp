#include "LanguageManager.h"

#include "Backend.h"

#include <QCoreApplication>
#include <QQmlEngine>
#include <QSettings>

namespace {
const char *kSettingsKey = "ui/language";
const char *kDefaultLanguage = "ru";
}

LanguageManager::LanguageManager(QObject *parent)
    : QObject(parent)
{
}

LanguageManager *LanguageManager::create(QQmlEngine *qmlEngine, QJSEngine *)
{
    LanguageManager *self = Backend::instance()->language();
    self->m_engine = qmlEngine;
    return Backend::toQml(self);
}

void LanguageManager::applySaved()
{
    const QString code = QSettings().value(kSettingsKey, kDefaultLanguage).toString();
    if (!install(code))
        install(QStringLiteral("en"));
}

void LanguageManager::setLanguage(const QString &code)
{
    if (code == m_language)
        return;
    if (!install(code))
        return;
    QSettings().setValue(kSettingsKey, m_language);
    if (m_engine)
        m_engine->retranslate();   // перерисовать все qsTr без перезапуска
}

bool LanguageManager::install(const QString &code)
{
    QCoreApplication::removeTranslator(&m_translator);

    // Английский - язык исходных строк, перевод не нужен
    if (code != QLatin1String("en")) {
        if (!m_translator.load(QStringLiteral("BrainBus_") + code, QStringLiteral(":/i18n")))
            return false;
        QCoreApplication::installTranslator(&m_translator);
    }

    if (m_language != code) {
        m_language = code;
        emit languageChanged();
    }
    return true;
}
