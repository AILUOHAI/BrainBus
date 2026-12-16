#pragma once

#include <QObject>
#include <QWebSocket>
#include <QTimer>
#include <QByteArray>
#include <QFile>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// Обновление прошивки панели по Wi-Fi через мост ESP32:
// команда 35 (в загрузчик) по /ws, затем XCP по /xcp, затем возврат моста в JSON.

class FirmwareManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString status      READ status      NOTIFY statusChanged)
    Q_PROPERTY(int     progress    READ progress    NOTIFY progressChanged)
    Q_PROPERTY(bool    busy        READ busy        NOTIFY busyChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    // Прошивка закончилась ошибкой, ждём решения: повторить (startUpdate) или выйти (dismissFailure)
    Q_PROPERTY(bool    failed        READ failed        NOTIFY failedChanged)
    // Идёт прошивка или ждём решения после ошибки - связь с панелью приостановлена, вкладки заблокированы
    Q_PROPERTY(bool    sessionActive READ sessionActive NOTIFY sessionActiveChanged)

    // Для вкладки "Прошивка"
    Q_PROPERTY(QStringList log    READ log           NOTIFY logChanged)        // последние 200 строк
    Q_PROPERTY(QString packagePath READ packagePath  NOTIFY packageChanged)
    // Пакет только что успешно прошит: "Прошить" снова - только после выбора файла,
    // чтобы случайно не запустить повторную прошивку
    Q_PROPERTY(bool packageFlashed READ packageFlashed NOTIFY packageChanged)
    Q_PROPERTY(bool canFlash       READ canFlash       NOTIFY packageChanged)

public:
    // Без аргумента по умолчанию: иначе QML создал бы свою копию singleton'а
    // вместо экземпляра из Backend (см. create())
    explicit FirmwareManager(QObject *parent);

    static FirmwareManager *create(QQmlEngine *, QJSEngine *);

    QString status()      const { return m_status; }
    int     progress()    const { return m_progress; }
    bool    busy()        const { return m_busy; }
    QString errorString() const { return m_errorString; }
    bool    failed()        const { return m_failed; }
    bool    sessionActive() const { return m_sessionActive; }

    QStringList log() const      { return m_log; }
    QString packagePath() const  { return m_packagePath; }
    Q_INVOKABLE QUrl firmwareArchive() const;
    bool    packageFlashed() const { return m_packageFlashed; }
    bool    canFlash() const;

    // Адрес моста - тот же, что у DeviceLink (связывает Backend)
    void setHost(const QString &host) { m_host = host; }

    // Один файл OTA: внутри header + flash + qspi
    Q_INVOKABLE void setPackagePath(const QString &path);
    // Файл из диалога выбора (file:///...)
    Q_INVOKABLE void setPackageUrl(const QUrl &url);
    Q_INVOKABLE void startUpdate();
    Q_INVOKABLE void abort();
    // После ошибки пользователь выбрал "Выйти"
    Q_INVOKABLE void dismissFailure();
    // После ошибки пользователь выбрал "Повторить"
    Q_INVOKABLE void retry();

signals:
    void statusChanged();
    void progressChanged();
    void busyChanged();
    void errorStringChanged();
    void failedChanged();
    void sessionActiveChanged();
    void logChanged();
    void packageChanged();
    void finished(bool success);
    void logMessage(const QString &line);

private slots:
    // /xcp
    void onConnected();
    void onBinaryMessageReceived(const QByteArray &raw);
    void onSocketError(QAbstractSocket::SocketError);

    // /ws
    void sendXcpStartCmd();
    void onWsConnected();
    void onWsTextMessageReceived(const QString &msg);
    void onWsSocketError(QAbstractSocket::SocketError);

    // таймаут шагов
    void onStepTimeout();

private:
    // Адреса должны совпадать с твоим memorymap.c / flash_layout.h
    static constexpr quint32 APP_START_ADDR    = 0x08020000;
    static constexpr quint32 APP_FLASH_SIZE    = 0x001E0000;  // пример, подгони под свой layout
    static constexpr quint32 QSPI_START_ADDR   = 0x90000000;
    static constexpr quint32 FLASH_BLOCK_BYTES = 512;
    static constexpr quint32 QSPI_BLOCK_BYTES  = 512;

    enum class Step {
        Idle,
        SendBootloaderCmd,
        VerifyBoard,
        SwitchingToXcp,
        WaitingForXcpMode,       // ждём mode:xcp от /ws
        Connecting,         // подключаемся к /xcp
        Connect,            // XCP CONNECT
        ProgramStart,
        QspiCheckMta,       // CRC32 того, что уже в QSPI панели (BUILD_CHECKSUM)
        QspiCheckSend,
        QspiCheckWait,
        ProbeDrain,         // старый загрузчик без BUILD_CHECKSUM: пропускаем его ответы
        SetMtaFlashErase,
        ProgramClearFlash,
        SetMtaFlashWrite,
        ProgramFlash,
        FlashVerifyMta,     // проверка записанного Flash по CRC32
        FlashVerifySend,
        FlashVerifyWait,
        SetMtaQspiErase,
        ProgramClearQspi,
        SetMtaQspiWrite,
        ProgramQspi,
        QspiVerifyMta,      // проверка записанного QSPI по CRC32
        QspiVerifySend,
        QspiVerifyWait,
        ProgramReset,
        SwitchingToJson,    // шлём xcp_stop, ждём mode:json
        Disconnect
    };

    void requestBoardId();
    bool m_boardQueryRetried = false;
    void nextStep();

    void doConnect();
    void doProgramStart();
    void doSetMta(quint32 addr);
    void doProgramClear(quint32 addr, quint32 size);
    void doProgramChunk();
    void doProgramReset();
    void doChecksum(quint32 size);
    void handleChecksumReply(const QByteArray &msg);
    void fallbackToFullWrite();
    quint32 qspiCheckSize() const;
    quint32 flashCheckSize() const;

    void sendPacket(const QByteArray &pkt);
    void setStatus(const QString &s);
    void setProgress(int p);
    void fail(const QString &reason);
    void updateSession();
    void appendLog(const QString &line);

    // сокет для XCP (/xcp)
    QWebSocket *m_socket   = nullptr;
    // сокет для JSON команд (/ws)
    QWebSocket *m_wsSocket = nullptr;

    QTimer     *m_timeout  = nullptr;

    QString m_host = "192.168.4.1";

    QByteArray m_flashData;
    QString m_packageBoard;
    QString m_packageId;
    QByteArray m_qspiData;

    // Проверка по CRC32 (команда загрузчика BUILD_CHECKSUM)
    bool       m_checksumSupported = false;   // загрузчик умеет считать CRC
    bool       m_skipQspi = false;            // QSPI в панели совпадает с пакетом
    quint32    m_qspiCrc = 0;                 // CRC32 QSPI из пакета (с хвостом 0xFF)
    QByteArray m_rxBuf;                       // ответ на BUILD_CHECKSUM может прийти частями
    QTimer    *m_probeTimer = nullptr;        // первая проверка QSPI - по одному байту
    QByteArray m_probeRest;                   // ещё не отправленные байты проверки

    Step     m_step        = Step::Idle;
    quint32  m_writeAddr   = 0;
    int      m_writeOffset = 0;

    // Пакетная прошивка: ESP32 сам отдаёт блоки в STM32 и отвечает одним
    // ответом на пачку. 0 - мост не поддерживает (старая прошивка ESP32),
    // тогда по одному блоку, как раньше.
    int      m_batchMax   = 0;     // сколько блоков в пачке разрешил мост
    int      m_batchCount = 0;     // сколько блоков в отправленной пачке
    int      m_totalBytes  = 0;
    int      m_doneBytes   = 0;

    QString m_status;
    int     m_progress    = 0;
    bool    m_busy        = false;
    bool    m_failed      = false;
    bool    m_sessionActive = false;

    QStringList m_log;
    QString m_packagePath;
    bool    m_packageFlashed = false;
    QString m_errorString;
};
