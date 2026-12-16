#pragma once

#include "LinkService.h"

class QTimer;

// Моточасы панели: 33 читать, 32 записать [пароль, часы ×10], 67 обнулить [пароль].
// Ответ {"type":"motohours"}. Пароль проверяет панель.
class Motohours : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool    valid       READ valid       NOTIFY valuesChanged)   // ответ уже был
    Q_PROPERTY(double  internalH   READ internalH   NOTIFY valuesChanged)   // свои, ч
    Q_PROPERTY(bool    loaded      READ loaded      NOTIFY valuesChanged)   // прочитаны из EEPROM
    Q_PROPERTY(double  rate        READ rate        NOTIFY valuesChanged)   // ускорение счёта сейчас
    Q_PROPERTY(double  abitEngineH READ abitEngineH NOTIFY valuesChanged)   // ABIT: с включения
    Q_PROPERTY(double  abitTotalH  READ abitTotalH  NOTIFY valuesChanged)   // ABIT: счётчик ЭБУ
    Q_PROPERTY(double  displayH    READ displayH    NOTIFY valuesChanged)   // что показывает панель
    Q_PROPERTY(bool    lastOk      READ lastOk      NOTIFY statusChanged)
    Q_PROPERTY(QString statusText  READ statusText  NOTIFY statusChanged)

    // Готовые тексты "1234.5 ч" ("—", пока нет ответа)
    Q_PROPERTY(QString displayText     READ displayText     NOTIFY valuesChanged)
    Q_PROPERTY(QString internalText    READ internalText    NOTIFY valuesChanged)
    Q_PROPERTY(QString rateText        READ rateText        NOTIFY valuesChanged)
    Q_PROPERTY(QString abitEngineText  READ abitEngineText  NOTIFY valuesChanged)
    Q_PROPERTY(QString abitTotalText   READ abitTotalText   NOTIFY valuesChanged)

    // Значение для записи - при открытии вкладки берётся из своих моточасов
    Q_PROPERTY(double draftHours READ draftHours WRITE setDraftHours NOTIFY draftHoursChanged)
    // "Обнулить" нажато один раз - ждём подтверждения (второе нажатие)
    Q_PROPERTY(bool resetArmed READ resetArmed NOTIFY resetArmedChanged)

public:
    explicit Motohours(DeviceLink *link, QObject *parent = nullptr);

    static Motohours *create(QQmlEngine *, QJSEngine *);

    bool    valid() const       { return m_valid; }
    double  internalH() const   { return m_internalH; }
    bool    loaded() const      { return m_loaded; }
    double  rate() const        { return m_rate; }
    double  abitEngineH() const { return m_abitEngineH; }
    double  abitTotalH() const  { return m_abitTotalH; }
    double  displayH() const    { return m_displayH; }
    bool    lastOk() const      { return m_lastOk; }
    QString statusText() const  { return m_statusText; }

    QString displayText() const    { return hoursText(m_displayH); }
    QString internalText() const;
    QString rateText() const;
    QString abitEngineText() const { return hoursText(m_abitEngineH); }
    QString abitTotalText() const  { return hoursText(m_abitTotalH); }

    double draftHours() const { return m_draftHours; }
    void   setDraftHours(double hours);
    bool   resetArmed() const { return m_resetArmed; }

    Q_INVOKABLE void request();
    Q_INVOKABLE void write(const QString &password, double hours);
    Q_INVOKABLE void reset(const QString &password);

    // Кнопки вкладки: записать draftHours; обнулить - со второго нажатия
    Q_INVOKABLE void writeDraft(const QString &password);
    Q_INVOKABLE void resetPressed(const QString &password);

signals:
    void valuesChanged();
    void statusChanged();
    void draftHoursChanged();
    void resetArmedChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    // Вкладка открыта и есть связь - опрос раз в секунду
    void runningChanged(bool running) override;

private:
    bool requireConnection();
    void setResetArmed(bool armed);
    QString hoursText(double hours) const;
    void setStatus(const QString &text, bool ok);

    bool    m_valid = false;
    double  m_internalH = 0.0;
    bool    m_loaded = false;
    double  m_rate = 1.0;
    double  m_abitEngineH = 0.0;
    double  m_abitTotalH = 0.0;
    double  m_displayH = 0.0;
    bool    m_lastOk = false;
    QString m_statusText;

    double  m_draftHours = 0.0;
    bool    m_takeDraft = true;      // взять draftHours из ответа панели
    bool    m_resetArmed = false;
    QTimer *m_pollTimer = nullptr;
};
