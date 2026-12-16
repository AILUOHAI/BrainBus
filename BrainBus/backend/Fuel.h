#pragma once

#include "LinkService.h"

#include <QVariantList>

class QTimer;

// Топливный компьютер панели и радио-ДУТ (команды 76 / 77 / 78, ответ fuel_info).
//   76 - прочитать: литры в баке, поездка (потрачено, путь, расход, запас хода),
//        датчик ДУТ (связь, температура, батарея), выбранный бензин;
//   77 - сбросить поездку;  78 [марка] - бензин (0 авто, 1 - 92, 2 - 95, 3 - 98, 4 - 100).
// Пока вкладка открыта и есть связь - опрос раз в секунду. Старая прошивка команду
// не знает и молчит - тогда available = false и вкладка показывает подсказку.
// Тексты чисел (с единицами) готовит C++: в QML только вывод.
class Fuel : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool    available    READ available    NOTIFY changed)   // панель отвечает на 76
    Q_PROPERTY(int     source       READ source       NOTIFY changed)   // 0 аналог, 1 CAN, 2 ДУТ
    Q_PROPERTY(bool    levelOk      READ levelOk      NOTIFY changed)
    Q_PROPERTY(double  liters       READ liters       NOTIFY changed)
    Q_PROPERTY(double  tankLiters   READ tankLiters   NOTIFY changed)
    Q_PROPERTY(double  percent      READ percent      NOTIFY changed)
    Q_PROPERTY(QString litersText   READ litersText   NOTIFY changed)   // "142.6 л" / "—"
    Q_PROPERTY(QString rangeText    READ rangeText    NOTIFY changed)   // "≈ 405 км · 9.1 ч"

    // поездка
    Q_PROPERTY(QString usedText     READ usedText     NOTIFY changed)
    Q_PROPERTY(QString distText     READ distText     NOTIFY changed)
    Q_PROPERTY(QString timeText     READ timeText     NOTIFY changed)   // "1:18"
    Q_PROPERTY(QString l100Text     READ l100Text     NOTIFY changed)   // средний за поездку
    Q_PROPERTY(QString l100NowText  READ l100NowText  NOTIFY changed)   // последние ~2 км
    Q_PROPERTY(QString lhText       READ lhText       NOTIFY changed)   // сейчас (ЭБУ / последние 10 мин)
    Q_PROPERTY(QString lhAvgText    READ lhAvgText    NOTIFY changed)

    // датчик ДУТ
    Q_PROPERTY(bool    dutFound     READ dutFound     NOTIFY changed)
    Q_PROPERTY(bool    dutLink      READ dutLink      NOTIFY changed)
    Q_PROPERTY(QString dutLinkText  READ dutLinkText  NOTIFY changed)
    Q_PROPERTY(QString dutProtoText READ dutProtoText NOTIFY changed)   // "Modbus, адрес 1"
    Q_PROPERTY(QString dutTempText  READ dutTempText  NOTIFY changed)
    Q_PROPERTY(int     dutBatt      READ dutBatt      NOTIFY changed)   // 0 нет данных, 1 норма, 2 менять
    Q_PROPERTY(QString dutBattText  READ dutBattText  NOTIFY changed)
    Q_PROPERTY(QString dutAgeText   READ dutAgeText   NOTIFY changed)

    // бензин
    Q_PROPERTY(int          grade        READ grade        NOTIFY changed)
    Q_PROPERTY(QVariantList gradeOptions READ gradeOptions CONSTANT)
    Q_PROPERTY(QString      statusText   READ statusText   NOTIFY changed)

public:
    explicit Fuel(DeviceLink *link, QObject *parent = nullptr);
    static Fuel *create(QQmlEngine *, QJSEngine *);

    bool    available() const  { return m_available; }
    int     source() const     { return m_source; }
    bool    levelOk() const    { return m_levelOk; }
    double  liters() const     { return m_liters; }
    double  tankLiters() const { return m_tank; }
    double  percent() const    { return m_percent; }
    QString litersText() const;
    QString rangeText() const;
    QString usedText() const;
    QString distText() const;
    QString timeText() const;
    QString l100Text() const;
    QString l100NowText() const;
    QString lhText() const;
    QString lhAvgText() const;
    bool    dutFound() const   { return m_dutProto != 0; }
    bool    dutLink() const    { return m_dutLink; }
    QString dutLinkText() const;
    QString dutProtoText() const;
    QString dutTempText() const;
    int     dutBatt() const    { return m_dutBatt; }
    QString dutBattText() const;
    QString dutAgeText() const;
    int     grade() const      { return m_grade; }
    QVariantList gradeOptions() const;
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE void resetTrip();
    Q_INVOKABLE void setGrade(int grade);

signals:
    void changed();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;

private:
    void poll();
    static QString num1(double v, const QString &unit);   // "-" при v < 0

    QTimer *m_pollTimer = nullptr;
    bool    m_available = false;
    int     m_source = 0;
    bool    m_levelOk = false;
    double  m_liters = 0, m_tank = 0, m_percent = 0;
    double  m_used = 0, m_dist = 0, m_l100 = -1, m_l100Now = -1;
    double  m_lhNow = -1, m_lhRecent = -1, m_lhAvg = -1, m_rangeKm = -1, m_rangeH = -1;
    qint64  m_timeS = 0;
    int     m_dutProto = 0, m_dutAddr = 0, m_dutBatt = 0;
    bool    m_dutLink = false, m_dutLost = false, m_dutHasTemp = false;
    int     m_dutTemp = 0;
    qint64  m_dutAgeMs = -1;
    int     m_grade = 0;
    QString m_statusText;
};
