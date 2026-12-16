#include "IoConfig.h"

#include "Backend.h"
#include "DeviceLink.h"
#include "Protocol.h"

#include <QJsonArray>

namespace {
const char *kOutputKeys[] = { "ctrl", "imin", "imax", "delay", "trim", "load", "err" };
const char *kInputKeys[]  = { "func", "mode", "level", "ind" };
constexpr int kFuncStartStop = 3;
}

IoConfig::IoConfig(DeviceLink *link, QObject *parent)
    : SettingsBlock(link, parent)
    , m_draft(defaults())
{
    setStatusText(tr("Settings not read yet."), false);
}

void IoConfig::runningChanged(bool running)
{
    if (running)
        request();
}

// ── Структура настроек ────────────────────────────────────────────────────────

QVariantMap IoConfig::defaults()
{
    const QVariantMap input{ { "func", 0 }, { "mode", 0 }, { "level", 0 }, { "ind", 0 } };
    return QVariantMap{
        { "dim", 30 },
        { "in",  QVariantList{ input, input } },
        { "out", QVariantMap{ { "ctrl", 0 }, { "imin", 5 }, { "imax", 150 }, { "delay", 300 },
                              { "trim", 100 }, { "load", 0 }, { "err", 3 } } },
        { "ss",  QVariantMap{ { "id", 0x700 }, { "dlc", 1 },
                              { "data", QVariantList{ 1, 0, 0, 0, 0, 0, 0, 0 } } } },
    };
}

// Все числа - int (из JSON приходят double), недостающее - по умолчанию:
// так черновик и применённое сравниваются один к одному
QVariantMap IoConfig::normalized(const QVariantMap &config)
{
    const QVariantMap def = defaults();
    QVariantMap result;

    result["dim"] = config.value("dim", def["dim"]).toInt();

    QVariantList inputs;
    const QVariantList srcIn = config.value("in").toList();
    for (int i = 0; i < 2; ++i) {
        const QVariantMap src = i < srcIn.size() ? srcIn.at(i).toMap() : QVariantMap();
        QVariantMap input;
        for (const char *key : kInputKeys)
            input[key] = src.value(key, 0).toInt();
        inputs.append(input);
    }
    result["in"] = inputs;

    const QVariantMap srcOut = config.value("out").toMap();
    const QVariantMap defOut = def["out"].toMap();
    QVariantMap out;
    for (const char *key : kOutputKeys)
        out[key] = srcOut.value(key, defOut.value(key)).toInt();
    result["out"] = out;

    const QVariantMap srcSs = config.value("ss").toMap();
    const QVariantList srcData = srcSs.value("data").toList();
    if (srcData.size() < 8) {
        result["ss"] = def["ss"];     // старая прошивка без старт/стоп
    } else {
        QVariantList data;
        for (int i = 0; i < 8; ++i)
            data.append(srcData.at(i).toInt());
        result["ss"] = QVariantMap{ { "id", srcSs.value("id").toInt() },
                                    { "dlc", srcSs.value("dlc").toInt() },
                                    { "data", data } };
    }
    return result;
}

void IoConfig::setDraft(const QVariantMap &draft)
{
    if (draft == m_draft)
        return;
    m_draft = draft;
    emit draftChanged();
}

bool IoConfig::dirty() const
{
    return valid() && m_draft != normalized(m_config);
}

// ── Черновик: чтение ──────────────────────────────────────────────────────────

int IoConfig::outputValue(const QString &key) const
{
    return m_draft.value("out").toMap().value(key).toInt();
}

double IoConfig::minCurrent() const { return outputValue("imin") / 10.0; }
double IoConfig::maxCurrent() const { return outputValue("imax") / 10.0; }

bool IoConfig::anyStartStop() const
{
    for (const QVariant &input : m_draft.value("in").toList())
        if (input.toMap().value("func").toInt() == kFuncStartStop)
            return true;
    return false;
}

