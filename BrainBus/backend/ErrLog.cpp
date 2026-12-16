#include "ErrLog.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>
#include <QTimer>

namespace {
constexpr int kPollIntervalMs = 5000;
}

ErrLog::ErrLog(DeviceLink *link, QObject *parent)
    : LinkService(link, parent)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &ErrLog::refresh);
}

ErrLog *ErrLog::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->errLog());
}

void ErrLog::runningChanged(bool running)
{
    if (running) {
        refresh();
        m_pollTimer->start();
    } else {
        m_pollTimer->stop();
        m_loading = false;
        emit changed();
    }
}

int ErrLog::activeCount() const
{
    int n = 0;
    for (const QVariant &v : m_items)
        n += v.toMap().value(QStringLiteral("active")).toBool() ? 1 : 0;
    return n;
}

void ErrLog::requestPage(int start)
{
    link()->sendCommand(Protocol::CmdErrLogRead, QJsonArray{ start });
}

void ErrLog::refresh()
{
    if (!isConnected())
        return;
    m_reading.clear();
    m_loading = true;
    emit changed();
    requestPage(0);
}

void ErrLog::clear()
{
    if (!isConnected()) {
        m_statusText = tr("No connection to the dash.");
        emit changed();
        return;
    }
    link()->sendCommand(Protocol::CmdErrLogClear);
    // панель очистит на следующем шаге (200 мс) - перечитать чуть позже
    QTimer::singleShot(600, this, &ErrLog::refresh);
}

void ErrLog::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type != QLatin1String("err_log"))
        return;

    m_available = true;
    const QString status = p.value(QStringLiteral("status")).toString();
    if (status == QLatin1String("cleared")) {
        m_statusText = tr("Error log cleared.");
        emit changed();
        return;   // ответ ещё со старыми записями - дочитаем после refresh
    }

    const int total = p.value(QStringLiteral("total")).toInt();
    const int start = p.value(QStringLiteral("start")).toInt();
    if (start == 0)
        m_reading.clear();
    else if (start != m_reading.size())
        return;   // чужая / устаревшая страница

    const QJsonArray arr = p.value(QStringLiteral("items")).toArray();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        m_reading.append(QVariantMap{
            { QStringLiteral("src"),    o.value(QStringLiteral("src")).toInt() },
            { QStringLiteral("code"),   o.value(QStringLiteral("code")).toString() },
            { QStringLiteral("text"),   o.value(QStringLiteral("text")).toString() },
            { QStringLiteral("count"),  o.value(QStringLiteral("n")).toInt() },
            { QStringLiteral("first"),  o.value(QStringLiteral("first")).toDouble() },
            { QStringLiteral("last"),   o.value(QStringLiteral("last")).toDouble() },
            { QStringLiteral("active"), o.value(QStringLiteral("on")).toInt() != 0 },
        });
    }

    if (!arr.isEmpty() && m_reading.size() < total) {
        requestPage(m_reading.size());
        return;
    }
    m_items = m_reading;
    m_loading = false;
    emit changed();
}
