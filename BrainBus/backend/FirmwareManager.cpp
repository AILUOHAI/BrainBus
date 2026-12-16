#include "FirmwareManager.h"

#include "Backend.h"
#include <QDebug>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCryptographicHash>
#include <QDir>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

static constexpr quint32 OTA_MAGIC = 0x4F544150u; // 'OTAP'

static const QRegularExpression firmwareId(
    QStringLiteral("DASH68:FIRMWARE:(V0\\.[23]):([0-9]+\\.[0-9]+\\.[0-9]+);"));

// Контрольная сумма считается по длине, округлённой до 64 КБ: QSPI стирается
// блоками по 64 КБ, хвост после данных - 0xFF. Заодно в размере нет байтов,
// похожих на команды XCP (старый загрузчик принял бы их за команды).
static constexpr quint32 CHECKSUM_ALIGN = 0x10000;
static constexpr quint8  XCP_BUILD_CHECKSUM = 0xF3;
// Первая проверка QSPI - по одному байту с такой паузой (см. doChecksum)
static constexpr int     PROBE_BYTE_GAP_MS = 5;
static constexpr int     PROBE_TIMEOUT_MS = 15000;

static quint32 alignUp(quint32 value, quint32 align)
{
    return (value + align - 1) / align * align;
}

// CRC32 как в загрузчике (zlib: полином 0xEDB88320, начало/конец 0xFFFFFFFF).
// data дополняется до length байтами 0xFF.
static quint32 crc32Padded(const QByteArray &data, quint32 offset, quint32 length)
{
    static quint32 table[256];
    static bool ready = false;
    if (!ready) {
        for (quint32 i = 0; i < 256; ++i) {
            quint32 c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        ready = true;
    }

    quint32 crc = 0xFFFFFFFFu;
    const quint32 dataEnd = quint32(data.size());
    for (quint32 i = offset; i < offset + length; ++i) {
        const quint8 b = i < dataEnd ? quint8(data.at(int(i))) : quint8(0xFF);
        crc = table[(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}

FirmwareManager::FirmwareManager(QObject *parent)
    : QObject(parent)
{
    m_socket   = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_wsSocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    m_timeout  = new QTimer(this);
    m_timeout->setSingleShot(true);

    m_probeTimer = new QTimer(this);
    m_probeTimer->setTimerType(Qt::PreciseTimer);
    m_probeTimer->setInterval(PROBE_BYTE_GAP_MS);
    connect(m_probeTimer, &QTimer::timeout, this, [this]() {
        if (m_step != Step::QspiCheckWait || m_probeRest.isEmpty()) {
            m_probeTimer->stop();
            return;
        }
        sendPacket(m_probeRest.left(1));
        m_probeRest.remove(0, 1);
    });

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

FirmwareManager *FirmwareManager::create(QQmlEngine *, QJSEngine *)
{
    return Backend::toQml(Backend::instance()->firmware());
}

// ── Загрузка пакета ──────────────────────────────────────────

bool FirmwareManager::canFlash() const
{
    return !m_sessionActive && !m_packageFlashed
           && (!m_flashData.isEmpty() || !m_qspiData.isEmpty());
}

void FirmwareManager::setPackageUrl(const QUrl &url)
{
    setPackagePath(url.isLocalFile() ? url.toLocalFile() : url.toString());
}

void FirmwareManager::retry()
{
    appendLog(tr("Retrying the firmware update..."));
    startUpdate();
}

void FirmwareManager::setPackagePath(const QString &path)
{
    if (m_sessionActive)
        return;

    m_packagePath = path;
    m_packageFlashed = false;
    m_flashData.clear();
    m_qspiData.clear();
    m_packageBoard.clear();
    m_packageId.clear();
    emit packageChanged();

    appendLog(tr("Opening package: %1").arg(path));

    const auto rejectPackage = [this](const QString &reason) {
        appendLog(reason);
        setStatus(reason);
    };

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        rejectPackage(tr("Cannot open OTA package: %1").arg(path));
        return;
    }

    QByteArray all = f.readAll();
    appendLog(tr("File size: %1 bytes").arg(all.size()));

    if (all.size() < 12) {
        rejectPackage(tr("OTA package is too small"));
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
        rejectPackage(tr("Wrong MAGIC in the OTA package"));
        return;
    }
    if (quint64(all.size()) != 12ULL + flash_len + qspi_len) {
        rejectPackage(tr("OTA package is damaged (lengths do not match)"));
        return;
    }

    const QByteArray flash = all.mid(12, flash_len);
    auto matches = firmwareId.globalMatch(QString::fromLatin1(flash));
    if (!matches.hasNext()) {
        rejectPackage(tr("OTA package has no hardware revision and firmware version."));
        return;
    }
    const auto id = matches.next();
    if (matches.hasNext()) {
        rejectPackage(tr("OTA package has conflicting firmware identifiers."));
        return;
    }
    const QString board = id.captured(1);
    const QString version = id.captured(2);
    const QDir archive(firmwareArchive().toLocalFile());
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(all, QCryptographicHash::Sha256).toHex());
    QSaveFile copy(archive.filePath(QStringLiteral("Dash68-%1-%2-%3.bin").arg(board, version, hash)));
    if (!QDir().mkpath(archive.absolutePath()) || !copy.open(QIODevice::WriteOnly) ||
        copy.write(all) != all.size() || !copy.commit()) {
        rejectPackage(tr("Cannot save the OTA package in the firmware archive."));
        return;
    }
    m_packageId = id.captured();
    m_packageBoard = board;
    m_flashData = flash;
    m_qspiData = all.mid(12 + qsizetype(flash_len), qspi_len);

    appendLog(tr("OTA package: flash=%1 KB, qspi=%2 KB")
                  .arg(m_flashData.size() / 1024)
                  .arg(m_qspiData.size()  / 1024));

    setStatus(tr("Package loaded: board %1, firmware %2").arg(board, version));
    emit packageChanged();      // canFlash
}

QUrl FirmwareManager::firmwareArchive() const
{
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                               + QStringLiteral("/firmware-archive"));
}

// ── Старт обновления ─────────────────────────────────────────

void FirmwareManager::startUpdate()
{
    if (m_busy) return;

    appendLog(tr("Starting firmware update..."));

    if (m_flashData.isEmpty() && m_qspiData.isEmpty()) {
        fail(tr("Nothing to flash (choose an OTA package)"));
        return;
    }

    m_totalBytes = m_flashData.size() + m_qspiData.size();
    m_doneBytes  = 0;
    m_batchMax   = 0;     // узнаем у моста при xcp_start
    m_batchCount = 0;
    m_checksumSupported = false;
    m_skipQspi = false;
    m_qspiCrc = m_qspiData.isEmpty() ? 0 : crc32Padded(m_qspiData, 0, qspiCheckSize());
    m_rxBuf.clear();
    m_errorString.clear();
    emit errorStringChanged();
    setProgress(0);
    m_busy = true;
    m_failed = false;
    emit busyChanged();
    emit failedChanged();
    updateSession();

    appendLog(tr("Connecting to /ws to send the enter-bootloader command..."));
    setStatus(tr("Switching..."));

    m_step = Step::SendBootloaderCmd;
    m_wsSocket->open(QUrl(QStringLiteral("ws://%1/ws").arg(m_host)));
    m_timeout->start(5000);
}

// ── Отмена ───────────────────────────────────────────────────

void FirmwareManager::abort()
{
    m_timeout->stop();
    // Сначала "не заняты", потом закрываем сокеты: их сообщения об обрыве
    // не должны превратиться в ошибку прошивки
    m_step = Step::Idle;
    m_busy = false;
    m_failed = false;          // отмена пользователем - без вопроса "повторить?"
    m_socket->abort();
    m_wsSocket->abort();
    emit busyChanged();
    emit failedChanged();
    updateSession();
    appendLog(tr("Cancelled by the user"));
    setStatus(tr("Cancelled"));
}

// ── /xcp события ─────────────────────────────────────────────

void FirmwareManager::onConnected()
{
    m_timeout->stop();
    appendLog(tr("WebSocket /xcp connected"));
    m_step = Step::Connect;
    nextStep();
}

void FirmwareManager::onBinaryMessageReceived(const QByteArray &raw)
{
    // Загрузчик, пока сеанс не начат, шлёт "жду прошивку" рамкой $...# - если
    // такой кадр попал в канал прошивки перед ответом, отбрасываем его
    QByteArray msg = raw;
    while (msg.startsWith('$')) {
        const int end = msg.indexOf('#');
        if (end < 0) {
            msg.clear();
            break;
        }
        msg.remove(0, end + 1);
    }
    if (msg.isEmpty()) return;

    if (m_step == Step::ProbeDrain)
        return;             // ответы старого загрузчика на непонятную команду
    if (m_step == Step::QspiCheckWait || m_step == Step::FlashVerifyWait
        || m_step == Step::QspiVerifyWait) {
        handleChecksumReply(msg);
        return;
    }

    quint8 first = quint8(msg[0]);

    // Ответ моста на пачку: [0xB1][status][done][err]
    if (first == 0xB1) {
        m_timeout->stop();
        const quint8 status = msg.size() > 1 ? quint8(msg[1]) : 0xFF;
        const quint8 done   = msg.size() > 2 ? quint8(msg[2]) : 0;
        const quint8 err    = msg.size() > 3 ? quint8(msg[3]) : 0;

        if (status == 0 && done == m_batchCount) {
            nextStep();   // пачка записана целиком - следующая
            return;
        }

        // Номер блока, на котором остановились (от начала текущей области)
        const int blockSize = int(m_step == Step::ProgramQspi ? QSPI_BLOCK_BYTES : FLASH_BLOCK_BYTES);
        const int failedAt  = (m_writeOffset - m_batchCount * blockSize) / blockSize + done;
        const QString why = status == 1 ? tr("STM32 error 0x%1").arg(err, 2, 16, QChar('0'))
                          : status == 2 ? tr("STM32 did not answer")
                          : status == 3 ? tr("bridge rejected the batch")
                          :               tr("unknown bridge answer");
        fail(tr("Batch: %1 at block %2").arg(why).arg(failedAt));
        return;
    }

    if (first == 0xFF) {
        m_timeout->stop();
        nextStep();
    } else if (first == 0xFE) {
        quint8 err = msg.size() > 1 ? quint8(msg[1]) : 0;
        fail(tr("XCP error 0x%1 at step %2")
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
    if (m_step != Step::SendBootloaderCmd)
        return;
    m_step = Step::VerifyBoard;
    m_boardQueryRetried = false;
    requestBoardId();
}

void FirmwareManager::requestBoardId()
{
    m_wsSocket->sendTextMessage(QStringLiteral(
        "{\"payload\":{\"command_id\":50,\"params\":[]},\"type\":\"command\"}"));
    m_timeout->start(5000);
}

void FirmwareManager::sendXcpStartCmd()
{
    m_timeout->stop();
    appendLog(tr("Sending xcp_start to ESP32..."));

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

    const QJsonObject reply = QJsonDocument::fromJson(msg.toUtf8()).object();
    const auto type = reply.value(QStringLiteral("type")).toString();
    if ((m_step == Step::VerifyBoard || m_step == Step::SwitchingToXcp)
        && type == QLatin1String("bootloader")) {
        const auto payload = reply.value(QStringLiteral("payload")).toObject();
        if (payload.value(QStringLiteral("status")).toString() != QLatin1String("waiting"))
            return;
        const QString board = payload.value(QStringLiteral("board")).toString();
        // Старый загрузчик без метки допустим только после проверки работающего приложения.
        if (m_step == Step::SwitchingToXcp && (board.isEmpty() || board == QLatin1String("V?.?"))) {
            sendXcpStartCmd();
            return;
        }
        if (board != m_packageBoard) {
            fail(tr("Update blocked: dash revision %1, package revision %2.")
                .arg(board.isEmpty() ? tr("unknown") : board, m_packageBoard));
            return;
        }
        appendLog(QStringLiteral("Bootloader: %1").arg(board));
        sendXcpStartCmd();
        return;
    }
    if (m_step == Step::VerifyBoard) {
        if (type != QLatin1String("gps_status"))
            return;
        const QString reportedId = reply.value(QStringLiteral("firmware_id")).toString();
        const auto boardId = firmwareId.match(reportedId);
        const bool identified = boardId.hasMatch() && boardId.captured() == reportedId;
        if (!identified) {
            fail(tr("The dash replied without a valid firmware ID. Update blocked."));
            return;
        }
        if (boardId.captured(1) != m_packageBoard) {
            fail(tr("Update blocked: dash revision %1, package revision %2.")
                .arg(boardId.captured(1), m_packageBoard));
            return;
        }
        appendLog(tr("Connected dash: %1. Selected package: %2.").arg(boardId.captured(), m_packageId));
        m_step = Step::SwitchingToXcp;
        m_wsSocket->sendTextMessage(QStringLiteral(
            "{\"payload\":{\"command_id\":35,\"params\":[]},\"type\":\"command\"}"));
        m_timeout->start(6000); // Даём загрузчику передать маяк после трёх секунд тишины.
        return;
    }

    if (m_step == Step::WaitingForXcpMode &&
        msg.contains("\"mode\":\"xcp\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();

        // "batch":N - новый мост умеет пачки. Без поля - старый мост: только по одному
        // блоку (иначе байты пачки ушли бы в STM32 как команды).
        const QJsonObject pl = QJsonDocument::fromJson(msg.toUtf8())
                                   .object().value(QStringLiteral("payload")).toObject();
        m_batchMax = qBound(0, pl.value(QStringLiteral("batch")).toInt(0), 8);
        appendLog(m_batchMax > 1
                      ? tr("Bridge supports batches of %1 blocks").arg(m_batchMax)
                      : tr("Bridge without batches - flashing block by block"));

        appendLog(tr("ESP32 switched UART to XCP mode, connecting to /xcp..."));
        m_step = Step::Connecting;
        QUrl xcpUrl = m_wsSocket->requestUrl();
        xcpUrl.setPath(QStringLiteral("/xcp"));
        m_socket->open(xcpUrl);
        m_timeout->start(5000);
        return;
    }

    if (msg.contains("\"mode\":\"json\"") && msg.contains("\"status\":\"ok\"")) {
        m_timeout->stop();
        appendLog(tr("ESP32 switched UART back to JSON mode"));
        m_wsSocket->close();
        appendLog(tr("Firmware update finished"));
        setStatus(tr("Done"));
        setProgress(100);
        m_step = Step::Idle;
        m_busy = false;
        m_packageFlashed = true;
        emit busyChanged();
        updateSession();
        appendLog(tr("Done"));
        emit finished(true);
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
    if (m_step == Step::VerifyBoard) {
        if (!m_boardQueryRetried) {
            m_boardQueryRetried = true;
            requestBoardId();
            return;
        }
        fail(tr("No reply to the revision request. Check the dash connection and retry."));
        return;
    }

    // Штатный таймаут после cmd 35 — пауза истекла, двигаемся дальше
    if (m_step == Step::SwitchingToXcp) {
        appendLog(tr("Bootloader wait elapsed, switching ESP32 to XCP mode..."));
        sendXcpStartCmd();
        return;
    }

    // На проверку QSPI не ответили - пишем полностью, как без проверки
    if (m_step == Step::QspiCheckWait) {
        fallbackToFullWrite();
        return;
    }

    // Всё остальное — ошибка
    fail(tr("Timeout at step %1").arg(int(m_step)));
}

// ── Машина состояний ─────────────────────────────────────────

void FirmwareManager::nextStep()
{
    switch (m_step) {

    case Step::SendBootloaderCmd:
    case Step::VerifyBoard:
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

    // ── QSPI не изменился? ──
    case Step::QspiCheckMta:
        if (m_qspiData.isEmpty()) {
            m_step = Step::SetMtaFlashErase;
            nextStep();
            return;
        }
        appendLog(tr("Checking QSPI contents on the dash..."));
        setStatus(tr("Checking QSPI..."));
        m_step = Step::QspiCheckSend;
        doSetMta(QSPI_START_ADDR);
        break;

    case Step::QspiCheckSend:
        m_step = Step::QspiCheckWait;
        doChecksum(qspiCheckSize());
        break;

    // ── Проверка записанного Flash ──
    case Step::FlashVerifyMta:
        appendLog(tr("Verifying Flash..."));
        m_step = Step::FlashVerifySend;
        doSetMta(APP_START_ADDR + FLASH_BLOCK_BYTES);   // первый блок загрузчик пишет последним
        break;

    case Step::FlashVerifySend:
        m_step = Step::FlashVerifyWait;
        doChecksum(flashCheckSize());
        break;

    // ── Проверка записанного QSPI ──
    case Step::QspiVerifyMta:
        appendLog(tr("Verifying QSPI..."));
        setStatus(tr("Verifying QSPI..."));
        m_step = Step::QspiVerifySend;
        doSetMta(QSPI_START_ADDR);
        break;

    case Step::QspiVerifySend:
        m_step = Step::QspiVerifyWait;
        doChecksum(qspiCheckSize());
        break;

    case Step::SetMtaFlashErase:
        if (m_flashData.isEmpty()) {
            appendLog(tr("Flash skipped"));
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
        if (m_qspiData.isEmpty() || m_skipQspi) {
            appendLog(tr("QSPI skipped"));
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
        appendLog(tr("Returning UART to JSON mode (xcp_stop)..."));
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
    m_step = Step::QspiCheckMta;
    m_timeout->start(3000);
}

// ── BUILD_CHECKSUM ───────────────────────────────────────────

quint32 FirmwareManager::qspiCheckSize() const
{
    return alignUp(quint32(m_qspiData.size()), CHECKSUM_ALIGN);
}

// Flash: с 513-го байта (первый блок - таблица векторов - пишется последним)
// до конца данных, округлённого до 64 КБ (дальше флеш стёрта - 0xFF)
quint32 FirmwareManager::flashCheckSize() const
{
    return alignUp(quint32(m_flashData.size()), CHECKSUM_ALIGN) - FLASH_BLOCK_BYTES;
}

void FirmwareManager::doChecksum(quint32 size)
{
    QByteArray p(6, 0);
    p[0] = char(XCP_BUILD_CHECKSUM);
    p[1] = 0;
    p[2] = char( size        & 0xFF);
    p[3] = char((size >>  8) & 0xFF);
    p[4] = char((size >> 16) & 0xFF);
    p[5] = char((size >> 24) & 0xFF);
    m_rxBuf.clear();

    // Первая проверка: загрузчик может не знать эту команду. Старый отвечает ошибкой
    // на каждый байт, и если байты идут подряд - теряет следующие (переполнение UART)
    // и глохнет до перезагрузки: FIFO приёма у него выключен. Поэтому по одному байту:
    // старому хватает первого, новый ждёт тело команды 100 мс.
    if (m_step == Step::QspiCheckWait) {
        sendPacket(p.left(1));
        m_probeRest = p.mid(1);
        m_probeTimer->start();
        m_timeout->start(PROBE_TIMEOUT_MS);
        return;
    }

    sendPacket(p);
    m_timeout->start(30000);     // чтение 4+ МБ QSPI в панели
}

// Загрузчик не умеет проверять память: пишем QSPI полностью, без проверки после записи.
// Его возможные ответы пропускаем 0.6 с.
void FirmwareManager::fallbackToFullWrite()
{
    m_timeout->stop();
    m_probeTimer->stop();
    m_probeRest.clear();
    appendLog(tr("Bootloader cannot verify memory - QSPI will be written in full"));
    m_checksumSupported = false;
    m_step = Step::ProbeDrain;
    QTimer::singleShot(600, this, [this]() {
        if (m_step == Step::ProbeDrain) {
            m_step = Step::SetMtaFlashErase;
            nextStep();
        }
    });
}

// Ответ [0xFF][0x09][0][0][CRC32 LE] или [0xFE][код] (загрузчик без команды)
void FirmwareManager::handleChecksumReply(const QByteArray &msg)
{
    m_rxBuf.append(msg);

    if (quint8(m_rxBuf.at(0)) == 0xFE) {
        m_timeout->stop();
        if (m_step == Step::QspiCheckWait) {
            fallbackToFullWrite();
            return;
        }
        fail(tr("Verification failed: bootloader error 0x%1")
                 .arg(m_rxBuf.size() > 1 ? quint8(m_rxBuf.at(1)) : 0, 2, 16, QChar('0')));
        return;
    }

    if (m_rxBuf.size() < 8)
        return;     // остаток ответа придёт следующим сообщением

    m_timeout->stop();
    const quint32 crc = quint32(quint8(m_rxBuf.at(4)))
                      | (quint32(quint8(m_rxBuf.at(5))) << 8)
                      | (quint32(quint8(m_rxBuf.at(6))) << 16)
                      | (quint32(quint8(m_rxBuf.at(7))) << 24);
    m_rxBuf.clear();

    switch (m_step) {
    case Step::QspiCheckWait:
        m_checksumSupported = true;
        m_skipQspi = (crc == m_qspiCrc);
        if (m_skipQspi) {
            appendLog(tr("QSPI on the dash matches the package - skipping erase and write"));
            m_totalBytes = m_flashData.size();     // прогресс - только по Flash
        } else {
            appendLog(tr("QSPI differs from the package - it will be rewritten"));
        }
        m_step = Step::SetMtaFlashErase;
        nextStep();
        break;

    case Step::FlashVerifyWait:
        if (crc != crc32Padded(m_flashData, FLASH_BLOCK_BYTES, flashCheckSize())) {
            fail(tr("Flash verification failed: written data does not match the package"));
            return;
        }
        appendLog(tr("Flash verified"));
        m_step = Step::SetMtaQspiErase;
        nextStep();
        break;

    case Step::QspiVerifyWait:
        if (crc != m_qspiCrc) {
            fail(tr("QSPI verification failed: written data does not match the package"));
            return;
        }
        appendLog(tr("QSPI verified"));
        m_step = Step::ProgramReset;
        nextStep();
        break;

    default:
        break;
    }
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
        appendLog(isQspi ? tr("QSPI written") : tr("Flash written"));
        // Загрузчик умеет CRC - сверяем записанное до PROGRAM_RESET: при ошибке
        // таблица векторов не будет записана и панель останется в загрузчике
        if (isQspi)
            m_step = m_checksumSupported ? Step::QspiVerifyMta : Step::ProgramReset;
        else
            m_step = m_checksumSupported ? Step::FlashVerifyMta : Step::SetMtaQspiErase;
        nextStep();
        return;
    }

    // Один XCP-пакет PROGRAM: [0xD0][0x00 = 512 байт][данные, хвост дополнен 0xFF]
    auto makeProgramPacket = [&](int offset) {
        QByteArray chunk = src.mid(offset, blockSize);
        while (chunk.size() < blockSize)
            chunk.append(char(0xFF));

        QByteArray p;
        p.reserve(2 + blockSize);
        p.append(char(0xD0));
        p.append(char(blockSize)); // 512 → char(0x00), STM32 декодирует 0x00 → 512
        p.append(chunk);
        return p;
    };

    // Сколько блоков отправить: пачкой (если мост умеет) или один
    const int remainingBlocks = (src.size() - m_writeOffset + blockSize - 1) / blockSize;
    const int n = (m_batchMax > 1) ? qMin(m_batchMax, remainingBlocks) : 1;

    if (n > 1) {
        // Пачка: [0xB0][count][len_lo][len_hi] + count пакетов одинаковой длины.
        // Мост отдаёт их в STM32 по одному и ждёт подтверждения каждого.
        const int pktLen = 2 + blockSize;
        QByteArray batch;
        batch.reserve(4 + n * pktLen);
        batch.append(char(0xB0));
        batch.append(char(n));
        batch.append(char(pktLen & 0xFF));
        batch.append(char((pktLen >> 8) & 0xFF));
        for (int i = 0; i < n; i++)
            batch.append(makeProgramPacket(m_writeOffset + i * blockSize));
        sendPacket(batch);
    } else {
        sendPacket(makeProgramPacket(m_writeOffset));
    }

    m_batchCount   = n;
    m_writeOffset += n * blockSize;
    m_doneBytes   += n * blockSize;

    if (m_totalBytes > 0)
        setProgress(m_doneBytes * 100 / m_totalBytes);

    setStatus(QString("%1: %2 / %3 KB")
                  .arg(isQspi ? "QSPI" : "Flash")
                  .arg(qMin(m_writeOffset, int(src.size())) / 1024)
                  .arg(src.size()    / 1024));

    // На пачку - по секунде на блок (как таймаут моста) плюс запас
    m_timeout->start(n > 1 ? n * 1000 + 3000 : 5000);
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
    // Без hex-дампа: 10 000 пакетов по 1.5 КБ текста заметно тормозили отправку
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
    m_log.append(line);
    if (m_log.size() > 200)
        m_log.removeFirst();
    emit logMessage(line);
    emit logChanged();
}

void FirmwareManager::fail(const QString &reason)
{
    // Ошибка уже обработана (например, после таймаута ещё и сокет сообщил об обрыве)
    if (!m_busy && m_step == Step::Idle) {
        return;
    }

    m_timeout->stop();
    m_step = Step::Idle;
    m_busy = false;
    // Закрываем оба подключения; их сообщения об обрыве отсечёт проверка выше
    m_socket->abort();
    m_wsSocket->abort();

    appendLog(tr("Error: %1").arg(reason));
    m_errorString = reason;
    m_status      = tr("Error: %1").arg(reason);
    m_failed      = true;      // ждём решения пользователя: повторить или выйти
    emit errorStringChanged();
    emit statusChanged();
    emit busyChanged();
    emit failedChanged();
    updateSession();
    emit finished(false);
}

void FirmwareManager::dismissFailure()
{
    if (!m_failed) {
        return;
    }
    m_failed = false;
    emit failedChanged();
    updateSession();
}

void FirmwareManager::updateSession()
{
    const bool active = m_busy || m_failed;
    if (active == m_sessionActive) {
        return;
    }
    m_sessionActive = active;
    emit sessionActiveChanged();
    emit packageChanged();      // canFlash
}



