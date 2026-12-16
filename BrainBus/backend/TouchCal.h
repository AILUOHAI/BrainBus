#pragma once

#include "LinkService.h"

class QTimer;

// Калибровка сенсора экрана панели «по краям» (прошивка: touch_cal.c, команды 68..72).
//   start()   - 68: панель перестаёт передавать касания в экран и запоминает крайние
//               сырые значения; пользователь проводит пальцем по всем четырём краям;
//   опрос     - 69 (5 раз в секунду во время калибровки, раз в секунду без неё);
//               заодно сообщает панели, что приложение на связи (иначе через 20 с
//               панель сама выходит из калибровки);
//   apply()   - 70: применить найденные края и записать в EEPROM;
//   cancel()  - 71; resetDefault() - 72 (со второго нажатия).
// Ответ {"type":"touch_cal"}.
//
// Картинка экрана в приложении - как видит водитель (1280 x 480, альбомная):
// по горизонтали - родная координата y TouchGFX (сырой X контроллера),
// по вертикали - 479 - родная x (сырой Y). Положения 0..1 считаются по действующей
// калибровке - до калибровки они немного «не достают» до краёв, это и исправляется.
class TouchCal : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool    valid       READ valid       NOTIFY valuesChanged)   // ответ уже был
    Q_PROPERTY(bool    calibrating READ calibrating NOTIFY valuesChanged)
    Q_PROPERTY(bool    custom      READ custom      NOTIFY valuesChanged)   // своя калибровка
    Q_PROPERTY(int     samples     READ samples     NOTIFY valuesChanged)
    Q_PROPERTY(QString calText     READ calText     NOTIFY valuesChanged)

    // Палец сейчас (0..1 по картинке), виден ли
    Q_PROPERTY(bool    touchVisible READ touchVisible NOTIFY valuesChanged)
    Q_PROPERTY(double  touchX       READ touchX       NOTIFY valuesChanged)
    Q_PROPERTY(double  touchY       READ touchY       NOTIFY valuesChanged)

    // Пройденная пальцем область за калибровку (0..1 по картинке)
    Q_PROPERTY(bool    hasArea     READ hasArea     NOTIFY valuesChanged)
    Q_PROPERTY(double  areaLeft    READ areaLeft    NOTIFY valuesChanged)
    Q_PROPERTY(double  areaRight   READ areaRight   NOTIFY valuesChanged)
    Q_PROPERTY(double  areaTop     READ areaTop     NOTIFY valuesChanged)
    Q_PROPERTY(double  areaBottom  READ areaBottom  NOTIFY valuesChanged)
    // Края пройдены (палец дошёл близко к краю)
    Q_PROPERTY(bool    edgeLeft    READ edgeLeft    NOTIFY valuesChanged)
    Q_PROPERTY(bool    edgeRight   READ edgeRight   NOTIFY valuesChanged)
    Q_PROPERTY(bool    edgeTop     READ edgeTop     NOTIFY valuesChanged)
    Q_PROPERTY(bool    edgeBottom  READ edgeBottom  NOTIFY valuesChanged)
    Q_PROPERTY(bool    allEdges    READ allEdges    NOTIFY valuesChanged)

    Q_PROPERTY(bool    resetArmed  READ resetArmed  NOTIFY resetArmedChanged)
    Q_PROPERTY(bool    lastOk      READ lastOk      NOTIFY statusChanged)
    Q_PROPERTY(QString statusText  READ statusText  NOTIFY statusChanged)

public:
    explicit TouchCal(DeviceLink *link, QObject *parent = nullptr);

    static TouchCal *create(QQmlEngine *, QJSEngine *);

    bool    valid() const       { return m_valid; }
    bool    calibrating() const { return m_calibrating; }
    bool    custom() const      { return m_custom; }
    int     samples() const     { return m_samples; }
    QString calText() const;

    bool    touchVisible() const { return m_touchVisible; }
    double  touchX() const       { return m_touchX; }
    double  touchY() const       { return m_touchY; }

    bool    hasArea() const    { return m_calibrating && m_samples > 0; }
    double  areaLeft() const   { return m_areaLeft; }
    double  areaRight() const  { return m_areaRight; }
    double  areaTop() const    { return m_areaTop; }
    double  areaBottom() const { return m_areaBottom; }
    bool    edgeLeft() const   { return hasArea() && m_areaLeft <= kEdge; }
    bool    edgeRight() const  { return hasArea() && m_areaRight >= 1.0 - kEdge; }
    bool    edgeTop() const    { return hasArea() && m_areaTop <= kEdge; }
    bool    edgeBottom() const { return hasArea() && m_areaBottom >= 1.0 - kEdge; }
    bool    allEdges() const   { return edgeLeft() && edgeRight() && edgeTop() && edgeBottom(); }

    bool    resetArmed() const { return m_resetArmed; }
    bool    lastOk() const     { return m_lastOk; }
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE void request();
    Q_INVOKABLE void start();
    Q_INVOKABLE void apply();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void resetPressed();   // сброс - со второго нажатия

signals:
    void valuesChanged();
    void statusChanged();
    void resetArmedChanged();

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;

private:
    // Край считается пройденным, если палец дошёл до него ближе 8 % картинки
    static constexpr double kEdge = 0.08;

    bool requireConnection();
    void setStatus(const QString &text, bool ok);
    void setResetArmed(bool armed);
    void updatePollRate();
    // сырые X (длинная ось), Y (короткая) -> 0..1 по картинке
    double picX(double rawX) const;
    double picY(double rawY) const;

    bool    m_valid = false;
    bool    m_calibrating = false;
    bool    m_custom = false;
    int     m_samples = 0;
    int     m_cal[4] = { 0, 2000, 2000, 0 };
    bool    m_touchVisible = false;
    double  m_touchX = 0.5;
    double  m_touchY = 0.5;
    double  m_areaLeft = 0.0;
    double  m_areaRight = 0.0;
    double  m_areaTop = 0.0;
    double  m_areaBottom = 0.0;
    bool    m_resetArmed = false;
    bool    m_lastOk = true;
    QString m_statusText;
    QTimer *m_pollTimer = nullptr;
};
