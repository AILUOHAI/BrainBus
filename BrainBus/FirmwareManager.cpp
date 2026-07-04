/*

#include "FirmwareManager.h"
#include <QDebug>
#include <QUrl>

static constexpr quint32 OTA_MAGIC = 0x4F544150u; // 'OTAP'

FirmwareManager::FirmwareManager(QObject *parent)
    : QObject(parent)
{
    // XCP сокет (/xcp)
    m_socket  = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    // JSON сокет (/ws)
    m_wsSocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);

    m_timeout = new QTimer(this);
    m_timeout->setSingleShot(true);

    // /xcp
    connect(m_socket,  &QWebSocket::connected,
            this,      &FirmwareManager::onConnected);
    connect(m_socket,  &QWebSocket::binaryMessageReceived,
            this,      &FirmwareManager::onBinaryMessageReceived);
    connect(m_socket,  &QWebSocket::errorOccurred,
            this,      &FirmwareManager::onSocketError);

    // /ws
    connect(m_wsSocket, &QWebSocket::connected,
            this,       &FirmwareManager::onWsConnected);
    connect(m_wsSocket, &QWebSocket::textMessageReceived,
            this,       &FirmwareManager::onWsTextMessageReceived);
    connect(m_wsSocket, &QWebSocket::errorOccurred,
            this,       &FirmwareManager::onWsSocketError);

    // таймаут
    connect(m_timeout, &QTimer::timeout,
            this,      &FirmwareManager::onStepTimeout);
}

void FirmwareManager::setPackagePath(const QString &path)
{
    appendLog("Открываю пакет: " + path);

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        fail("Не могу открыть OTA пакет: " + path);
        return;
    }

    QByteArray all = f.readAll();

    appendLog(QString("Размер файла: %1 байт").arg(all.size()));
    if (all.size() < 12) {
        fail("OTA пакет слишком маленький");
        return;
    }

    const uchar *p = reinterpret_cast<const uchar*>(all.constData());
    auto rd32 = [&](int off)->quint32 {
        return quint32(p[off]) |
               (quint32(p[off+1]) << 8) |
               (quint32(p[off+2]) << 16) |
               (quint32(p[off+3]) << 24);
    };

    quint32 magic     = rd32(0);
    quint32 flash_len = rd32(4);
    quint32 qspi_len  = rd32(8);

    appendLog(QString("MAGIC=0x%1 flash_len=%2 qspi_len=%3")
                  .arg(magic, 8, 16, QChar('0'))
                  .arg(flash_len)
                  .arg(qspi_len));

    if (magic != OTA_MAGIC) {
        fail("Неверный MAGIC в OTA пакете");
        return;
    }

    if (all.size() < 12 + int(flash_len) + int(qspi_len)) {
        fail("OTA пакет повреждён (длины не совпадают)");
        return;
    }

    m_flashData = all.mid(12, int(flash_len));
    m_qspiData  = all.mid(12 + int(flash_len), int(qspi_len));

    appendLog(QString("OTA пакет: flash=%1 KB, qspi=%2 KB")
                  .arg(m_flashData.size() / 1024)
                  .arg(m_qspiData.size() / 1024));

    setStatus("Пакет загружен");
}

void FirmwareManager::startUpdate()
{
    if (m_busy) return;

    if (m_flashData.isEmpty() && m_qspiData.isEmpty()) {
        fail("Нет данных для прошивки (выбери OTA пакет)");
        return;
    }

    m_totalBytes = m_flashData.size() + m_qspiData.size();
    m_doneBytes  = 0;

    m_busy = true;
    emit busyChanged();

    appendLog("Переключение UART в XCP режим через /ws...");
    setStatus("Переключение...");
    m_step = Step::SwitchingToXcp;

    // Открываем JSON WebSocket /ws, скорость НЕ меняем.
    m_step = Step::SendBootloaderCmd;
    m_wsSocket->open(QUrl(QStringLiteral("ws://%1/ws").arg(m_host)));
    m_timeout->start(5000);
}

void FirmwareManager::abort()
{
    m_timeout->stop();
    m_socket->abort();
    m_wsSocket->abort();
    m_step = Step::Idle;

    m_busy = false;
    emit busyChanged();

    appendLog("Отменено пользователем");
    setStatus("Отменено");
}

// ── /xcp события ─────────────────────────────────────────────

void FirmwareManager::onConnected()
{
    m_timeout->stop();
    appendLog("WebSocket /xcp подключён");
    m_step = Step::Connect;
    nextStep();
}

void FirmwareManager::onBinaryMessageReceived(const QByteArray &msg)
{
    if (msg.isEmpty()) return;
    quint8 first = quint8(msg[0]);

    if (first == 0xFF) { // OK
        m_timeout->stop();
        nextStep();
    } else if (first == 0xFE) { // ERR
        quint8 err = msg.size() > 1 ? quint8(msg[1]) : 0;
        fail(QString("XCP ошибка 0x%1 на шаге %2")
                 .arg(err, 2, 16, QChar('0'))
                 .arg(int(m_step)));
    }
}

void FirmwareManager::onSocketError(QAbstractSocket::SocketError)
{
    fail("Socket /xcp: " + m_socket->errorString());
}

void FirmwareManager::onWsConnected()
{
    m_timeout->stop();

    if (m_step == Step::SendBootloaderCmd) {
        appendLog("WebSocket /ws подключён, отправляю команду 35 (переход в загрузчик)...");

        QString cmd = QStringLiteral(
            "{\"type\":\"command\","
            "\"payload\":{\"command_id\":35,"
            "\"params\":[]}}");

        m_wsSocket->sendTextMessage(cmd);
        appendLog("TX: " + cmd);

        // Ждём подтверждения или просто ждём N мс перед xcp_start
        m_step = Step::SwitchingToXcp;
        m_timeout->start(2000);  // ← 2 сек STM32 уходит в загрузчик и поднимается
    }
    else if (m_step == Step::SwitchingToXcp) {
        // Уже подключены для xcp_start (повторное открытие не нужно,
        // но на случай если сокет переоткрывался)
        sendXcpStartCmd();
    }
}

// ── /ws события ─────────────────────────────────────────────

void FirmwareManager::sendXcpStartCmd()
{
    m_timeout->stop();
    appendLog("WebSocket /ws подключён, отправляю xcp_start...");

    QString cmd = QStringLiteral(
        "{\"type\":\"command\","
        "\"payload\":{\"command_id\":255,"
        "\"params\":[\"xcp_start\"],"
        "\"baudrate\":3686400}}");

    m_wsSocket->sendTextMessage(cmd);
    appendLog("TX: " + cmd);

    // Ждём ответ от ESP32 {"type":"mode","payload":{"mode":"xcp","status":"ok"}}
    // Если не придёт за 5 сек — onStepTimeout() выдаст ошибку
    m_step = Step::SwitchingToXcp;
    m_timeout->start(5000);
}

void FirmwareManager::onWsTextMessageReceived(const QString &msg)
{
    appendLog("RX /ws: " + msg);  // видим что именно пришло

    if (m_step == Step::SwitchingToXcp &&
        (msg.contains("\"command_id\":35") || msg.contains("\"status\":\"ok\"")))
    {
        m_timeout->stop();
        appendLog("Команда 35 подтверждена, переключаю в XCP режим...");
        sendXcpStartCmd();
        return;
    }

    if (msg.contains("\"mode\":\"xcp\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();
        appendLog("ESP32 перевёл UART в XCP режим, подключаюсь к /xcp...");

        m_step = Step::Connecting;
        m_socket->open(QUrl(QStringLiteral("ws://%1/xcp").arg(m_host)));
        m_timeout->start(5000);
    }
    else if (msg.contains("\"mode\":\"json\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();
        appendLog("ESP32 вернул UART в JSON режим");

        m_wsSocket->close();

        appendLog("Прошивка завершена");
        setStatus("Готово");
        setProgress(100);

        m_busy = false;
        emit busyChanged();
        emit finished(true);
        m_step = Step::Idle;
    }
    else {
        // Пришло что-то другое — логируем, но не падаем
        appendLog("WARN /ws неожиданный ответ: " + msg);
    }
}

void FirmwareManager::onWsSocketError(QAbstractSocket::SocketError)
{
    fail("Socket /ws: " + m_wsSocket->errorString());
}

// ── Таймаут ─────────────────────────────────────────────────

void FirmwareManager::onStepTimeout()
{

    // Если таймаут случился после отправки cmd 35 — всё равно пробуем xcp_start
    // (STM32 мог уйти в загрузчик, но ESP32 не прислал подтверждения)
    if (m_step == Step::SwitchingToXcp) {
        appendLog("Таймаут ожидания cmd 35, всё равно пробую xcp_start...");
        sendXcpStartCmd();
        return;
    }
    fail(QString("Таймаут на шаге %1").arg(int(m_step)));
}

// ── Машина состояний ────────────────────────────────────────

void FirmwareManager::nextStep()
{
    switch (m_step) {
    case Step::SwitchingToXcp:
        // ждём ответ от /ws, ничего не делаем
        break;

    case Step::Connecting:
        // ждём onConnected() /xcp
        break;

    case Step::Connect:
        appendLog("XCP CONNECT");
        doConnect();
        break;

    case Step::ProgramStart:
        appendLog("PROGRAM_START");
        doProgramStart();
        break;

    case Step::SetMtaFlashErase:
        if (m_flashData.isEmpty()) {
            appendLog("Flash пропущен");
            m_step = Step::SetMtaQspiErase;
            nextStep();
            return;
        }
        appendLog(QString("SET_MTA Flash 0x%1").arg(APP_START_ADDR, 8, 16, QChar('0')));
        m_step = Step::ProgramClearFlash;
        doSetMta(APP_START_ADDR);
        break;

    case Step::ProgramClearFlash:
        appendLog("PROGRAM_CLEAR Flash");
        doProgramClear(APP_START_ADDR, APP_FLASH_SIZE);
        m_step = Step::SetMtaFlashWrite;
        break;

    case Step::SetMtaFlashWrite:
        appendLog(QString("SET_MTA Flash write (%1 KB)").arg(m_flashData.size()/1024));
        m_writeAddr   = APP_START_ADDR;
        m_writeOffset = 0;
        m_step        = Step::ProgramFlash;
        doSetMta(m_writeAddr);
        break;

    case Step::ProgramFlash:
        doProgramChunk();
        break;

    case Step::SetMtaQspiErase:
        if (m_qspiData.isEmpty()) {
            appendLog("QSPI пропущен");
            m_step = Step::ProgramReset;
            nextStep();
            return;
        }
        appendLog(QString("SET_MTA QSPI 0x%1").arg(QSPI_START_ADDR, 8, 16, QChar('0')));
        m_step = Step::ProgramClearQspi;
        doSetMta(QSPI_START_ADDR);
        break;

    case Step::ProgramClearQspi:
        appendLog("PROGRAM_CLEAR QSPI");
        doProgramClear(QSPI_START_ADDR, quint32(m_qspiData.size()));
        m_step = Step::SetMtaQspiWrite;
        break;

    case Step::SetMtaQspiWrite:
        appendLog(QString("SET_MTA QSPI write (%1 KB)").arg(m_qspiData.size()/1024));
        m_writeAddr   = QSPI_START_ADDR;
        m_writeOffset = 0;
        m_step        = Step::ProgramQspi;
        doSetMta(m_writeAddr);
        break;

    case Step::ProgramQspi:
        doProgramChunk();
        break;

    case Step::ProgramReset:
        appendLog("PROGRAM_RESET");
        doProgramReset();
        break;

    case Step::SwitchingToJson: {
        appendLog("Возвращаю UART в JSON режим (xcp_stop)...");

        // Команда xcp_stop, БЕЗ baudrate
        QString cmd = QStringLiteral(
            "{\"type\":\"command\","
            "\"payload\":{\"command_id\":255,\"params\":[\"xcp_stop\"]}}");

        m_wsSocket->sendTextMessage(cmd);
        m_timeout->start(5000);
        break;
    }

    case Step::Disconnect:
        // сюда приходим после PROGRAM_RESET OK — сначала xcp_stop
        m_step = Step::SwitchingToJson;
        nextStep();
        break;

    case Step::Idle:
    default:
        break;
    }
}

// ── XCP builders ────────────────────────────────────────────

void FirmwareManager::doConnect()
{
    QByteArray p;
    p.append(char(0xFF)); // CONNECT
    sendPacket(p);
    m_step = Step::ProgramStart;
    m_timeout->start(3000);
}

void FirmwareManager::doProgramStart()
{
    QByteArray p;
    p.append(char(0xD2)); // PROGRAM_START
    sendPacket(p);
    m_step = Step::SetMtaFlashErase;
    m_timeout->start(3000);
}

void FirmwareManager::doSetMta(quint32 addr)
{
    QByteArray p(6, 0);
    p[0] = char(0xF6); // SET_MTA
    p[1] = 0;          // ext
    p[2] = char( addr        & 0xFF);
    p[3] = char((addr >> 8)  & 0xFF);
    p[4] = char((addr >> 16) & 0xFF);
    p[5] = char((addr >> 24) & 0xFF);

    sendPacket(p);
    m_timeout->start(3000);
}
*/