QString IoConfig::ssIdText() const
{
    const int id = m_draft.value("ss").toMap().value("id").toInt();
    return QStringLiteral("0x%1").arg(id, 3, 16, QLatin1Char('0')).toUpper().replace("0X", "0x");
}

QString IoConfig::ssDataText() const
{
    const QVariantMap ss = m_draft.value("ss").toMap();
    const QVariantList data = ss.value("data").toList();
    const int dlc = qBound(0, ss.value("dlc").toInt(), int(data.size()));
    QStringList bytes;
    for (int i = 0; i < dlc; ++i)
        bytes.append(QStringLiteral("%1").arg(data.at(i).toInt() & 0xFF, 2, 16, QLatin1Char('0')).toUpper());
    return bytes.join(QLatin1Char(' '));
}

QVariantList IoConfig::loadOptions() const
{
    const QStringList names = { tr("Load"), tr("Headlight"), tr("Light"), tr("Fan"), tr("Pump"), tr("Starter") };
    QVariantList list;
    for (int i = 0; i < names.size(); ++i)
        list.append(QVariantMap{ { "text", names.at(i) }, { "value", i } });
    return list;
}

QString IoConfig::faultText() const
{
    switch (m_outFault) {
    case 0:  return tr("None");
    case 1:  return tr("Open load");
    case 2:  return tr("Short / switch overheat");
    default: return tr("Overcurrent");
    }
}

// ── Черновик: изменение ───────────────────────────────────────────────────────

void IoConfig::setInput(int index, const QString &key, int value)
{
    QVariantMap draft = m_draft;
    QVariantList inputs = draft.value("in").toList();
    if (index < 0 || index >= inputs.size())
        return;
    QVariantMap input = inputs.at(index).toMap();
    input[key] = value;
    inputs[index] = input;
    draft["in"] = inputs;
    setDraft(draft);
}

void IoConfig::setOutput(const QString &key, int value)
{
    QVariantMap draft = m_draft;
    QVariantMap out = draft.value("out").toMap();
    out[key] = value;
    draft["out"] = out;
    setDraft(draft);
}

void IoConfig::setOutputCurrent(const QString &key, double amps)
{
    setOutput(key, qRound(amps * 10.0));     // в панели - А*10
}

void IoConfig::setErrorFlag(int bit, bool on)
{
    const int err = outputValue("err");
    setOutput("err", on ? (err | (1 << bit)) : (err & ~(1 << bit)));
}

void IoConfig::setDim(int percent)
{
    QVariantMap draft = m_draft;
    draft["dim"] = percent;
    setDraft(draft);
}

void IoConfig::setStartStopIdText(const QString &text)
{
    QString t = text.trimmed();
    if (t.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
        t = t.mid(2);
    bool ok = false;
    const int id = t.toInt(&ok, 16);
    if (!ok || id < 0 || id > 0x7FF)
        return;

    QVariantMap draft = m_draft;
    QVariantMap ss = draft.value("ss").toMap();
    ss["id"] = id;
    draft["ss"] = ss;
    setDraft(draft);
}

void IoConfig::setStartStopDataText(const QString &text)
{
    const QStringList parts = text.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() > 8)
        return;

    QVariantList data{ 0, 0, 0, 0, 0, 0, 0, 0 };
    for (int i = 0; i < parts.size(); ++i) {
        bool ok = false;
        const int b = parts.at(i).toInt(&ok, 16);
        if (!ok || b < 0 || b > 255)
            return;
        data[i] = b;
    }

    QVariantMap draft = m_draft;
    QVariantMap ss = draft.value("ss").toMap();
    ss["dlc"] = int(parts.size());
    ss["data"] = data;
    draft["ss"] = ss;
    setDraft(draft);
}

