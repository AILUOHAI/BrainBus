#pragma once

#include <QJsonArray>
#include <QObject>
#include <QtQml/qqml.h>
#include <QWebSocket>
#include <QTimer>
#include <QJsonObject>
#include <QVariantList>

class ConnectionManager : public QObject
{
    Q_OBJECT

    // ── Соединение ────────────────────────────────────────────────────────────
    Q_PROPERTY(QString  connectionState   READ connectionState   NOTIFY connectionStateChanged)
    Q_PROPERTY(QString  statusText        READ statusText        NOTIFY statusTextChanged)
    Q_PROPERTY(QString  host              READ host              WRITE setHost   NOTIFY hostChanged)
    Q_PROPERTY(int      port              READ port              WRITE setPort   NOTIFY portChanged)

    // ── Live данные (команда 34) ───────────────────────────────────────────────
    Q_PROPERTY(double   rpm          READ rpm          NOTIFY rpmChanged)
    Q_PROPERTY(double   map          READ map          NOTIFY mapChanged)
    Q_PROPERTY(double   tps          READ tps          NOTIFY tpsChanged)
    Q_PROPERTY(double   afr          READ afr          NOTIFY afrChanged)
    Q_PROPERTY(double   ignTiming    READ ignTiming    NOTIFY ignTimingChanged)
    Q_PROPERTY(double   speed        READ speed        NOTIFY speedChanged)
    Q_PROPERTY(double   clt          READ clt          NOTIFY cltChanged)
    Q_PROPERTY(double   iat          READ iat          NOTIFY iatChanged)
    Q_PROPERTY(double   oilTemp      READ oilTemp      NOTIFY oilTempChanged)
    Q_PROPERTY(double   oilPress     READ oilPress     NOTIFY oilPressChanged)
    Q_PROPERTY(double   oilLevel     READ oilLevel     NOTIFY oilLevelChanged)
    Q_PROPERTY(double   fuelLevelraw READ fuelLevelraw NOTIFY fuelLevelrawChanged)
    Q_PROPERTY(double   fuelLevel    READ fuelLevel    NOTIFY fuelLevelChanged)
    Q_PROPERTY(double   battVolt     READ battVolt     NOTIFY battVoltChanged)
    Q_PROPERTY(double   fueluseds    READ fueluseds    NOTIFY fuelusedsChanged)
    Q_PROPERTY(int      pps          READ pps          NOTIFY ppsChanged)
    Q_PROPERTY(int      knockCt      READ knockCt      NOTIFY knockCtChanged)
    Q_PROPERTY(int      motorhours   READ motorhours   NOTIFY motorhoursChanged)

    // ── Калибровки ────────────────────────────────────────────────────────────
    Q_PROPERTY(QVariantList fuelCalTable  READ fuelCalTable  NOTIFY fuelCalTableChanged)
    Q_PROPERTY(QVariantList oilCalTable   READ oilCalTable   NOTIFY oilCalTableChanged)

    // ── Опрос live ────────────────────────────────────────────────────────────
    Q_PROPERTY(bool livePollingEnabled READ livePollingEnabled
                   WRITE setLivePollingEnabled NOTIFY livePollingEnabledChanged)

public:
    explicit ConnectionManager(QObject *parent = nullptr);

    // Геттеры соединения
    QString connectionState()    const { return m_connectionState; }
    QString statusText()         const { return m_statusText; }
    QString host()               const { return m_host; }
    int     port()               const { return m_port; }
    void    setHost(const QString &h);
    void    setPort(int p);

    // Геттеры live
    double  rpm()          const { return m_rpm; }
    double  map()          const { return m_map; }
    double  tps()          const { return m_tps; }
    double  afr()          const { return m_afr; }
    double  ignTiming()    const { return m_ignTiming; }
    double  speed()        const { return m_speed; }
    double  clt()          const { return m_clt; }
    double  iat()          const { return m_iat; }
    double  oilTemp()      const { return m_oilTemp; }
    double  oilPress()     const { return m_oilPress; }
    double  oilLevel()     const { return m_oilLevel; }
    double  fuelLevelraw() const { return m_fuelLevelraw; }
    double  fuelLevel()    const { return m_fuelLevel; }
    double  battVolt()     const { return m_battVolt; }
    double  fueluseds()    const { return m_fueluseds; }
    int     pps()          const { return m_pps; }
    int     knockCt()      const { return m_knockCt; }
    int     motorhours()   const { return m_motorhours; }

    // Геттеры калибровок
    QVariantList fuelCalTable() const { return m_fuelCalTable; }
    QVariantList oilCalTable()  const { return m_oilCalTable; }

    // Опрос live
    bool livePollingEnabled() const { return m_livePollingEnabled; }
    void setLivePollingEnabled(bool enabled);

public slots:
    // ── Соединение ────────────────────────────────────────────────────────────
    Q_INVOKABLE void connectToTarget();
    Q_INVOKABLE void disconnectFromTarget();

    // ── Калибровка топлива ────────────────────────────────────────────────────
    Q_INVOKABLE void requestFuelCalibration();   // cmd 18
    Q_INVOKABLE void saveFuelCalibration();      // cmd 16
    Q_INVOKABLE void applyFuelCalibration(const QVariantList &values);

    // ── Калибровка масла ──────────────────────────────────────────────────────
    Q_INVOKABLE void requestOilCalibration();    // cmd 19
    Q_INVOKABLE void saveOilCalibration();       // cmd 17
    Q_INVOKABLE void applyOilCalibration(const QVariantList &values);

    // ── Live данные ───────────────────────────────────────────────────────────
    Q_INVOKABLE void requestLiveData();          // cmd 34

signals:
    void connectionStateChanged();
    void statusTextChanged();
    void hostChanged();
    void portChanged();

    void rpmChanged();
    void mapChanged();
    void tpsChanged();
    void afrChanged();
    void ignTimingChanged();
    void speedChanged();
    void cltChanged();
    void iatChanged();
    void oilTempChanged();
    void oilPressChanged();
    void oilLevelChanged();
    void fuelLevelrawChanged();
    void fuelLevelChanged();
    void battVoltChanged();
    void fuelusedsChanged();
    void ppsChanged();
    void knockCtChanged();
    void motorhoursChanged();

    void fuelCalTableChanged();
    void oilCalTableChanged();
    void livePollingEnabledChanged();

    void logMessage(const QString &tag, const QString &msg);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString &message);
    void onError(QAbstractSocket::SocketError error);
    void onPingTimer();

private:
    void sendCommandId(int id, const QJsonArray &params = {});
    void sendData(int dataType, const QVariantList &values);
    void parseIncoming(const QString &json);
    void setState(const QString &state, const QString &status);

    QWebSocket  *m_socket        = nullptr;
    QTimer      *m_pingTimer     = nullptr;
    QTimer      *m_livePollTimer = nullptr;

    QString m_connectionState  = "Idle";
    QString m_statusText       = "Не подключено";
    QString m_host             = "192.168.4.1";
    int     m_port             = 80;

    bool    m_livePollingEnabled = true;

    // live
    double  m_rpm = 0, m_map = 0, m_tps = 0, m_afr = 0;
    double  m_ignTiming = 0, m_speed = 0, m_clt = 0, m_iat = 0;
    double  m_oilTemp = 0, m_oilPress = 0, m_oilLevel = 0;
    double  m_fuelLevelraw = 0, m_fuelLevel = 0;
    double  m_battVolt = 0, m_fueluseds = 0;
    int     m_pps = 0, m_knockCt = 0, m_motorhours = 0;

    // calibration
    QVariantList m_fuelCalTable;
    QVariantList m_oilCalTable;
};