//void FirmwareManager::doProgramClear(quint32 /*addr*/, quint32 size)


/*
{
    QByteArray p(7, 0);
    p[0] = char(0xD4); // PROGRAM_CLEAR
    p[1] = 0;
    p[2] = 0;
    p[3] = char( size        & 0xFF);
    p[4] = char((size >> 8)  & 0xFF);
    p[5] = char((size >> 16) & 0xFF);
    p[6] = char((size >> 24) & 0xFF);

    sendPacket(p);
    m_timeout->start(37000); // erase долго
}

void FirmwareManager::doProgramChunk()
{
    bool isQspi = (m_step == Step::ProgramQspi);
    const QByteArray &src = isQspi ? m_qspiData : m_flashData;
    int blockSize = isQspi ? int(QSPI_BLOCK_BYTES) : int(FLASH_BLOCK_BYTES);

    if (m_writeOffset >= src.size()) {
        appendLog(isQspi ? "QSPI записан" : "Flash записан");
        m_step = isQspi ? Step::ProgramReset : Step::SetMtaQspiErase;
        nextStep();
        return;
    }

    QByteArray chunk = src.mid(m_writeOffset, blockSize);
    while (chunk.size() < blockSize)
        chunk.append(char(0xFF));

    QByteArray p;
    p.reserve(2 + blockSize);
    p.append(char(0xD0));         // PROGRAM
    p.append(char(blockSize));    // длина блока
    p.append(chunk);

    sendPacket(p);

    m_writeOffset += blockSize;
    m_doneBytes   += blockSize;

    if (m_totalBytes > 0)
        setProgress(m_doneBytes * 100 / m_totalBytes);

    setStatus(QString("%1: %2 / %3 KB")
                  .arg(isQspi ? "QSPI" : "Flash")
                  .arg(m_writeOffset / 1024)
                  .arg(src.size() / 1024));

    m_timeout->start(5000);
}

void FirmwareManager::doProgramReset()
{
    QByteArray p;
    p.append(char(0xCF)); // PROGRAM_RESET
    sendPacket(p);
    m_step = Step::Disconnect;
    m_timeout->start(5000);
}

// ── вспомогательные ─────────────────────────────────────────

void FirmwareManager::sendPacket(const QByteArray &pkt)
{
    qDebug() << "XCP TX:" << pkt.toHex(' ');
    m_socket->sendBinaryMessage(pkt);
}

void FirmwareManager::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusChanged();
}

void FirmwareManager::setProgress(int p)
{
    if (m_progress == p) return;
    m_progress = p;
    emit progressChanged();
}

void FirmwareManager::appendLog(const QString &line)
{
    emit logMessage(line);
}

void FirmwareManager::fail(const QString &reason)
{
    m_timeout->stop();
    appendLog("Ошибка: " + reason);

    m_errorString = reason;
    m_status      = "Ошибка: " + reason;
    m_busy        = false;

    emit errorStringChanged();
    emit statusChanged();
    emit busyChanged();
    emit finished(false);
}

*/

