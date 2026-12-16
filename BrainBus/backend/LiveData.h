#pragma once

#include "LinkService.h"

#include <QHash>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class QTimer;

// Живые данные панели: команда 34 каждые 100 мс, ответ {"type":"update"}.
// Значения приходят ×100 (кроме счётчиков и флагов).
//
// Для вкладки "Параметры": channels - список каналов (единица, формат, шкала,
// цвет, показывать ли график), history - значения каналов за последнюю минуту
// (раз в 100 мс), по ключу канала.
class LiveData : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(double rpm          READ rpm          NOTIFY valuesChanged)
    Q_PROPERTY(double map          READ map          NOTIFY valuesChanged)   // кПа
    Q_PROPERTY(double tps          READ tps          NOTIFY valuesChanged)   // %
    Q_PROPERTY(double afr          READ afr          NOTIFY valuesChanged)
    Q_PROPERTY(double ignTiming    READ ignTiming    NOTIFY valuesChanged)
    Q_PROPERTY(double speed        READ speed        NOTIFY valuesChanged)
    Q_PROPERTY(double clt          READ clt          NOTIFY valuesChanged)   // °C
    Q_PROPERTY(double iat          READ iat          NOTIFY valuesChanged)
    Q_PROPERTY(double oilTemp      READ oilTemp      NOTIFY valuesChanged)
    Q_PROPERTY(double oilPress     READ oilPress     NOTIFY valuesChanged)   // бар
    Q_PROPERTY(double oilLevel     READ oilLevel     NOTIFY valuesChanged)
    // X калибровки топлива: аналог - напряжение датчика (В), CAN - процент от ЭБУ
    Q_PROPERTY(double fuelLevelRaw READ fuelLevelRaw NOTIFY valuesChanged)
    Q_PROPERTY(double fuelLevel    READ fuelLevel    NOTIFY valuesChanged)   // литры, по таблице
    Q_PROPERTY(double battVolt     READ battVolt     NOTIFY valuesChanged)
    Q_PROPERTY(double fuelUsed     READ fuelUsed     NOTIFY valuesChanged)
    Q_PROPERTY(int    pps          READ pps          NOTIFY valuesChanged)
    Q_PROPERTY(int    knockCount   READ knockCount   NOTIFY valuesChanged)
    Q_PROPERTY(bool   canLink      READ canLink      NOTIFY valuesChanged)   // ЭБУ на связи по CAN
    // Ошибка, которая сейчас в окне ошибок панели (ЭБУ, обрыв CAN, авария выхода); нет - пустые строки
    Q_PROPERTY(QString errCode     READ errCode      NOTIFY valuesChanged)
    Q_PROPERTY(QString errText     READ errText      NOTIFY valuesChanged)

    // Опрос можно выключить (например, для отладки)
    Q_PROPERTY(bool pollingEnabled READ pollingEnabled WRITE setPollingEnabled NOTIFY pollingEnabledChanged)

    // [{key, prop, unit, decimals, max, color, chart}] - prop: имя свойства значения
    Q_PROPERTY(QVariantList channels READ channels NOTIFY channelsChanged)
    // {key: [значения, старые первыми]}, шаг historyStepMs, длина historySeconds
    Q_PROPERTY(QVariantMap history READ history NOTIFY historyChanged)
    Q_PROPERTY(int historyStepMs  READ historyStepMs  CONSTANT)
    Q_PROPERTY(int historySeconds READ historySeconds CONSTANT)

public:
    explicit LiveData(DeviceLink *link, QObject *parent = nullptr);

    static LiveData *create(QQmlEngine *, QJSEngine *);

    double rpm() const          { return m_rpm; }
    double map() const          { return m_map; }
    double tps() const          { return m_tps; }
    double afr() const          { return m_afr; }
    double ignTiming() const    { return m_ignTiming; }
    double speed() const        { return m_speed; }
    double clt() const          { return m_clt; }
    double iat() const          { return m_iat; }
    double oilTemp() const      { return m_oilTemp; }
    double oilPress() const     { return m_oilPress; }
    double oilLevel() const     { return m_oilLevel; }
    double fuelLevelRaw() const { return m_fuelLevelRaw; }
    double fuelLevel() const    { return m_fuelLevel; }
    double battVolt() const     { return m_battVolt; }
    double fuelUsed() const     { return m_fuelUsed; }
    int    pps() const          { return m_pps; }
    int    knockCount() const   { return m_knockCount; }
    bool   canLink() const      { return m_canLink; }
    QString errCode() const     { return m_errCode; }
    QString errText() const     { return m_errText; }

    bool pollingEnabled() const { return m_pollingEnabled; }
    void setPollingEnabled(bool enabled);

    QVariantList channels() const;
    QVariantMap  history() const;
    int historyStepMs() const;
    int historySeconds() const;

    // Показать / скрыть график канала
    Q_INVOKABLE void setChartVisible(const QString &key, bool visible);

signals:
    void valuesChanged();
    void pollingEnabledChanged();
    void channelsChanged();
    void historyChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;

private:
    void updatePolling();
    void sampleHistory();
    double channelValue(const QString &key) const;

    QTimer *m_pollTimer = nullptr;
    bool    m_pollingEnabled = true;

    double m_rpm = 0, m_map = 0, m_tps = 0, m_afr = 0, m_ignTiming = 0, m_speed = 0;
    double m_clt = 0, m_iat = 0, m_oilTemp = 0, m_oilPress = 0, m_oilLevel = 0;
    double m_fuelLevelRaw = 0, m_fuelLevel = 0, m_battVolt = 0, m_fuelUsed = 0;
    int    m_pps = 0, m_knockCount = 0;
    bool   m_canLink = false;
    QString m_errCode, m_errText;

    QSet<QString> m_chartsVisible;
    QHash<QString, QVector<double>> m_history;
    QTimer *m_historyTimer = nullptr;
};
