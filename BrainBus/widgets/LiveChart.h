#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QQuickPaintedItem>
#include <QVariantList>

class QTimer;

// График значения за последнее время (вкладка "Параметры").
//   samples  - значения, старые первыми, шаг stepMs
//   maxValue - верх шкалы (низ - 0)
// Новые значения появляются слева и уходят вправо. Между приходами новых
// отсчётов график плавно сдвигается (перерисовка ~60 раз в секунду),
// линия сглажена кривыми.
class LiveChart : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantList samples READ samples WRITE setSamples NOTIFY samplesChanged)
    Q_PROPERTY(double maxValue      MEMBER m_maxValue      NOTIFY appearanceChanged)
    Q_PROPERTY(int    windowSeconds MEMBER m_windowSeconds NOTIFY appearanceChanged)
    Q_PROPERTY(int    stepMs        MEMBER m_stepMs        NOTIFY appearanceChanged)
    Q_PROPERTY(double lineWidth     MEMBER m_lineWidth     NOTIFY appearanceChanged)

    Q_PROPERTY(QColor lineColor       MEMBER m_lineColor       NOTIFY appearanceChanged)
    Q_PROPERTY(QColor backgroundColor MEMBER m_backgroundColor NOTIFY appearanceChanged)
    Q_PROPERTY(QColor gridColor       MEMBER m_gridColor       NOTIFY appearanceChanged)
    Q_PROPERTY(QColor axisColor       MEMBER m_axisColor       NOTIFY appearanceChanged)
    Q_PROPERTY(QColor textColor       MEMBER m_textColor       NOTIFY appearanceChanged)

public:
    explicit LiveChart(QQuickItem *parent = nullptr);

    QVariantList samples() const { return m_samples; }
    void setSamples(const QVariantList &samples);

    void paint(QPainter *painter) override;

signals:
    void samplesChanged();
    void appearanceChanged();

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    void updateAnimation();

    QVariantList m_samples;
    double m_maxValue = 100.0;
    int    m_windowSeconds = 60;
    int    m_stepMs = 100;
    double m_lineWidth = 1.3;

    QElapsedTimer m_sinceSample;   // время с прихода последнего отсчёта - для плавного сдвига
    QTimer *m_frameTimer = nullptr;

    QColor m_lineColor { 0x35, 0xDC, 0xC7 };
    QColor m_backgroundColor { 0x0D, 0x13, 0x18 };
    QColor m_gridColor { 0x25, 0x30, 0x39 };
    QColor m_axisColor { 0x4B, 0x5A, 0x64 };
    QColor m_textColor { 0x93, 0xA1, 0xAD };
};