#include "FirmwareManager.h"
#include <QDebug>
#include <QUrl>

static constexpr quint32 OTA_MAGIC = 0x4F544150u; // 'OTAP'

FirmwareManager::FirmwareManager(QObject *parent)
    : QObject(parent)
{
    m_socket   = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_wsSocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_timeout  = new QTimer(this);
    m_timeout->setSingleShot(true);

    connect(m_socket,  &QWebSocket::connected,
            this,      &FirmwareManager::onConnected);
    connect(m_socket,  &QWebSocket::binaryMessageReceived,
            this,      &FirmwareManager::onBinaryMessageReceived);
    connect(m_socket,  &QWebSocket::errorOccurred,
            this,      &FirmwareManager::onSocketError);

    connect(m_wsSocket, &QWebSocket::connected,
            this,       &FirmwareManager::onWsConnected);
    connect(m_wsSocket, &QWebSocket::textMessageReceived,
            this,       &FirmwareManager::onWsTextMessageReceived);
    connect(m_wsSocket, &QWebSocket::errorOccurred,
            this,       &FirmwareManager::onWsSocketError);

    connect(m_timeout, &QTimer::timeout,
            this,      &FirmwareManager::onStepTimeout);
}

// ── Загрузка пакета ──────────────────────────────────────────

