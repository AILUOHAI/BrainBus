#include "CurveChart.h"

#include <QCursor>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

const QColor kGrid(255, 255, 255, 22);
const QColor kAxisText(0x6D, 0xC0, 0xC6);
const QColor kTitle(0x99, 0xA6, 0xB2);
const QColor kSel(0xE7, 0xEC, 0xEF);
const QColor kCursor(0x4F, 0xC8, 0x61);

QString axisText(double v)
{
    return std::fabs(v) >= 100 || v == std::floor(v) ? QString::number(v, 'f', 0) : QString::number(v, 'g', 3);
}

} // namespace

CurveChart::CurveChart(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAntialiasing(true);
    connect(this, &CurveChart::changed, this, [this]() { update(); });
}

QRectF CurveChart::plotRect() const
{
    // сверху - место под подпись значений, снизу - подписи и название оси X
    return QRectF(64, 26, std::max(10.0, width() - 64 - 16), std::max(10.0, height() - 26 - 44));
}

// «Круглый» шаг сетки (1, 2, 5 · 10^n): около target делений на span
static double niceStep(double span, int target)
{
    if (!(span > 0)) return 1;
    const double raw = span / target;
    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    const double f = raw / mag;
    return (f < 1.5 ? 1 : f < 3.5 ? 2 : f < 7.5 ? 5 : 10) * mag;
}

void CurveChart::range(double &x0, double &x1, double &y0, double &y1) const
{
    if (m_evenX) {   // равный шаг: X - номер точки
        x0 = 0;
        x1 = std::max<qsizetype>(1, m_x.size() - 1);
    } else {
    x0 = m_x.isEmpty() ? 0 : m_x.first().toDouble();
    x1 = m_x.isEmpty() ? 1 : m_x.last().toDouble();
    if (x1 <= x0) x1 = x0 + 1;
    // ось X - от круглого до круглого (0..5 В у тарировок датчиков): сетка с одинаковым шагом
    const double sx = niceStep(x1 - x0, 10);
    x0 = std::floor(x0 / sx + 1e-9) * sx;
    x1 = std::ceil(x1 / sx - 1e-9) * sx;
    }
    y0 = 1e30;
    y1 = -1e30;
    for (const QVariant &v : m_v) {
        y0 = std::min(y0, v.toDouble());
        y1 = std::max(y1, v.toDouble());
    }
    if (m_frozen) {
        y0 = m_fy0;
        y1 = m_fy1;
        return;
    }
    if (m_v.isEmpty()) y0 = 0, y1 = 1;
    double pad = (y1 - y0) * 0.1;
    if (pad <= 0) pad = std::max(1e-3, std::fabs(y0) * 0.1 + 0.5);
    y0 -= pad;
    y1 += pad;
    const double sy = niceStep(y1 - y0, 6);   // края - кратны шагу сетки
    y0 = std::floor(y0 / sy) * sy;
    y1 = std::ceil(y1 / sy) * sy;
}

double CurveChart::yValue(double py) const
{
    double x0, x1, y0, y1;
    range(x0, x1, y0, y1);
    QRectF r = plotRect();
    return y0 + (r.bottom() - py) / r.height() * (y1 - y0);
}

bool CurveChart::affected(int i) const
{
    if (m_drag != Drag::Value) return false;
    bool dragSelected = m_selFrom >= 0 && m_dragIndex >= m_selFrom && m_dragIndex <= m_selTo;
    return dragSelected ? (i >= m_selFrom && i <= m_selTo) : i == m_dragIndex;
}

double CurveChart::shown(int i) const
{
    double v = i < m_v.size() ? m_v[i].toDouble() : 0.0;
    return affected(i) ? v + m_dragDelta : v;
}

double CurveChart::xPix(double xv) const
{
    double x0, x1, y0, y1;
    range(x0, x1, y0, y1);
    QRectF r = plotRect();
    return r.left() + (xv - x0) / (x1 - x0) * r.width();
}

double CurveChart::yPix(double yv) const
{
    double x0, x1, y0, y1;
    range(x0, x1, y0, y1);
    QRectF r = plotRect();
    return r.bottom() - (yv - y0) / (y1 - y0) * r.height();
}

double CurveChart::xAt(int i) const
{
    return m_evenX ? xPix(i) : xPix(m_x[i].toDouble());
}

