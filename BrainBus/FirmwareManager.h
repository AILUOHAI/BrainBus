#pragma once

#include <QObject>
#include <QWebSocket>
#include <QTimer>
#include <QByteArray>
#include <QFile>

class FirmwareManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString status      READ status      NOTIFY statusChanged)
    Q_PROPERTY(int     progress    READ progress    NOTIFY progressChanged)
    Q_PROPERTY(bool    busy        READ busy        NOTIFY busyChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    explicit FirmwareManager(QObject *parent = nullptr);

    QString status()      const { return m_status; }
    int     progress()    const { return m_progress; }
    bool    busy()        const { return m_busy; }
    QString errorString() const { return m_errorString; }

    Q_INVOKABLE void setHost(const QString &host) { m_host = host; }

    // Один файл OTA: внутри header + flash + qspi
    Q_INVOKABLE void setPackagePath(const QString &path);
    Q_INVOKABLE void startUpdate();
    Q_INVOKABLE void abort();

signals:
    void statusChanged();
    void progressChanged();
    void busyChanged();
    void errorStringChanged();
    void finished(bool success);
    void logMessage(const QString &line);

private slots:
    // /xcp
    void onConnected();
    void onBinaryMessageReceived(const QByteArray &msg);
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
        SwitchingToXcp,
        WaitingForXcpMode,       // ждём mode:xcp от /ws
        Connecting,         // подключаемся к /xcp
        Connect,            // XCP CONNECT
        ProgramStart,
        SetMtaFlashErase,
        ProgramClearFlash,
        SetMtaFlashWrite,
        ProgramFlash,
        SetMtaQspiErase,
        ProgramClearQspi,
        SetMtaQspiWrite,
        ProgramQspi,
        ProgramReset,
        SwitchingToJson,    // шлём xcp_stop, ждём mode:json
        Disconnect
    };

    void nextStep();

    void doConnect();
    void doProgramStart();
    void doSetMta(quint32 addr);
    void doProgramClear(quint32 addr, quint32 size);
    void doProgramChunk();
    void doProgramReset();

    void sendPacket(const QByteArray &pkt);
    void setStatus(const QString &s);
    void setProgress(int p);
    void fail(const QString &reason);
    void appendLog(const QString &line);

    // сокет для XCP (/xcp)
    QWebSocket *m_socket   = nullptr;
    // сокет для JSON команд (/ws)
    QWebSocket *m_wsSocket = nullptr;

    QTimer     *m_timeout  = nullptr;

    QString m_host = "192.168.4.1";

    QByteArray m_flashData;
    QByteArray m_qspiData;

    Step     m_step        = Step::Idle;
    quint32  m_writeAddr   = 0;
    int      m_writeOffset = 0;
    int      m_totalBytes  = 0;
    int      m_doneBytes   = 0;

    QString m_status;
    int     m_progress    = 0;
    bool    m_busy        = false;
    QString m_errorString;
};