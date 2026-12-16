#pragma once

#include "LinkService.h"

#include <QVariantList>
#include <QVariantMap>

// Входы / выход панели (команды 63 читать / 64 применить / 65 сохранить / 66 сброс аварии),
// ответ {"type":"io_config"}; живое состояние - из {"type":"update"}.
// Ключи - как в прошивке (io_control.h), токи в А*10.
//
// config - применено в панели, draft - выставлено на экране (та же структура).
// Страница меняет draft через setInput / setOutput / setDim / setStartStop*,
// send() отправляет draft, ответ панели сбрасывает draft к применённому.
class IoConfig : public SettingsBlock
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // {"dim":30, "in":[{func,mode,level,ind},{...}],
    //  "out":{ctrl,imin,imax,delay,trim,load,err}, "ss":{id,dlc,data[8]}}
    Q_PROPERTY(QVariantMap config READ config NOTIFY configChanged)

    // Черновик (на экране)
    Q_PROPERTY(QVariantMap draft READ draft NOTIFY draftChanged)
    Q_PROPERTY(bool    dirty        READ dirty        NOTIFY draftChanged)
    Q_PROPERTY(bool    anyStartStop READ anyStartStop NOTIFY draftChanged)   // вход с функцией старт/стоп
    Q_PROPERTY(QString ssIdText     READ ssIdText     NOTIFY draftChanged)   // "0x700"
    Q_PROPERTY(QString ssDataText   READ ssDataText   NOTIFY draftChanged)   // "01 00 00"
    Q_PROPERTY(double  minCurrent   READ minCurrent   NOTIFY draftChanged)   // А (черновик)
    Q_PROPERTY(double  maxCurrent   READ maxCurrent   NOTIFY draftChanged)   // А (черновик)
    Q_PROPERTY(QVariantList loadOptions READ loadOptions CONSTANT)           // [{text, value}]

    // Живое состояние
    Q_PROPERTY(bool   in1        READ in1        NOTIFY liveChanged)
    Q_PROPERTY(bool   in2        READ in2        NOTIFY liveChanged)
    Q_PROPERTY(bool   outOn      READ outOn      NOTIFY liveChanged)
    Q_PROPERTY(int    outFault   READ outFault   NOTIFY liveChanged)   // 0 нет, 1 обрыв, 2 замыкание, 3 перегрузка
    Q_PROPERTY(double outCurrent READ outCurrent NOTIFY liveChanged)   // А
    Q_PROPERTY(int    ssCount    READ ssCount    NOTIFY liveChanged)   // сколько раз ушёл кадр старт/стоп
    Q_PROPERTY(QString faultText READ faultText  NOTIFY liveChanged)   // текст ошибки выхода

public:
    explicit IoConfig(DeviceLink *link, QObject *parent = nullptr);

    static IoConfig *create(QQmlEngine *, QJSEngine *);

    QVariantMap config() const { return m_config; }
    bool   in1() const        { return m_in1; }
    bool   in2() const        { return m_in2; }
    bool   outOn() const      { return m_outOn; }
    int    outFault() const   { return m_outFault; }
    double outCurrent() const { return m_outCurrent; }
    int    ssCount() const    { return m_ssCount; }
    QString faultText() const;

    QVariantMap draft() const { return m_draft; }
    bool    dirty() const;
    bool    anyStartStop() const;
    QString ssIdText() const;
    QString ssDataText() const;
    double  minCurrent() const;
    double  maxCurrent() const;
    QVariantList loadOptions() const;

    Q_INVOKABLE void request();
    // Плоский список [ключ, значение, ключ, значение, ...]
    Q_INVOKABLE void apply(const QVariantList &pairs);
    Q_INVOKABLE void save();
    Q_INVOKABLE void resetFault();

    // Изменение черновика
    Q_INVOKABLE void setInput(int index, const QString &key, int value);   // func / mode / level / ind
    Q_INVOKABLE void setOutput(const QString &key, int value);             // ctrl / imin / imax / ...
    Q_INVOKABLE void setOutputCurrent(const QString &key, double amps);    // imin / imax в амперах
    Q_INVOKABLE void setDim(int percent);
    Q_INVOKABLE void setStartStopIdText(const QString &text);              // HEX, 0x000..0x7FF
    Q_INVOKABLE void setStartStopDataText(const QString &text);            // HEX-байты через пробел
    Q_INVOKABLE void setErrorFlag(int bit, bool on);                       // что показывать в окне ошибок
    // Отправить черновик (Отправить)
    Q_INVOKABLE void send();

signals:
    void configChanged();
    void liveChanged();
    void draftChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;   // вкладка открыта - прочитать

private:
    void handleLive(const QJsonObject &p);
    void setDraft(const QVariantMap &draft);
    int  outputValue(const QString &key) const;
    static QVariantMap defaults();
    static QVariantMap normalized(const QVariantMap &config);

    QVariantMap m_config;
    QVariantMap m_draft;
    bool   m_in1 = false, m_in2 = false, m_outOn = false;
    int    m_outFault = 0;
    double m_outCurrent = 0.0;
    int    m_ssCount = 0;
};
