#pragma once

#include "LinkService.h"

#include <QElapsedTimer>
#include <QFile>
#include <QStringListModel>
#include <QUrl>
#include <QVariantList>

class QTimer;

// Приёмник GPS/GNSS на панели (V0.3: MAX-M10S, протокол UBX; до V0.2: ATGM336H, NMEA):
//   50 состояние, 51 поиск скорости UART, 52 применить [baud, period_ms, save],
//   74 подробности UBX, 75 настройки приёмника [системы, модель движения].
// Ответы: gps_status, gps_scan, gps_config, gps_save, gps_info (только MAX-M10S).
class Gps : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool       uartFound       READ uartFound       NOTIFY statusChanged)
    Q_PROPERTY(bool       scanBusy        READ scanBusy        NOTIFY statusChanged)
    Q_PROPERTY(bool       configBusy      READ configBusy      NOTIFY statusChanged)
    Q_PROPERTY(int        uartBaud        READ uartBaud        NOTIFY statusChanged)
    Q_PROPERTY(int        periodMs        READ periodMs        NOTIFY statusChanged)   // измерен панелью
    Q_PROPERTY(bool       fixValid        READ fixValid        NOTIFY statusChanged)
    Q_PROPERTY(int        fixQuality      READ fixQuality      NOTIFY statusChanged)
    Q_PROPERTY(int        satellites      READ satellites      NOTIFY statusChanged)
    Q_PROPERTY(double     hdop            READ hdop            NOTIFY statusChanged)
    Q_PROPERTY(double     speedKph        READ speedKph        NOTIFY statusChanged)
    Q_PROPERTY(qulonglong nmeaOk          READ nmeaOk          NOTIFY statusChanged)
    Q_PROPERTY(qulonglong checksumErrors  READ checksumErrors  NOTIFY statusChanged)
    // Внешняя антенна: "OK", "OPEN" (обрыв), "SHORT" (замыкание), "UNKNOWN"
    Q_PROPERTY(QString    antenna         READ antenna         NOTIFY statusChanged)
    // Результат последней операции пользователя (поиск, применение, чтение)
    Q_PROPERTY(QString    statusText      READ statusText      NOTIFY statusChanged)
    Q_PROPERTY(bool       lastOperationOk READ lastOperationOk NOTIFY statusChanged)

    // ── Для вкладки GPS ───────────────────────────────────────────────────────
    Q_PROPERTY(bool    busy          READ busy          NOTIFY statusChanged)   // поиск или применение
    Q_PROPERTY(bool    canConfigure  READ canConfigure  NOTIFY statusChanged)
    Q_PROPERTY(bool    antennaFault  READ antennaFault  NOTIFY statusChanged)
    Q_PROPERTY(QString antennaText   READ antennaText   NOTIFY statusChanged)
    Q_PROPERTY(QString fixText       READ fixText       NOTIFY statusChanged)   // "ЕСТЬ • Q1" / "НЕТ РЕШЕНИЯ"
    Q_PROPERTY(QString periodText    READ periodText    NOTIFY statusChanged)   // "100 мс" / "Измеряется..."
    Q_PROPERTY(QString rateText      READ rateText      NOTIFY statusChanged)   // "10 Гц" / "Измеряется..."

    // ── Навигация и небо (прошивка 2026-12-03; панель сама ставит 115200 бод / 10 Гц) ──
    Q_PROPERTY(QString timeText      READ timeText      NOTIFY statusChanged)   // UTC "чч:мм:сс", "" - нет
    Q_PROPERTY(QString dateText      READ dateText      NOTIFY statusChanged)   // "дд.мм.гггг", "" - нет
    Q_PROPERTY(bool    hasPosition   READ hasPosition   NOTIFY statusChanged)
    Q_PROPERTY(double  latitude      READ latitude      NOTIFY statusChanged)   // град
    Q_PROPERTY(double  longitude     READ longitude     NOTIFY statusChanged)
    Q_PROPERTY(QString positionText  READ positionText  NOTIFY statusChanged)   // "55.75580° N, 37.61730° E"
    Q_PROPERTY(QString altitudeText  READ altitudeText  NOTIFY statusChanged)   // "152 м" / "—"
    Q_PROPERTY(QString courseText    READ courseText    NOTIFY statusChanged)   // "245° ЮЗ" / "—"
    Q_PROPERTY(int     satsInView    READ satsInView    NOTIFY statusChanged)   // видимые (все системы)
    Q_PROPERTY(int     satsHeard     READ satsHeard     NOTIFY statusChanged)   // с сигналом (SNR > 0)
    // [{system, systemName, prn, elevation, azimuth, snr}], сначала с сигналом
    Q_PROPERTY(QVariantList sats     READ sats          NOTIFY statusChanged)
    Q_PROPERTY(QString fixAgeText    READ fixAgeText    NOTIFY statusChanged)   // "0.1 с назад" / "не было"

    // Выбор пользователя (скорость UART и период навигации) для "Применить и сохранить".
    // Берётся из панели при открытии вкладки и после операций, а не при каждом опросе.
    Q_PROPERTY(int selectedBaud     READ selectedBaud     WRITE setSelectedBaud     NOTIFY selectionChanged)
    Q_PROPERTY(int selectedPeriodMs READ selectedPeriodMs WRITE setSelectedPeriodMs NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList baudOptions READ baudOptions CONSTANT)                  // [{text, value}]
    Q_PROPERTY(QVariantList rateOptions READ rateOptions NOTIFY statusChanged)

    // ── MAX-M10S (UBX, ответ gps_info). ubx = false - старая плата, этих данных нет ──
    Q_PROPERTY(bool    ubx           READ ubx           NOTIFY infoChanged)
    Q_PROPERTY(QString fixTypeText   READ fixTypeText   NOTIFY infoChanged)   // "3D" / "2D" / "НЕТ"
    Q_PROPERTY(int     satsUsed      READ satsUsed      NOTIFY infoChanged)
    Q_PROPERTY(QString hAccText      READ hAccText      NOTIFY infoChanged)   // "± 1.4 м"
    Q_PROPERTY(QString vAccText      READ vAccText      NOTIFY infoChanged)
    Q_PROPERTY(QString sAccText      READ sAccText      NOTIFY infoChanged)   // "± 0.3 км/ч"
    Q_PROPERTY(QString headAccText   READ headAccText   NOTIFY infoChanged)
    Q_PROPERTY(QString pdopText      READ pdopText      NOTIFY infoChanged)
    Q_PROPERTY(QString preciseSpeedText READ preciseSpeedText NOTIFY infoChanged)  // "45.27 км/ч"
    Q_PROPERTY(QString utcText       READ utcText       NOTIFY infoChanged)   // "15.12.2026 03:12:01.300"
    Q_PROPERTY(int     jamming       READ jamming       NOTIFY infoChanged)   // 0 неизв., 1 нет, 2 есть, 3 сильные
    Q_PROPERTY(QString jammingText   READ jammingText   NOTIFY infoChanged)
    Q_PROPERTY(int     noise         READ noise         NOTIFY infoChanged)
    Q_PROPERTY(int     agc           READ agc           NOTIFY infoChanged)   // 0..8191
    Q_PROPERTY(int     cw            READ cw            NOTIFY infoChanged)   // 0..255
    Q_PROPERTY(qulonglong ubxFrames  READ ubxFrames     NOTIFY infoChanged)
    Q_PROPERTY(qulonglong ubxBad     READ ubxBad        NOTIFY infoChanged)
    // Настройки приёмника: то, что в EEPROM панели
    Q_PROPERTY(int     systems       READ systems       NOTIFY infoChanged)
    Q_PROPERTY(int     dynModel      READ dynModel      NOTIFY infoChanged)
    Q_PROPERTY(QVariantList systemsOptions  READ systemsOptions  CONSTANT)
    Q_PROPERTY(QVariantList dynModelOptions READ dynModelOptions CONSTANT)
    Q_PROPERTY(bool    settingsBusy  READ settingsBusy  NOTIFY infoChanged)
    Q_PROPERTY(QString settingsText  READ settingsText  NOTIFY infoChanged)   // результат последней настройки
    Q_PROPERTY(bool    settingsOk    READ settingsOk    NOTIFY infoChanged)

    Q_PROPERTY(QVariantList imuAxes READ imuAxes NOTIFY statusChanged)
    Q_PROPERTY(double imuRoll READ imuRoll NOTIFY statusChanged)
    Q_PROPERTY(double imuPitch READ imuPitch NOTIFY statusChanged)
    Q_PROPERTY(QString imuZeroStatus READ imuZeroStatus NOTIFY statusChanged)
    Q_PROPERTY(bool imuZeroActive READ imuZeroActive NOTIFY statusChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY logChanged)
    Q_PROPERTY(QAbstractItemModel *logLines READ logLines CONSTANT)
    Q_PROPERTY(QString logError READ logError NOTIFY logChanged)
    Q_PROPERTY(QString logPath READ logPath NOTIFY logChanged)