void FirmwareManager::setPackagePath(const QString &path)
{
    appendLog("Открываю пакет: " + path);

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        fail("Не могу открыть OTA пакет: " + path);
        return;
    }

    QByteArray all = f.readAll();
    appendLog(QString("Размер файла: %1 байт").arg(all.size()));

    if (all.size() < 12) {
        fail("OTA пакет слишком маленький");
        return;
    }

    const uchar *p = reinterpret_cast<const uchar*>(all.constData());
    auto rd32 = [&](int off) -> quint32 {
        return quint32(p[off])
        | (quint32(p[off+1]) << 8)
            | (quint32(p[off+2]) << 16)
            | (quint32(p[off+3]) << 24);
    };

    quint32 magic     = rd32(0);
    quint32 flash_len = rd32(4);
    quint32 qspi_len  = rd32(8);

    appendLog(QString("MAGIC=0x%1 flash_len=%2 qspi_len=%3")
                  .arg(magic, 8, 16, QChar('0'))
                  .arg(flash_len).arg(qspi_len));

    if (magic != OTA_MAGIC) {
        fail("Неверный MAGIC в OTA пакете");
        return;
    }
    if (all.size() < 12 + int(flash_len) + int(qspi_len)) {
        fail("OTA пакет повреждён (длины не совпадают)");
        return;
    }

    m_flashData = all.mid(12, int(flash_len));
    m_qspiData  = all.mid(12 + int(flash_len), int(qspi_len));

    appendLog(QString("OTA пакет: flash=%1 KB, qspi=%2 KB")
                  .arg(m_flashData.size() / 1024)
                  .arg(m_qspiData.size()  / 1024));

    setStatus("Пакет загружен");
}

