#include "LiveChart.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>

namespace {
constexpr double kLeftPad = 52;
constexpr double kRightPad = 12;
constexpr double kTopPad = 12;
constexpr double kBottomPad = 28;
constexpr int kVerticalLines = 6;
constexpr int kHorizontalLines = 5;
constexpr int kFrameMs = 16;       // ~60 кадров в секунду
}

LiveChart::LiveChart(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_frameTimer(new QTimer(this))
{
    setAntialiasing(true);
    m_sinceSample.start();

    m_frameTimer->setInterval(kFrameMs);
    connect(m_frameTimer, &QTimer::timeout, this, [this]() { update(); });
    connect(this, &LiveChart::appearanceChanged, this, [this]() { update(); });
}

void LiveChart::setSamples(const QVariantList &samples)
{
    m_samples = samples;
    m_sinceSample.restart();
    emit samplesChanged();
    update();
}

void LiveChart::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickPaintedItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged || change == ItemSceneChange)
        updateAnimation();
}

// Плавный сдвиг - только пока график виден
void LiveChart::updateAnimation()
{
    if (isVisible() && window())
        m_frameTimer->start();
    else
        m_frameTimer->stop();
}

void LiveChart::paint(QPainter *p)
{
    const double w = width();
    const double h = height();
    const double plotW = w - kLeftPad - kRightPad;
    const double plotH = h - kTopPad - kBottomPad;
    if (plotW <= 0 || plotH <= 0)
        return;

    p->fillRect(QRectF(0, 0, w, h), m_backgroundColor);

    // Сетка
    p->setPen(QPen(m_gridColor, 1));
    for (int i = 0; i <= kVerticalLines; ++i) {
        const double x = kLeftPad + plotW / kVerticalLines * i;
        p->drawLine(QPointF(x, kTopPad), QPointF(x, kTopPad + plotH));
    }
    for (int j = 0; j <= kHorizontalLines; ++j) {
        const double y = kTopPad + plotH / kHorizontalLines * j;
        p->drawLine(QPointF(kLeftPad, y), QPointF(kLeftPad + plotW, y));
    }

    // Оси
    p->setPen(QPen(m_axisColor, 1.2));
    p->drawLine(QPointF(kLeftPad, kTopPad), QPointF(kLeftPad, kTopPad + plotH));
    p->drawLine(QPointF(kLeftPad, kTopPad + plotH), QPointF(kLeftPad + plotW, kTopPad + plotH));

    // Подписи: секунды назад (0 - слева, "сейчас") и значения
    QFont font = p->font();
    font.setPixelSize(12);
    p->setFont(font);
    p->setPen(m_textColor);
    for (int i = 0; i <= kVerticalLines; ++i) {
        const double x = kLeftPad + plotW / kVerticalLines * i;
        const int seconds = i * m_windowSeconds / kVerticalLines;
        p->drawText(QRectF(x - 30, kTopPad + plotH + 4, 60, 18), Qt::AlignHCenter | Qt::AlignTop,
                    QString::number(seconds));
    }
    const double maxValue = m_maxValue > 0 ? m_maxValue : 1.0;
    for (int j = 0; j <= kHorizontalLines; ++j) {
        const double y = kTopPad + plotH / kHorizontalLines * j;
        const double value = maxValue - maxValue / kHorizontalLines * j;
        p->drawText(QRectF(0, y - 9, kLeftPad - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                    QString::number(qRound(value)));
    }

    // Линия: точка k имеет "возраст" (count-1-k) шагов плюс время с прихода
    // последнего отсчёта - так график сдвигается плавно, а не скачками
    const int count = int(m_samples.size());
    if (count < 2)
        return;

    const double windowMs = m_windowSeconds * 1000.0;
    const double offsetMs = qMin<double>(m_sinceSample.elapsed(), m_stepMs);

    QVector<QPointF> points;
    points.reserve(count + 1);
    for (int k = count - 1; k >= 0; --k) {
        const double ageMs = double(count - 1 - k) * m_stepMs + offsetMs;
        const double ny = qBound(0.0, m_samples.at(k).toDouble() / maxValue, 1.0);
        points.append(QPointF(kLeftPad + ageMs / windowMs * plotW, kTopPad + plotH - ny * plotH));
        if (ageMs > windowMs)
            break;          // одна точка за правым краем - чтобы линия доходила до края
    }
    // Начало линии - у левого края (последнее значение "сейчас")
    points.prepend(QPointF(kLeftPad, points.first().y()));

    // Сглаживание: кривая Катмулла-Рома через точки (кубические Безье)
    QPainterPath path(points.first());
    for (int i = 0; i + 1 < points.size(); ++i) {
        const QPointF p0 = points.at(qMax(0, i - 1));
        const QPointF p1 = points.at(i);
        const QPointF p2 = points.at(i + 1);
        const QPointF p3 = points.at(qMin(int(points.size()) - 1, i + 2));
        path.cubicTo(p1 + (p2 - p0) / 6.0, p2 - (p3 - p1) / 6.0, p2);
    }

    p->save();
    p->setClipRect(QRectF(kLeftPad, kTopPad - 2, plotW, plotH + 4));
    QPen pen(m_lineColor, m_lineWidth);
    pen.setJoinStyle(Qt::RoundJoin);
    pen.setCapStyle(Qt::RoundCap);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    p->drawPath(path);
    p->restore();
}
