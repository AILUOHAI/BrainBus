#pragma once

#include "LinkService.h"

#include <QVariantList>
#include <QVariantMap>

// Конфигурация панели (команды 60 читать / 61 применить / 62 сохранить),
// ответ {"type":"config"}. Ключи и значения - как в прошивке (device_config.h).
//
// Два набора значений:
//   canProtocol, fuelSource ...           - применено в панели (последний ответ)
//   draftCanProtocol, draftFuelSource ... - выставлено на экране, ещё не отправлено
// send() отправляет изменённые черновики, ответ панели сбрасывает черновики
// к применённым значениям. *Dirty - черновик отличается от панели.
class DeviceConfig : public SettingsBlock
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // 0 выкл, 1 rusEFI, 2 ABIT
    Q_PROPERTY(int canProtocol READ canProtocol NOTIFY configChanged)
    // 0 аналог, 1 CAN, 2 радио-ДУТ по RS-485
    Q_PROPERTY(int fuelSource  READ fuelSource  NOTIFY configChanged)
    // биты: 0 масло, 1 топливо, 2 АКБ, 3 ОЖ, 4 окно DTC
    Q_PROPERTY(int features    READ features    NOTIFY configChanged)
    // 0 панель (свои), 1 ABIT, 2 rusEFI
    Q_PROPERTY(int motoSource  READ motoSource  NOTIFY configChanged)
    Q_PROPERTY(QString motoSourceText READ motoSourceText NOTIFY configChanged)
    // объём бака, л: 0 - по таблице калибровки (наибольшее значение)
    Q_PROPERTY(int tankLiters  READ tankLiters  NOTIFY configChanged)

    // Черновики (на экране)
    Q_PROPERTY(int draftCanProtocol READ draftCanProtocol WRITE setDraftCanProtocol NOTIFY draftChanged)
    Q_PROPERTY(int draftFuelSource  READ draftFuelSource  WRITE setDraftFuelSource  NOTIFY draftChanged)
    Q_PROPERTY(int draftFeatures    READ draftFeatures    WRITE setDraftFeatures    NOTIFY draftChanged)
    Q_PROPERTY(int draftMotoSource  READ draftMotoSource  WRITE setDraftMotoSource  NOTIFY draftChanged)
    Q_PROPERTY(int draftTankLiters  READ draftTankLiters  WRITE setDraftTankLiters  NOTIFY draftChanged)

    Q_PROPERTY(bool canProtocolDirty READ canProtocolDirty NOTIFY draftChanged)
    Q_PROPERTY(bool fuelSourceDirty  READ fuelSourceDirty  NOTIFY draftChanged)
    Q_PROPERTY(bool featuresDirty    READ featuresDirty    NOTIFY draftChanged)
    Q_PROPERTY(bool motoSourceDirty  READ motoSourceDirty  NOTIFY draftChanged)
    Q_PROPERTY(bool tankLitersDirty  READ tankLitersDirty  NOTIFY draftChanged)

    // Лампы и окно DTC для страницы "DTC и предупреждения":
    // [{bit, label, description, on}] - on по черновику
    Q_PROPERTY(QVariantList lamps     READ lamps     NOTIFY draftChanged)
    Q_PROPERTY(QVariantMap  dtcWindow READ dtcWindow NOTIFY draftChanged)

public:
    explicit DeviceConfig(DeviceLink *link, QObject *parent = nullptr);

    static DeviceConfig *create(QQmlEngine *, QJSEngine *);

    int canProtocol() const { return m_canProtocol; }
    int fuelSource() const  { return m_fuelSource; }
    int features() const    { return m_features; }
    int motoSource() const  { return m_motoSource; }
    int tankLiters() const  { return m_tankLiters; }
    QString motoSourceText() const;

    int  draftCanProtocol() const { return m_draftCanProtocol; }
    int  draftFuelSource() const  { return m_draftFuelSource; }
    int  draftFeatures() const    { return m_draftFeatures; }
    int  draftMotoSource() const  { return m_draftMotoSource; }
    void setDraftCanProtocol(int value);
    void setDraftFuelSource(int value);
    void setDraftFeatures(int value);
    void setDraftMotoSource(int value);
    int  draftTankLiters() const  { return m_draftTankLiters; }
    void setDraftTankLiters(int value);

    bool canProtocolDirty() const { return valid() && m_draftCanProtocol != m_canProtocol; }
    bool fuelSourceDirty() const  { return valid() && m_draftFuelSource != m_fuelSource; }
    bool featuresDirty() const    { return valid() && m_draftFeatures != m_features; }
    bool motoSourceDirty() const  { return valid() && m_draftMotoSource != m_motoSource; }
    bool tankLitersDirty() const  { return valid() && m_draftTankLiters != m_tankLiters; }

    QVariantList lamps() const;
    QVariantMap  dtcWindow() const;

    Q_INVOKABLE void request();
    // Отправить изменённое: {"can_protocol":1}, {"fuel_source":0}, {"features":31}, {"moto_source":0}
    Q_INVOKABLE void apply(const QVariantMap &values);
    Q_INVOKABLE void save();

    // Включить / выключить бит features в черновике
    Q_INVOKABLE void setFeature(int bit, bool on);
    // Отправить изменённые черновики (Отправить)
    Q_INVOKABLE void send();

signals:
    void configChanged();
    void draftChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;   // вкладка открыта - прочитать

private:
    QVariantMap featureItem(int bit, const QString &label, const QString &description) const;

    int m_canProtocol = 1;
    int m_fuelSource = 0;
    int m_features = 0x1F;
    int m_motoSource = 0;
    int m_tankLiters = 0;
    int m_draftTankLiters = 0;

    int m_draftCanProtocol = 1;
    int m_draftFuelSource = 0;
    int m_draftFeatures = 0x1F;
    int m_draftMotoSource = 0;
};