// ── Старт обновления ─────────────────────────────────────────

void FirmwareManager::startUpdate()
{
    if (m_busy) return;

    if (m_flashData.isEmpty() && m_qspiData.isEmpty()) {
        fail("Нет данных для прошивки (выбери OTA пакет)");
        return;
    }

    m_totalBytes = m_flashData.size() + m_qspiData.size();
    m_doneBytes  = 0;
    m_busy = true;
    emit busyChanged();

    appendLog("Подключаюсь к /ws для отправки команды перехода в загрузчик...");
    setStatus("Переключение...");

    m_step = Step::SendBootloaderCmd;
    m_wsSocket->open(QUrl(QStringLiteral("ws://%1/ws").arg(m_host)));
    m_timeout->start(5000);
}

// ── Отмена ───────────────────────────────────────────────────

void FirmwareManager::abort()
{
    m_timeout->stop();
    m_socket->abort();
    m_wsSocket->abort();
    m_step = Step::Idle;
    m_busy = false;
    emit busyChanged();
    appendLog("Отменено пользователем");
    setStatus("Отменено");
}

// ── /xcp события ─────────────────────────────────────────────

void FirmwareManager::onConnected()
{
    m_timeout->stop();
    appendLog("WebSocket /xcp подключён");
    m_step = Step::Connect;
    nextStep();
}