public:
    bool    ubx() const          { return m_ubx; }
    QString fixTypeText() const;
    int     satsUsed() const     { return m_satsUsed; }
    QString hAccText() const;
    QString vAccText() const;
    QString sAccText() const;
    QString headAccText() const;
    QString pdopText() const;
    QString preciseSpeedText() const;
    QString utcText() const;
    int     jamming() const      { return m_jamming; }
    QString jammingText() const;
    int     noise() const        { return m_noise; }
    int     agc() const          { return m_agc; }
    int     cw() const           { return m_cw; }
    qulonglong ubxFrames() const { return m_ubxFrames; }
    qulonglong ubxBad() const    { return m_ubxBad; }
    int     systems() const      { return m_systems; }
    int     dynModel() const     { return m_dynModel; }
    QVariantList systemsOptions() const;
    QVariantList dynModelOptions() const;
    bool    settingsBusy() const { return m_settingsBusy; }
    QString settingsText() const { return m_settingsText; }
    bool    settingsOk() const   { return m_settingsOk; }
    // Записать в панель (EEPROM) и в модуль. Смена систем - модуль заново ищет спутники.
    Q_INVOKABLE void applySettings(int systems, int dynModel);

    QVariantList imuAxes() const;
    double imuRoll() const;
    double imuPitch() const;
    QString imuZeroStatus() const { return m_imuZeroStatus; }
    bool imuZeroActive() const { return m_imuZeroTimer.isValid(); }
    Q_INVOKABLE void startImuZero();
    Q_INVOKABLE void cancelImuZero();
    bool recording() const { return m_log.isOpen(); }
    QAbstractItemModel *logLines() { return &m_logLines; }
    QString logError() const { return m_logError; }
    QString logPath() const { return m_logPath; }
    Q_INVOKABLE void startLog(const QUrl &destination);
    Q_INVOKABLE void stopLog();

    explicit Gps(DeviceLink *link, QObject *parent = nullptr);

    static Gps *create(QQmlEngine *, QJSEngine *);

    bool       uartFound() const       { return m_uartFound; }
    bool       scanBusy() const        { return m_scanBusy; }
    bool       configBusy() const      { return m_configBusy; }
    int        uartBaud() const        { return m_uartBaud; }
    int        periodMs() const        { return m_periodMs; }
    bool       fixValid() const        { return m_fixValid; }
    int        fixQuality() const      { return m_fixQuality; }
    int        satellites() const      { return m_satellites; }
    double     hdop() const            { return m_hdop; }
    double     speedKph() const        { return m_speedKph; }
    qulonglong nmeaOk() const          { return m_nmeaOk; }
    qulonglong checksumErrors() const  { return m_checksumErrors; }
    QString    antenna() const         { return m_antenna; }
    QString    statusText() const      { return m_statusText; }
    bool       lastOperationOk() const { return m_lastOperationOk; }

    bool    busy() const          { return m_scanBusy || m_configBusy; }
    bool    canConfigure() const  { return m_uartFound && !busy(); }
    bool    antennaFault() const;
    QString antennaText() const;
    QString fixText() const;
    QString periodText() const;
    QString rateText() const;

    QString timeText() const      { return m_timeText; }
    QString dateText() const      { return m_dateText; }
    bool    hasPosition() const   { return m_hasPosition; }
    double  latitude() const      { return m_latitude; }
    double  longitude() const     { return m_longitude; }
    QString positionText() const;
    QString altitudeText() const;
    QString courseText() const;
    int     satsInView() const    { return m_satsInView; }
    int     satsHeard() const;
    QVariantList sats() const     { return m_sats; }
    QString fixAgeText() const;

    int  selectedBaud() const     { return m_selectedBaud; }
    int  selectedPeriodMs() const { return m_selectedPeriodMs; }
    void setSelectedBaud(int baud);
    void setSelectedPeriodMs(int periodMs);
    QVariantList baudOptions() const;
    QVariantList rateOptions() const;

    Q_INVOKABLE void requestStatus();   // "Прочитать настройки" - с текстом результата
    Q_INVOKABLE void poll();            // фоновое обновление значений, текст не меняет
    Q_INVOKABLE void scan();
    Q_INVOKABLE void apply(int baud, int periodMs, bool save);
    // "Применить и сохранить" с выбором пользователя
    Q_INVOKABLE void applySelected();

    static QString rateTextFor(int periodMs);

