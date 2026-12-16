#include "Calibration.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>
#include <QTimer>

#include <cmath>

// ── CalibrationTable ──────────────────────────────────────────────────────────

CalibrationTable::CalibrationTable(DeviceLink *link, int dataType, int readCommand,
                                   int saveCommand, const QString &title, const QString &unit,
                                   double defaultStep, QObject *parent)
    : TableModel(parent)
    , m_link(link)
    , m_dataType(dataType)
    , m_readCommand(readCommand)
    , m_saveCommand(saveCommand)
    , m_title(title)
    , m_unit(unit)
    , m_defaultStep(defaultStep)
    , m_sendTimer(new QTimer(this))
{
    // правки редактора копятся и уходят одной посылкой: колесо и перетаскивание дают много
    // операций подряд, панели нужны только последние значения
    m_sendTimer->setSingleShot(true);
    m_sendTimer->setInterval(120);
    connect(m_sendTimer, &QTimer::timeout, this, &CalibrationTable::sendPending);

    setAxis(QString(), 0, 5);
    // значения сменились (чтение, правка) - величина в рабочей точке тоже
    connect(this, &TableModel::dataChanged, this, &CalibrationTable::liveChanged);
}

QVector<double> CalibrationTable::axis() const
{
    QVector<double> x(m_points);
    for (int i = 0; i < m_points; ++i)
        x[i] = m_xMin + (m_xMax - m_xMin) * i / double(m_points - 1);
    return x;
}

void CalibrationTable::setAxis(const QString &xTitle, double xMin, double xMax)
{
    if (xTitle == m_xTitle && xMin == m_xMin && xMax == m_xMax && nx() == m_points)
        return;
    m_xTitle = xTitle;
    m_xMin = xMin;
    m_xMax = xMax;

    Layout l;
    l.title = m_title;
    l.unit = m_unit;
    l.xTitle = xTitle;
    l.isMap = false;
    l.nx = m_points;
    l.valueMin = 0;
    l.valueMax = 3000;      // в протоколе целые ×10
    setLayout(l);
    if (m_values.size() == m_points) {
        setData(axis(), {}, m_values);
        setStep(m_defaultStep);
    }
    updateCursor();
    emit axisChanged();
}

void CalibrationTable::request()
{
    m_link->sendCommand(m_readCommand);
}

void CalibrationTable::save()
{
    // несохранённая правка ещё в таймере - сначала она, потом запись в EEPROM
    if (m_sendTimer->isActive()) {
        m_sendTimer->stop();
        sendPending();
    }
    m_link->sendCommand(m_saveCommand);
    setResult(tr("Saved in the dash"), true);
}

void CalibrationTable::setFromDevice(const QVariantList &values)
{
    QVector<double> v;
    v.reserve(values.size());
    for (const QVariant &x : values)
        v.append(x.toDouble());
    m_points = qMax(2, int(v.size()));
    m_values = v;

    if (nx() != m_points) {
        // число точек другое - разметка заново
        setAxis(m_xTitle, m_xMin, m_xMax);
    } else {
        const double step = this->step();
        setData(axis(), {}, m_values);
        setStep(step > 0 ? step : m_defaultStep);
        updateCursor();
    }
    setResult(tr("Read from the dash"), true);
}

bool CalibrationTable::commitValues(const QVector<double> &next, const QVector<int> &,
                                    const QString &what)
{
    if (!m_link->connected()) {
        setResult(tr("No connection to the dash"), false);
        return false;
    }
    m_values = next;
    m_pending = next;
    m_pendingWhat = what;
    if (!m_sendTimer->isActive())
        m_sendTimer->start();
    return true;
}

void CalibrationTable::sendPending()
{
    if (m_pending.isEmpty())
        return;
    // в протоколе - целые ×10
    QJsonArray buffer;
    for (double v : std::as_const(m_pending))
        buffer.append(qRound(v * 10.0));
    m_link->sendData(m_dataType, buffer);
    m_pending.clear();
    setResult(tr("%1 - sent to the dash (not saved yet)").arg(m_pendingWhat), true);
}

void CalibrationTable::setLiveX(double x)
{
    if (x == m_liveX)
        return;
    m_liveX = x;
    updateCursor();
    emit liveChanged();
}

void CalibrationTable::setLiveUnit(const QString &u)
{
    if (u == m_liveUnit)
        return;
    m_liveUnit = u;
    updateCursor();
    emit liveChanged();
}

void CalibrationTable::updateCursor()
{
    if (m_liveX < 0 || !loaded()) {
        setCursorValues(NAN, NAN, QString());
        return;
    }
    setCursorValues(m_liveX, NAN, tr("Sensor now: %1 %2 → %3 %4")
                                      .arg(m_liveX, 0, 'f', 2).arg(m_liveUnit)
                                      .arg(valueAt(m_liveX), 0, 'f', 1).arg(m_unit));
}

double CalibrationTable::valueAt(double x) const
{
    const int n = m_values.size();
    if (n == 0)
        return 0;
    if (n == 1 || m_xMax <= m_xMin)
        return m_values.first();
    const double pos = (x - m_xMin) / (m_xMax - m_xMin) * (n - 1);
    if (pos <= 0)
        return m_values.first();
    if (pos >= n - 1)
        return m_values.last();
    const int i = int(pos);
    const double t = pos - i;
    return m_values[i] + (m_values[i + 1] - m_values[i]) * t;
}

// ── Calibration ───────────────────────────────────────────────────────────────

Calibration::Calibration(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_fuel(new CalibrationTable(link, Protocol::DataFuelTable,
                                  Protocol::CmdFuelTableRead, Protocol::CmdFuelTableSave,
                                  tr("Fuel level"), tr("l"), 1.0, this))
    , m_oil(new CalibrationTable(link, Protocol::DataOilTable,
                                 Protocol::CmdOilTableRead, Protocol::CmdOilTableSave,
                                 tr("Oil level"), tr("l"), 0.1, this))
{
}

Calibration *Calibration::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->calibration());
}

void Calibration::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("data"))
        return;

    const int dataType = p.value(QStringLiteral("data_type")).toInt();
    CalibrationTable *table = dataType == m_fuel->dataType() ? m_fuel
                            : dataType == m_oil->dataType()  ? m_oil
                            : nullptr;
    if (!table)
        return;

    QVariantList values;
    const QJsonArray buffer = p.value(QStringLiteral("data_buffer")).toArray();
    values.reserve(buffer.size());
    for (const QJsonValue &v : buffer)
        values.append(v.toDouble() / 10.0);   // панель шлёт ×10
    table->setFromDevice(values);
}

void Calibration::runningChanged(bool running)
{
    if (running) {
        m_fuel->request();
        m_oil->request();
    }
}