void FirmwareManager::onBinaryMessageReceived(const QByteArray &msg)
{
    if (msg.isEmpty()) return;
    quint8 first = quint8(msg[0]);

    if (first == 0xFF) {
        m_timeout->stop();
        nextStep();
    } else if (first == 0xFE) {
        quint8 err = msg.size() > 1 ? quint8(msg[1]) : 0;
        fail(QString("XCP ошибка 0x%1 на шаге %2")
                 .arg(err, 2, 16, QChar('0'))
                 .arg(int(m_step)));
    }
}

void FirmwareManager::onSocketError(QAbstractSocket::SocketError)
{
    fail("Socket /xcp: " + m_socket->errorString());
}

// ── /ws события ──────────────────────────────────────────────

void FirmwareManager::onWsConnected()
{
    m_timeout->stop();

    // Сюда попадаем только один раз — на шаге SendBootloaderCmd
    appendLog("/ws подключён, отправляю команду 35 (переход в загрузчик)...");

    QString cmd = QStringLiteral(
        "{\"payload\":{\"command_id\":35,\"params\":[]},"
        "\"type\":\"command\"}");

    m_wsSocket->sendTextMessage(cmd);
    appendLog("TX: " + cmd);

    // Просто ждём 2 сек — STM32 перезагружается и входит в загрузчик
    m_step = Step::SwitchingToXcp;
    m_timeout->start(2000);
}

void FirmwareManager::sendXcpStartCmd()
{
    m_timeout->stop();
    appendLog("Отправляю xcp_start на ESP32...");

    QString cmd = QStringLiteral(
        "{\"type\":\"command\","
        "\"payload\":{\"command_id\":255,"
        "\"params\":[\"xcp_start\"],"
        "\"baudrate\":3686400}}");

    m_wsSocket->sendTextMessage(cmd);
    appendLog("TX: " + cmd);

    // Ждём "mode":"xcp","status":"ok" от ESP32
    m_step = Step::WaitingForXcpMode;
    m_timeout->start(5000);
}