signals:
    void statusChanged();
    void infoChanged();
    void logChanged();
    void logEntryAdded();
    void statusRead();       // ответ на requestStatus()
    void scanFinished();
    void configFinished();
    void selectionChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    // Вкладка открыта и есть связь - опрос раз в секунду
    void runningChanged(bool running) override;

private:
    void handleStatus(const QJsonObject &p);
    void handleInfo(const QJsonObject &p);
    void writeLog(const QString &type, const QJsonObject &payload, const QString &summary);
    QFile m_log;
    QVariantList m_imuAxes;
    bool m_boardZeroSupported = false;
    bool m_boardZeroed = false;
    double m_boardRoll = 0.0;
    double m_boardPitch = 0.0;
    QVariantList m_imuReference;
    QList<QVariantList> m_imuZeroSamples;
    QElapsedTimer m_imuZeroTimer;
    QString m_imuZeroStatus;
    void collectImuZero();
    QStringListModel m_logLines;
    QString m_logError;
    QString m_logPath;
    void handleScan(const QJsonObject &p);
    void handleConfig(const QJsonObject &p);
    void handleSave(const QJsonObject &p);
    void setOperation(const QString &text, bool ok);
    bool requireConnection();
    void takeSelectionFromDevice();

    bool       m_uartFound = false;
    bool       m_scanBusy = false;
    bool       m_configBusy = false;
    int        m_uartBaud = 0;
    int        m_periodMs = 0;
    bool       m_fixValid = false;
    int        m_fixQuality = 0;
    int        m_satellites = 0;
    double     m_hdop = 0.0;
    double     m_speedKph = 0.0;
    qulonglong m_nmeaOk = 0;
    qulonglong m_checksumErrors = 0;
    QString    m_antenna = QStringLiteral("UNKNOWN");
    QString    m_statusText;
    bool       m_lastOperationOk = false;

    QString      m_timeText;
    QString      m_dateText;
    bool         m_hasPosition = false;
    double       m_latitude = 0.0;
    double       m_longitude = 0.0;
    bool         m_hasAltitude = false;
    double       m_altitude = 0.0;
    bool         m_hasCourse = false;
    double       m_course = 0.0;
    int          m_fixAgeMs = -1;
    int          m_satsInView = 0;
    QVariantList m_sats;

    // gps_info (MAX-M10S); отрицательное - нет данных
    bool       m_ubx = false;
    int        m_fixType = 0;
    bool       m_fixOk = false;
    int        m_satsUsed = 0;
    double     m_hAcc = -1, m_vAcc = -1, m_sAcc = -1, m_headAcc = -1, m_pdop = -1;
    double     m_preciseSpeed = -1;
    QString    m_utc;
    int        m_jamming = 0, m_noise = -1, m_agc = -1, m_cw = -1;
    qulonglong m_ubxFrames = 0, m_ubxBad = 0;
    int        m_systems = 0, m_dynModel = 0;
    bool       m_settingsBusy = false;
    bool       m_settingsOk = true;
    QString    m_settingsText;
    QElapsedTimer m_settingsSince;

    // ждём ответ на requestStatus(): фоновые опросы не меняют текст операции
    bool m_userStatusRequest = false;
    // сразу после поиска/применения панель может ещё сообщать busy=false,
    // пока её задача не взяла запрос - держим своё состояние 3 с
    QElapsedTimer m_busySince;

    int     m_selectedBaud = 9600;
    int     m_selectedPeriodMs = 1000;
    bool    m_syncPending = true;   // взять выбор из панели при первом ответе
    QTimer *m_pollTimer = nullptr;
};
