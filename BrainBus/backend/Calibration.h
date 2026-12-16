#pragma once

#include "LinkService.h"
#include "TableModel.h"

#include <QVariantList>

class QTimer;

// Одна таблица тарировки датчика панели (кривая 16 точек: сырой сигнал -> величина, например
// напряжение датчика -> литры). Модель редактора таблиц BrainBus.Tables (TableModel): выделение,
// интерполяция, сглаживание, ± - в модели, источник данных - панель.
//   Чтение: request() -> панель шлёт таблицу (data, значения ×10) -> setFromDevice().
//   Правка (любая операция редактора) - сразу в панель (RAM, data ×10), не чаще раза в 120 мс:
//   промежуточные значения не пишутся, уходят последние. save() - записать в EEPROM панели.
//   Ось X - равномерная от axisMin до axisMax, подпись axisTitle (у панели в таблице только значения).
//   Рабочая точка - текущий сырой сигнал датчика: liveX (< 0 - нет), liveUnit - его единицы.
//   valueAt(x) - величина по таблице (как считает панель: прямая между точками).
//
//   QML: Calibration.fuel / Calibration.oil -> CurveTableEditor { model: Calibration.fuel }
class CalibrationTable : public TableModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Use Calibration.fuel / Calibration.oil")

    Q_PROPERTY(QString axisTitle READ axisTitle WRITE setAxisTitle NOTIFY axisChanged)
    Q_PROPERTY(double  axisMin   READ axisMin   WRITE setAxisMin   NOTIFY axisChanged)
    Q_PROPERTY(double  axisMax   READ axisMax   WRITE setAxisMax   NOTIFY axisChanged)
    Q_PROPERTY(double  liveX     READ liveX     WRITE setLiveX     NOTIFY liveChanged)
    Q_PROPERTY(QString liveUnit  READ liveUnit  WRITE setLiveUnit  NOTIFY liveChanged)
    Q_PROPERTY(double  liveValue READ liveValue NOTIFY liveChanged)   // величина по таблице в рабочей точке

public:
    CalibrationTable(DeviceLink *link, int dataType, int readCommand, int saveCommand,
                     const QString &title, const QString &unit, double defaultStep,
                     QObject *parent);

    Q_INVOKABLE void request();                          // прочитать из панели
    Q_INVOKABLE void save();                             // записать в EEPROM панели
    Q_INVOKABLE double valueAt(double x) const;

    QString axisTitle() const { return m_xTitle; }
    double  axisMin() const   { return m_xMin; }
    double  axisMax() const   { return m_xMax; }
    void setAxisTitle(const QString &t) { setAxis(t, m_xMin, m_xMax); }
    void setAxisMin(double v)           { setAxis(m_xTitle, v, m_xMax); }
    void setAxisMax(double v)           { setAxis(m_xTitle, m_xMin, v); }

    double  liveX() const     { return m_liveX; }
    QString liveUnit() const  { return m_liveUnit; }
    double  liveValue() const { return m_liveX >= 0 ? valueAt(m_liveX) : 0; }
    void setLiveX(double x);
    void setLiveUnit(const QString &u);

    int dataType() const { return m_dataType; }
    void setFromDevice(const QVariantList &values);

signals:
    void axisChanged();
    void liveChanged();

protected:
    bool commitValues(const QVector<double> &next, const QVector<int> &changed,
                      const QString &what) override;

private:
    void setAxis(const QString &xTitle, double xMin, double xMax);
    void updateCursor();
    void sendPending();
    QVector<double> axis() const;

    DeviceLink *m_link;
    int         m_dataType;
    int         m_readCommand;
    int         m_saveCommand;
    QString     m_title;
    QString     m_unit;
    QString     m_xTitle;
    double      m_xMin = 0;
    double      m_xMax = 5;
    double      m_defaultStep;
    int         m_points = 16;
    double      m_liveX = -1;
    QString     m_liveUnit;
    QVector<double> m_values;      // последние значения (прочитанные или изменённые)
    QVector<double> m_pending;     // ждут отправки в панель
    QString     m_pendingWhat;
    QTimer     *m_sendTimer;
};

// Таблицы тарировки панели: уровень топлива и уровень масла.
class Calibration : public LinkService
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(CalibrationTable *fuel READ fuel CONSTANT)
    Q_PROPERTY(CalibrationTable *oil  READ oil  CONSTANT)

public:
    explicit Calibration(DeviceLink *link, QObject *parent = nullptr);

    static Calibration *create(QQmlEngine *, QJSEngine *);

    CalibrationTable *fuel() const { return m_fuel; }
    CalibrationTable *oil() const  { return m_oil; }

protected:
    void handleMessage(const QString &type, const QJsonObject &payload) override;
    void runningChanged(bool running) override;   // вкладка открыта и есть связь - прочитать таблицы

private:
    CalibrationTable *m_fuel;
    CalibrationTable *m_oil;
};