void FirmwareManager::onWsTextMessageReceived(const QString &msg)
{
    appendLog("RX /ws: " + msg);

    if (msg.contains("\"mode\":\"xcp\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();
        appendLog("ESP32 перевёл UART в XCP режим, подключаюсь к /xcp...");
        m_step = Step::Connecting;
        m_socket->open(QUrl(QStringLiteral("ws://%1/xcp").arg(m_host)));
        m_timeout->start(5000);
        return;
    }

    if (msg.contains("\"mode\":\"json\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();
        appendLog("ESP32 вернул UART в JSON режим");
        m_wsSocket->close();
        appendLog("Прошивка завершена");
        setStatus("Готово");
        setProgress(100);
        m_busy = false;
        emit busyChanged();
        emit finished(true);
        m_step = Step::Idle;
        return;
    }

    // Всё остальное просто логируем, не падаем
    appendLog("WARN /ws: " + msg);
}

void FirmwareManager::onWsSocketError(QAbstractSocket::SocketError)
{
    fail("Socket /ws: " + m_wsSocket->errorString());
}

// ── Таймаут ──────────────────────────────────────────────────

void FirmwareManager::onStepTimeout()
{
    // Штатный таймаут после cmd 35 — пауза истекла, двигаемся дальше
    if (m_step == Step::SwitchingToXcp) {
        appendLog("Пауза 2 сек истекла, переключаю ESP32 в XCP режим...");
        sendXcpStartCmd();
        return;
    }

    // Всё остальное — ошибка
    fail(QString("Таймаут на шаге %1").arg(int(m_step)));
}

// ── Машина состояний ─────────────────────────────────────────

void FirmwareManager::nextStep()
{
    switch (m_step) {

    case Step::SendBootloaderCmd:
    case Step::SwitchingToXcp:
    case Step::WaitingForXcpMode:
    case Step::Connecting:
        // ждём асинхронных событий, ничего не делаем
        break;

    case Step::Connect:
        appendLog("XCP CONNECT");
        doConnect();
        break;

    case Step::ProgramStart:
        appendLog("PROGRAM_START");
        doProgramStart();
        break;

    case Step::SetMtaFlashErase:
        if (m_flashData.isEmpty()) {
            appendLog("Flash пропущен");
            m_step = Step::SetMtaQspiErase;
            nextStep();
            return;
        }
        appendLog(QString("SET_MTA Flash 0x%1").arg(APP_START_ADDR, 8, 16, QChar('0')));
        m_step = Step::ProgramClearFlash;
        doSetMta(APP_START_ADDR);
        break;

    case Step::ProgramClearFlash:
        appendLog("PROGRAM_CLEAR Flash");
        doProgramClear(APP_START_ADDR, APP_FLASH_SIZE);
        m_step = Step::SetMtaFlashWrite;
        break;

    case Step::SetMtaFlashWrite:
        appendLog(QString("SET_MTA Flash write (%1 KB)").arg(m_flashData.size() / 1024));
        m_writeAddr   = APP_START_ADDR;
        m_writeOffset = 0;
        m_step        = Step::ProgramFlash;
        doSetMta(m_writeAddr);
        break;

    case Step::ProgramFlash:
        doProgramChunk();
        break;

    case Step::SetMtaQspiErase:
        if (m_qspiData.isEmpty()) {
            appendLog("QSPI пропущен");
            m_step = Step::ProgramReset;
            nextStep();
            return;
        }
        appendLog(QString("SET_MTA QSPI 0x%1").arg(QSPI_START_ADDR, 8, 16, QChar('0')));
        m_step = Step::ProgramClearQspi;
        doSetMta(QSPI_START_ADDR);
        break;

    case Step::ProgramClearQspi:
        appendLog("PROGRAM_CLEAR QSPI");
        doProgramClear(QSPI_START_ADDR, quint32(m_qspiData.size()));
        m_step = Step::SetMtaQspiWrite;
        break;

    case Step::SetMtaQspiWrite:
        appendLog(QString("SET_MTA QSPI write (%1 KB)").arg(m_qspiData.size() / 1024));
        m_writeAddr   = QSPI_START_ADDR;
        m_writeOffset = 0;
        m_step        = Step::ProgramQspi;
        doSetMta(m_writeAddr);
        break;

    case Step::ProgramQspi:
        doProgramChunk();
        break;

    case Step::ProgramReset:
        appendLog("PROGRAM_RESET");
        doProgramReset();
        break;

    case Step::SwitchingToJson: {
        appendLog("Возвращаю UART в JSON режим (xcp_stop)...");
        QString cmd = QStringLiteral(
            "{\"type\":\"command\","
            "\"payload\":{\"command_id\":255,\"params\":[\"xcp_stop\"]}}");
        m_wsSocket->sendTextMessage(cmd);
        appendLog("TX: " + cmd);
        m_timeout->start(5000);
        break;
    }

    case Step::Disconnect:
        m_step = Step::SwitchingToJson;
        nextStep();
        break;

    case Step::Idle:
    default:
        break;
    }
}

// ── XCP команды ──────────────────────────────────────────────

void FirmwareManager::doConnect()
{
    QByteArray p;
    p.append(char(0xFF));
    sendPacket(p);
    m_step = Step::ProgramStart;
    m_timeout->start(3000);
}

void FirmwareManager::doProgramStart()
{
    QByteArray p;
    p.append(char(0xD2));
    sendPacket(p);
    m_step = Step::SetMtaFlashErase;
    m_timeout->start(3000);
}

void FirmwareManager::doSetMta(quint32 addr)
{
    QByteArray p(6, 0);
    p[0] = char(0xF6);
    p[1] = 0;
    p[2] = char( addr        & 0xFF);
    p[3] = char((addr >>  8) & 0xFF);
    p[4] = char((addr >> 16) & 0xFF);
    p[5] = char((addr >> 24) & 0xFF);
    sendPacket(p);
    m_timeout->start(3000);
}

void FirmwareManager::doProgramClear(quint32 /*addr*/, quint32 size)
{
    QByteArray p(7, 0);
    p[0] = char(0xD4);
    p[1] = 0;
    p[2] = 0;
    p[3] = char( size        & 0xFF);
    p[4] = char((size >>  8) & 0xFF);
    p[5] = char((size >> 16) & 0xFF);
    p[6] = char((size >> 24) & 0xFF);
    sendPacket(p);
    m_timeout->start(37000);
}

void FirmwareManager::doProgramChunk()
{
    bool isQspi = (m_step == Step::ProgramQspi);
    const QByteArray &src = isQspi ? m_qspiData : m_flashData;
    int blockSize = isQspi ? int(QSPI_BLOCK_BYTES) : int(FLASH_BLOCK_BYTES);

    if (m_writeOffset >= src.size()) {
        appendLog(isQspi ? "QSPI записан" : "Flash записан");
        m_step = isQspi ? Step::ProgramReset : Step::SetMtaQspiErase;
        nextStep();
        return;
    }

    QByteArray chunk = src.mid(m_writeOffset, blockSize);
    while (chunk.size() < blockSize)
        chunk.append(char(0xFF));

    QByteArray p;
    p.reserve(2 + blockSize);
    p.append(char(0xD0));
    p.append(char(blockSize)); // 512 → char(0x00), STM32 декодирует 0x00 → 512
    p.append(chunk);

    sendPacket(p);

    m_writeOffset += blockSize;
    m_doneBytes   += blockSize;

    if (m_totalBytes > 0)
        setProgress(m_doneBytes * 100 / m_totalBytes);

    setStatus(QString("%1: %2 / %3 KB")
                  .arg(isQspi ? "QSPI" : "Flash")
                  .arg(m_writeOffset / 1024)
                  .arg(src.size()    / 1024));

    m_timeout->start(5000);
}

void FirmwareManager::doProgramReset()
{
    QByteArray p;
    p.append(char(0xCF));
    sendPacket(p);
    m_step = Step::Disconnect;
    m_timeout->start(5000);
}

// ── Вспомогательные ──────────────────────────────────────────

void FirmwareManager::sendPacket(const QByteArray &pkt)
{
    qDebug() << "XCP TX:" << pkt.toHex(' ');
    m_socket->sendBinaryMessage(pkt);
}

void FirmwareManager::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusChanged();
}

void FirmwareManager::setProgress(int p)
{
    if (m_progress == p) return;
    m_progress = p;
    emit progressChanged();
}

void FirmwareManager::appendLog(const QString &line)
{
    emit logMessage(line);
}

void FirmwareManager::fail(const QString &reason)
{
    m_timeout->stop();
    appendLog("Ошибка: " + reason);
    m_errorString = reason;
    m_status      = "Ошибка: " + reason;
    m_busy        = false;
    emit errorStringChanged();
    emit statusChanged();
    emit busyChanged();
    emit finished(false);
}