void IoConfig::send()
{
    // Ключи протокола (io_control.h): вход N - N*10 + (func, mode, level, ind),
    // выход 30..36, приглушение 40, кадр старт/стоп 50 id, 51 dlc, 52..59 байты
    QVariantList pairs;
    const QVariantList inputs = m_draft.value("in").toList();
    for (int i = 0; i < inputs.size(); ++i) {
        const QVariantMap input = inputs.at(i).toMap();
        const int base = (i + 1) * 10;
        for (int k = 0; k < 4; ++k)
            pairs << base + k << input.value(kInputKeys[k]).toInt();
    }
    for (int k = 0; k < 7; ++k)
        pairs << 30 + k << outputValue(kOutputKeys[k]);
    pairs << 40 << m_draft.value("dim").toInt();

    const QVariantMap ss = m_draft.value("ss").toMap();
    pairs << 50 << ss.value("id").toInt() << 51 << ss.value("dlc").toInt();
    const QVariantList data = ss.value("data").toList();
    for (int b = 0; b < 8; ++b)
        pairs << 52 + b << (b < data.size() ? data.at(b).toInt() : 0);

    apply(pairs);
}

IoConfig *IoConfig::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->ioConfig());
}

void IoConfig::request()
{
    link()->sendCommand(Protocol::CmdIoRead);
}

void IoConfig::apply(const QVariantList &pairs)
{
    if (!requireConnection())
        return;

    // В одной команде не больше 8 параметров - отправляем по 4 пары
    QJsonArray params;
    for (int i = 0; i + 1 < pairs.size(); i += 2) {
        params.append(pairs.at(i).toInt());
        params.append(pairs.at(i + 1).toInt());
        if (params.size() == Protocol::MaxCommandParams) {
            link()->sendCommand(Protocol::CmdIoApply, params);
            params = QJsonArray();
        }
    }
    if (!params.isEmpty())
        link()->sendCommand(Protocol::CmdIoApply, params);
}

void IoConfig::save()
{
    if (requireConnection())
        link()->sendCommand(Protocol::CmdIoSave);
}

void IoConfig::resetFault()
{
    link()->sendCommand(Protocol::CmdIoResetFault);
}

void IoConfig::handleMessage(const QString &type, const QJsonObject &p)
{
    if (type == QLatin1String("update")) {
        handleLive(p);
        return;
    }
    if (type != QLatin1String("io_config"))
        return;

    QVariantMap cfg;
    cfg.insert(QStringLiteral("dim"), p.value(QStringLiteral("dim")).toInt(30));
    cfg.insert(QStringLiteral("in"),  p.value(QStringLiteral("in")).toArray().toVariantList());
    cfg.insert(QStringLiteral("out"), p.value(QStringLiteral("out")).toObject().toVariantMap());
    cfg.insert(QStringLiteral("ss"),  p.value(QStringLiteral("ss")).toObject().toVariantMap());
    m_config = cfg;

    applyReply(p);
    // После ответа панели на экране - то, что реально применено
    m_draft = normalized(m_config);
    emit configChanged();
    emit draftChanged();
}

void IoConfig::handleLive(const QJsonObject &p)
{
    if (!p.contains(QStringLiteral("in1")))
        return;     // старая прошивка без входов/выхода

    const bool   in1      = p.value(QStringLiteral("in1")).toInt() != 0;
    const bool   in2      = p.value(QStringLiteral("in2")).toInt() != 0;
    const bool   outOn    = p.value(QStringLiteral("outOn")).toInt() != 0;
    const int    outFault = p.value(QStringLiteral("outFault")).toInt();
    const double current  = p.value(QStringLiteral("outCur")).toDouble() / 100.0;   // А*100
    const int    ssCount  = p.value(QStringLiteral("ssCnt")).toInt();

    if (in1 == m_in1 && in2 == m_in2 && outOn == m_outOn && outFault == m_outFault
        && qFuzzyCompare(current + 1.0, m_outCurrent + 1.0) && ssCount == m_ssCount)
        return;

    m_in1 = in1;
    m_in2 = in2;
    m_outOn = outOn;
    m_outFault = outFault;
    m_outCurrent = current;
    m_ssCount = ssCount;
    emit liveChanged();
}