int CurveChart::nearest(double px) const
{
    int best = -1;
    double bestD = 1e30;
    for (int i = 0; i < m_x.size(); i++) {
        double d = std::fabs(xAt(i) - px);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

void CurveChart::paint(QPainter *p)
{
    p->setRenderHint(QPainter::Antialiasing, true);
    const int n = int(std::min(m_x.size(), m_v.size()));
    QRectF r = plotRect();
    double x0, x1, y0, y1;
    range(x0, x1, y0, y1);

    QFont f = p->font();
    f.setPixelSize(11);
    p->setFont(f);

    // сетка с одинаковым «круглым» шагом по обеим осям (не по точкам кривой)
    const double sy = niceStep(y1 - y0, 6);
    for (double yv = y0; yv <= y1 + sy * 0.01; yv += sy) {
        double py = yPix(yv);
        p->setPen(kGrid);
        p->drawLine(QPointF(r.left(), py), QPointF(r.right(), py));
        p->setPen(kAxisText);
        p->drawText(QRectF(0, py - 8, r.left() - 8, 16), Qt::AlignRight | Qt::AlignVCenter,
                    QString::number(std::fabs(yv) < sy * 1e-6 ? 0.0 : yv, 'g', 6));
    }
    if (m_evenX) {
        // столбец сетки на точку; подписи - значения оси (через одну, если тесно)
        const int cnt = int(m_x.size());
        const int every = cnt > 1 && r.width() / (cnt - 1) < 44 ? 2 : 1;
        for (int i = 0; i < cnt; i++) {
            const double px = xAt(i);
            p->setPen(kGrid);
            p->drawLine(QPointF(px, r.top()), QPointF(px, r.bottom()));
            if (i % every) continue;
            p->setPen(kAxisText);
            p->drawText(QRectF(px - 30, r.bottom() + 4, 60, 14), Qt::AlignCenter, axisText(m_x[i].toDouble()));
        }
    }
    const double sx = niceStep(x1 - x0, 10);
    for (double xv = x0; !m_evenX && xv <= x1 + sx * 0.01; xv += sx) {
        double px = xPix(xv);
        p->setPen(kGrid);
        p->drawLine(QPointF(px, r.top()), QPointF(px, r.bottom()));
        p->setPen(kAxisText);
        p->drawText(QRectF(px - 30, r.bottom() + 4, 60, 14), Qt::AlignCenter, axisText(std::fabs(xv) < sx * 1e-6 ? 0.0 : xv));
    }
    p->setPen(kTitle);
    p->drawText(QRectF(r.left(), r.bottom() + 22, r.width(), 16), Qt::AlignCenter, m_xTitle);
    if (!m_yTitle.isEmpty()) p->drawText(QRectF(4, 0, width() - 8, 16), Qt::AlignLeft | Qt::AlignVCenter, m_yTitle);
    p->setPen(QPen(QColor(255, 255, 255, 60), 1));
    p->setBrush(Qt::NoBrush);
    p->drawRect(r);
    if (n < 2) return;

    // выделенный отрезок - полоса
    if (m_selFrom >= 0 && m_selTo >= m_selFrom && m_selTo < n) {
        double a = xAt(m_selFrom), b = xAt(m_selTo);
        p->fillRect(QRectF(std::min(a, b) - 6, r.top(), std::fabs(b - a) + 12, r.height()), QColor(255, 255, 255, 18));
    }

    // линия и заливка под ней
    QPainterPath line, fill;
    for (int i = 0; i < n; i++) {
        QPointF pt(xAt(i), yPix(shown(i)));
        if (i == 0) {
            line.moveTo(pt);
            fill.moveTo(pt.x(), r.bottom());
        }
        if (i > 0) line.lineTo(pt);
        fill.lineTo(pt);
    }
    fill.lineTo(xAt(n - 1), r.bottom());
    fill.closeSubpath();
    QColor fc = m_line;
    fc.setAlpha(40);
    p->fillPath(fill, fc);
    p->setPen(QPen(m_line, 2));
    p->drawPath(line);

    // точки (выделенные - крупнее и светлее)
    for (int i = 0; i < n; i++) {
        QPointF pt(xAt(i), yPix(shown(i)));
        bool sel = (m_selFrom >= 0 && i >= m_selFrom && i <= m_selTo) || affected(i);
        p->setPen(QPen(sel ? kSel : m_line, sel ? 2 : 1));
        p->setBrush(sel ? m_line.lighter(150) : QColor(0x0D, 0x11, 0x17));
        p->drawEllipse(pt, sel ? 5.5 : 4.0, sel ? 5.5 : 4.0);
    }

    // перетаскивание: новое значение рядом с точкой
    if (m_drag == Drag::Value && m_dragIndex >= 0 && m_dragIndex < n) {
        QPointF pt(xAt(m_dragIndex), yPix(shown(m_dragIndex)));
        QString t = QString::number(shown(m_dragIndex), 'f', m_decimals);
        if (m_dragDelta != 0) t += QStringLiteral("  (%1%2)").arg(m_dragDelta > 0 ? "+" : "").arg(m_dragDelta, 0, 'f', m_decimals);
        QRectF box(pt.x() + 10, pt.y() - 26, 140, 20);
        if (box.right() > width()) box.moveRight(pt.x() - 10);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(0x12, 0x16, 0x1A, 230));
        p->drawRoundedRect(box, 4, 4);
        p->setPen(kSel);
        p->drawText(box, Qt::AlignCenter, t);
    }

    // рабочая точка
    if (m_cursor >= 0 && m_cursor <= n - 1) {
        int i0 = std::clamp(int(std::floor(m_cursor)), 0, n - 1), i1 = std::min(i0 + 1, n - 1);
        double t = m_cursor - i0;
        double yv = shown(i0) + (shown(i1) - shown(i0)) * t;
        double px = xAt(i0) + (xAt(i1) - xAt(i0)) * t;
        p->setPen(QPen(kCursor, 1.5, Qt::DashLine));
        p->drawLine(QPointF(px, r.top()), QPointF(px, r.bottom()));
        p->setPen(QPen(Qt::white, 2));
        p->setBrush(kCursor);
        p->drawEllipse(QPointF(px, yPix(yv)), 6, 6);
    }
}

QPointF CurveChart::pointPos(int i) const
{
    if (i < 0 || i >= m_x.size() || i >= m_v.size()) return {};
    return {xAt(i), yPix(shown(i))};
}

void CurveChart::mousePressEvent(QMouseEvent *e)
{
    int i = nearest(e->position().x());
    e->accept();
    if (i < 0) return;
    const QPointF pos = e->position();
    // взяли точку - перетаскивание значения; иначе - выделение отрезка
    if (m_dragEnabled && std::fabs(pos.y() - yPix(shown(i))) <= 12
        && std::fabs(pos.x() - xAt(i)) <= 16) {
        double x0, x1;
        range(x0, x1, m_fy0, m_fy1);
        m_frozen = true;
        m_drag = Drag::Value;
        m_dragIndex = i;
        m_pressValue = yValue(pos.y());
        m_dragDelta = 0;
        setCursor(Qt::SizeVerCursor);
        update();
        return;
    }
    m_drag = Drag::Select;
    emit pointPressed(i);
}

void CurveChart::mouseMoveEvent(QMouseEvent *e)
{
    e->accept();
    if (m_drag == Drag::Value) {
        double d = yValue(e->position().y()) - m_pressValue;
        if (m_snap > 0) d = std::round(d / m_snap) * m_snap;
        // не дальше допустимого: сдвигаемые точки остаются в пределах параметра
        double lo = 1e30, hi = -1e30;
        for (int i = 0; i < m_v.size(); i++) {
            if (i == m_dragIndex || (m_selFrom >= 0 && m_dragIndex >= m_selFrom && m_dragIndex <= m_selTo && i >= m_selFrom && i <= m_selTo)) {
                lo = std::min(lo, m_v[i].toDouble());
                hi = std::max(hi, m_v[i].toDouble());
            }
        }
        if (lo <= hi && m_vMin < m_vMax) d = std::clamp(d, std::min(0.0, m_vMin - lo), std::max(0.0, m_vMax - hi));
        if (d != m_dragDelta) {
            m_dragDelta = d;
            update();
        }
        return;
    }
    int i = nearest(e->position().x());
    if (i >= 0) emit pointDragged(i);
}

void CurveChart::mouseReleaseEvent(QMouseEvent *e)
{
    e->accept();
    if (m_drag == Drag::Value) {
        int i = m_dragIndex;
        double d = m_dragDelta;
        m_drag = Drag::None;
        m_dragIndex = -1;
        m_dragDelta = 0;
        m_frozen = false;
        unsetCursor();
        update();
        if (d != 0) emit valueDragged(i, d); // модель запишет - график обновится по новым значениям
        else emit pointPressed(i);           // щёлкнули по точке, не сдвинув, - выделить её
        return;
    }
    m_drag = Drag::None;
}

void CurveChart::mouseUngrabEvent()
{
    if (m_drag == Drag::Value) { // отпускания не будет - ничего не записывать
        m_dragIndex = -1;
        m_dragDelta = 0;
        m_frozen = false;
        unsetCursor();
        update();
    }
    m_drag = Drag::None;
}

void CurveChart::wheelEvent(QWheelEvent *e)
{
    int i = nearest(e->position().x());
    int k = (e->modifiers() & Qt::ShiftModifier) ? 10 : 1;
    if (i >= 0) emit wheelStep(e->angleDelta().y() > 0 ? k : -k, i);
    e->accept();
}
