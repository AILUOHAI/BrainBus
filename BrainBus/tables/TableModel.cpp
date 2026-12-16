#include "TableModel.h"

#include <QLocale>
#include <cmath>

namespace {

// «Круглый» шаг: 1, 2, 5 × 10^k
double niceStep(double raw)
{
    if (!(raw > 0)) return 1.0;
    double p = std::pow(10.0, std::floor(std::log10(raw)));
    double m = raw / p;
    return (m < 1.5 ? 1 : m < 3.5 ? 2 : 5) * p;
}

// Дробный номер точки оси для значения v (за краями - край; NaN - -1)
double axisPos(const QVector<double> &axis, double v)
{
    const int n = int(axis.size());
    if (std::isnan(v) || n < 1) return -1.0;
    if (n == 1 || v <= axis[0]) return 0.0;
    if (v >= axis[n - 1]) return double(n - 1);
    for (int i = 0; i + 1 < n; i++) {
        if (v <= axis[i + 1]) return i + (axis[i + 1] > axis[i] ? (v - axis[i]) / (axis[i + 1] - axis[i]) : 0.0);
    }
    return double(n - 1);
}

} // namespace

TableModel::TableModel(QObject *parent)
    : QObject(parent)
{
}

// ---- для наследника

void TableModel::setLayout(const Layout &l)
{
    m_title = l.title;
    m_unit = l.unit;
    m_xTitle = l.xTitle;
    m_yTitle = l.yTitle;
    m_isMap = l.isMap;
    m_readOnly = l.readOnly;
    m_nx = l.nx;
    m_ny = l.isMap ? l.ny : 1;
    m_vMin = l.valueMin;
    m_vMax = l.valueMax;
    m_sx0 = m_sy0 = m_sx1 = m_sy1 = -1;
    m_mask = QVector<char>(m_nx * ny(), 0);
    m_selCount = 0;
    m_undo.clear();
    clearData();
    emit layoutChanged();
    emit selectionChanged();
}

void TableModel::setData(const QVector<double> &x, const QVector<double> &y, const QVector<double> &z)
{
    if (!m_undoing) m_undo.clear();   // перечитали из источника - старая история не к месту
    m_x = x;
    m_y = m_isMap ? y : QVector<double>();
    m_z = z;
    m_loaded = m_nx > 0 && x.size() == m_nx && z.size() == m_nx * ny() && (!m_isMap || y.size() == m_ny);
    updateRange();
    // шаг: 1/200 допустимого диапазона, иначе 1/100 разброса значений
    double span = m_vMin < m_vMax ? (m_vMax - m_vMin) / 200.0 : (m_zMax - m_zMin) / 100.0;
    m_step = niceStep(span > 0 ? span : 0.01);
    emit stepChanged();
    emit dataChanged();
    emit selectionChanged();
}

void TableModel::clearData()
{
    m_loaded = false;
    m_x.clear();
    m_y.clear();
    m_z.clear();
    m_cx = m_cy = -1;
    m_cursorText.clear();
    emit dataChanged();
    emit cursorChanged();
}

void TableModel::setResult(const QString &text, bool ok)
{
    m_statusText = text;
    m_lastOk = ok;
    emit resultChanged();
}

void TableModel::setCursorValues(double vx, double vy, const QString &text)
{
    double cx = -1, cy = -1;
    if (m_loaded) {
        cx = axisPos(m_x, vx);
        cy = m_isMap ? axisPos(m_y, vy) : (cx >= 0 ? 0.0 : -1.0);
        if (cx < 0 || cy < 0) cx = cy = -1;
    }
    QString t = cx >= 0 ? text : QString();
    if (cx == m_cx && cy == m_cy && t == m_cursorText) return;
    m_cx = cx;
    m_cy = cy;
    m_cursorText = t;
    if (cx >= 0 && cy >= 0) {
        // шлейф: не чаще, чем точка заметно сдвинулась; не длиннее 400 точек
        if (m_trail.isEmpty() || std::hypot(m_trail.last().x() - cx, m_trail.last().y() - cy) > 0.05) {
            m_trail.append(QPointF(cx, cy));
            if (m_trail.size() > 400) m_trail.remove(0, m_trail.size() - 400);
            emit trailChanged();
        }
    }
    emit cursorChanged();
}

void TableModel::setTrackValues(const QVector<QPointF> &values)
{
    QVector<QPointF> tr;
    tr.reserve(values.size());
    const double nan = std::nan("");
    for (const QPointF &v : values) {
        double cx = -1, cy = -1;
        if (m_loaded && !std::isnan(v.x()) && !std::isnan(v.y())) {
            cx = axisPos(m_x, v.x());
            cy = m_isMap ? axisPos(m_y, v.y()) : (cx >= 0 ? 0.0 : -1.0);
        }
        if (cx < 0 || cy < 0) {
            if (!tr.isEmpty() && !std::isnan(tr.last().x())) tr.append(QPointF(nan, nan));   // разрыв
            continue;
        }
        tr.append(QPointF(cx, cy));
    }
    if (tr.isEmpty() && m_track.isEmpty()) return;
    m_track = tr;
    emit trackChanged();
}

bool TableModel::commitValues(const QVector<double> &, const QVector<int> &, const QString &what)
{
    setResult(tr("%1: done").arg(what), true); // без источника - только в модели
    return true;
}

// ---- данные

QVariantList TableModel::xAxis() const
{
    QVariantList out;
    for (double v : m_x) out.append(v);
    return out;
}

QVariantList TableModel::yAxis() const
{
    QVariantList out;
    for (double v : m_y) out.append(v);
    return out;
}

QVariantList TableModel::values() const
{
    QVariantList out;
    out.reserve(m_z.size());
    for (double v : m_z) out.append(v);
    return out;
}

double TableModel::value(int ix, int iy) const
{
    int c = iy * m_nx + ix;
    return c >= 0 && c < m_z.size() ? m_z[c] : std::nan("");
}

QString TableModel::valueText(int cell) const
{
    if (cell < 0 || cell >= m_z.size()) return QString();
    return QString::number(m_z[cell], 'f', decimals());
}

int TableModel::decimals() const
{
    int d = int(std::ceil(-std::log10(m_step > 0 ? m_step : 1.0)));
    return qBound(0, d, 4);
}

void TableModel::setStep(double s)
{
    if (!(s > 0) || s == m_step) return;
    m_step = s;
    emit stepChanged();
}

void TableModel::updateRange()
{
    m_zMin = 1e30;
    m_zMax = -1e30;
    for (double v : m_z) {
        m_zMin = qMin(m_zMin, v);
        m_zMax = qMax(m_zMax, v);
    }
    if (m_z.isEmpty()) m_zMin = 0;
    if (m_zMax <= m_zMin) m_zMax = m_zMin + 1;
}

// ---- выделение (маска любой формы)

void TableModel::selectionUpdated()
{
    m_sx0 = m_sy0 = m_sx1 = m_sy1 = -1;
    m_selCount = 0;
    const int rows = ny();
    for (int iy = 0; iy < rows; iy++)
        for (int ix = 0; ix < m_nx; ix++) {
            if (!m_mask.value(iy * m_nx + ix)) continue;
            if (m_selCount++ == 0) { m_sx0 = m_sx1 = ix; m_sy0 = m_sy1 = iy; }
            m_sx0 = qMin(m_sx0, ix); m_sx1 = qMax(m_sx1, ix);
            m_sy0 = qMin(m_sy0, iy); m_sy1 = qMax(m_sy1, iy);
        }
    m_selRev++;
    emit selectionChanged();
}

void TableModel::select(int x0, int y0, int x1, int y1)
{
    selectRect(x0, y0, x1, y1, false);
}

void TableModel::selectRect(int x0, int y0, int x1, int y1, bool add)
{
    if (!m_loaded) return;
    if (m_mask.size() != m_nx * ny()) m_mask = QVector<char>(m_nx * ny(), 0);
    if (!add) m_mask.fill(0);
    const int ax = qBound(0, qMin(x0, x1), m_nx - 1), bx = qBound(0, qMax(x0, x1), m_nx - 1);
    const int ay = qBound(0, qMin(y0, y1), ny() - 1), by = qBound(0, qMax(y0, y1), ny() - 1);
    for (int iy = ay; iy <= by; iy++)
        for (int ix = ax; ix <= bx; ix++) m_mask[iy * m_nx + ix] = 1;
    selectionUpdated();
}

void TableModel::beginStroke(bool add)
{
    if (!m_loaded) return;
    if (m_mask.size() != m_nx * ny()) m_mask = QVector<char>(m_nx * ny(), 0);
    if (!add) {
        m_mask.fill(0);
        selectionUpdated();
    }
}

void TableModel::selectCell(int ix, int iy, bool on)
{
    if (!m_loaded || ix < 0 || iy < 0 || ix >= m_nx || iy >= ny()) return;
    if (m_mask.size() != m_nx * ny()) m_mask = QVector<char>(m_nx * ny(), 0);
    char &c = m_mask[iy * m_nx + ix];
    if (bool(c) == on) return;
    c = on ? 1 : 0;
    selectionUpdated();
}

// Лассо: ячейка выделяется, если её центр внутри многоугольника (координаты - в ячейках, центр
// ячейки ix - ix + 0.5). Правило чётности пересечений.
void TableModel::selectPolygon(const QVariantList &pts, bool add)
{
    if (!m_loaded || pts.size() < 6) return;
    if (m_mask.size() != m_nx * ny()) m_mask = QVector<char>(m_nx * ny(), 0);
    if (!add) m_mask.fill(0);
    const int n = int(pts.size() / 2);
    QVector<double> px(n), py(n);
    for (int i = 0; i < n; i++) { px[i] = pts[2 * i].toDouble(); py[i] = pts[2 * i + 1].toDouble(); }
    for (int iy = 0; iy < ny(); iy++)
        for (int ix = 0; ix < m_nx; ix++) {
            const double x = ix + 0.5, y = iy + 0.5;
            bool in = false;
            for (int i = 0, j = n - 1; i < n; j = i++) {
                if ((py[i] > y) != (py[j] > y) && x < (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]) in = !in;
            }
            if (in) m_mask[iy * m_nx + ix] = 1;
        }
    selectionUpdated();
}

void TableModel::setSelectionMask(const QVector<char> &mask)
{
    if (!m_loaded || mask.size() != m_nx * ny() || mask == m_mask) return;
    m_mask = mask;
    selectionUpdated();
}

void TableModel::clearTrail()
{
    m_trail.clear();
    emit trailChanged();
}

void TableModel::clearSelection()
{
    if (m_mask.isEmpty()) return;
    m_mask.fill(0);
    selectionUpdated();
}

void TableModel::selectAll()
{
    select(0, 0, m_nx - 1, ny() - 1);
}

bool TableModel::isSelected(int ix, int iy) const
{
    if (ix < 0 || iy < 0 || ix >= m_nx || iy >= ny()) return false;
    return m_mask.value(iy * m_nx + ix) != 0;
}

QString TableModel::selectionText() const
{
    if (!hasSelection()) return tr("Nothing selected - drag with the mouse");
    const int n = m_selCount;
    const bool rect = n == (m_sx1 - m_sx0 + 1) * (m_sy1 - m_sy0 + 1);
    if (m_isMap && n > 1 && !rect) return tr("Selected %1 cells (area X %2…%3, Y %4…%5)").arg(n).arg(m_sx0 + 1).arg(m_sx1 + 1).arg(m_sy0 + 1).arg(m_sy1 + 1);
    if (!m_isMap) {
        if (n == 1) return tr("Point %1: %2").arg(m_sx0 + 1).arg(valueText(m_sx0));
        return tr("Selected %1 points (%2…%3)").arg(n).arg(m_sx0 + 1).arg(m_sx1 + 1);
    }
    if (n == 1) return tr("Cell X %1, Y %2: %3").arg(m_sx0 + 1).arg(m_sy0 + 1).arg(valueText(m_sy0 * m_nx + m_sx0));
    return tr("Selected %1 cells (X %2…%3, Y %4…%5)").arg(n).arg(m_sx0 + 1).arg(m_sx1 + 1).arg(m_sy0 + 1).arg(m_sy1 + 1);
}

// ---- операции

void TableModel::apply(QVector<double> next, const QString &what)
{
    if (m_readOnly) {
        setResult(tr("Read only"), false);
        return;
    }
    QVector<int> changed;
    for (int c = 0; c < next.size(); c++) {
        if (m_vMin < m_vMax) next[c] = qBound(m_vMin, next[c], m_vMax);
        if (std::fabs(next[c] - m_z[c]) > 1e-9) changed.append(c);
    }
    if (changed.isEmpty()) {
        setResult(tr("%1: nothing changed").arg(what), true);
        return;
    }
    if (!commitValues(next, changed, what)) return;
    if (!m_undoing) {
        m_undo.append(m_z);
        if (m_undo.size() > 50) m_undo.removeFirst();
    }
    m_z = next; // сразу: следующая операция - от новых значений
    updateRange();
    emit dataChanged();
    emit selectionChanged(); // текст выделения (значение ячейки)
}

bool TableModel::undo()
{
    if (!m_loaded || m_undo.isEmpty()) {
        setResult(tr("Nothing to undo"), false);
        return false;
    }
    m_undoing = true;
    apply(m_undo.takeLast(), tr("Undo"));
    m_undoing = false;
    return true;
}

// Интерполяция по каждому непрерывному отрезку выделенного в строке: прямая между его крайними
// ячейками по номерам ячеек (как видно на экране - равный шаг), а не по значениям неравномерной оси.
// Выделение любой формы: отрезки короче 3 ячеек не меняются.
void TableModel::interpolateH()
{
    QVector<double> v = m_z;
    int runs = 0;
    for (int iy = 0; m_loaded && iy < ny(); iy++) {
        int ix = 0;
        while (ix < m_nx) {
            if (!isSelected(ix, iy)) { ix++; continue; }
            int a = ix;
            while (ix + 1 < m_nx && isSelected(ix + 1, iy)) ix++;
            const int b = ix++;
            if (b - a < 2) continue;
            runs++;
            const double va = value(a, iy), vb = value(b, iy);
            for (int k = a + 1; k < b; k++) v[iy * m_nx + k] = va + (vb - va) * double(k - a) / (b - a);
        }
    }
    if (runs == 0) {
        setResult(m_isMap ? tr("Select at least 3 cells in a row") : tr("Select at least 3 points"), false);
        return;
    }
    apply(v, m_isMap ? tr("Horizontal interpolation") : tr("Interpolation"));
}

void TableModel::interpolateV()
{
    if (!m_isMap) return; // у кривой одна строка
    QVector<double> v = m_z;
    int runs = 0;
    for (int ix = 0; m_loaded && ix < m_nx; ix++) {
        int iy = 0;
        while (iy < m_ny) {
            if (!isSelected(ix, iy)) { iy++; continue; }
            int a = iy;
            while (iy + 1 < m_ny && isSelected(ix, iy + 1)) iy++;
            const int b = iy++;
            if (b - a < 2) continue;
            runs++;
            const double va = value(ix, a), vb = value(ix, b);
            for (int k = a + 1; k < b; k++) v[k * m_nx + ix] = va + (vb - va) * double(k - a) / (b - a);
        }
    }
    if (runs == 0) {
        setResult(tr("Select at least 3 cells in a column"), false);
        return;
    }
    apply(v, tr("Vertical interpolation"));
}

// Сглаживание с неподвижными краями (владелец 2026-11-10: «края зоны не должны загибаться»):
// меняются только внутренние ячейки выделенного - у которых все соседи (3×3, у кривой - 2) есть в
// таблице и тоже выделены. Край выделенного и край таблицы стоят на месте и держат форму; внутри
// каждое значение сдвигается на половину к среднему соседей. Несколько нажатий - сильнее, в пределе -
// гладкая поверхность, натянутая на края.
void TableModel::smooth()
{
    if (!m_loaded || !hasSelection()) {
        setResult(tr("Select an area to smooth"), false);
        return;
    }
    constexpr double kAmount = 0.5;
    QVector<double> next = m_z;
    const int rows = ny();
    // значение с продолжением за край таблицы по прямой (2·край − сосед): наклон у края сохраняется,
    // край сглаживается вместе со всеми (владелец 2026-11-11: «края карты должны сглаживаться»)
    auto ext = [&](int x, int y) {
        auto at = [&](int xx, int yy) { return m_z[qBound(0, yy, rows - 1) * m_nx + qBound(0, xx, m_nx - 1)]; };
        double v;
        if (x < 0 || x >= m_nx) {
            const int e = x < 0 ? 0 : m_nx - 1, in = x < 0 ? 1 : m_nx - 2;
            const int yy = qBound(0, y, rows - 1);
            v = m_nx > 1 ? 2 * at(e, yy) - at(in, yy) : at(e, yy);
            if (y < 0 || y >= rows) {   // угол: продолжить и по второй оси
                const int ey = y < 0 ? 0 : rows - 1, iny = y < 0 ? 1 : rows - 2;
                const double c = m_nx > 1 ? 2 * at(e, ey) - at(in, ey) : at(e, ey);
                const double ci = m_nx > 1 ? 2 * at(e, iny) - at(in, iny) : at(e, iny);
                v = rows > 1 ? 2 * c - ci : c;
            }
            return v;
        }
        if (y < 0 || y >= rows) {
            const int e = y < 0 ? 0 : rows - 1, in = y < 0 ? 1 : rows - 2;
            return rows > 1 ? 2 * at(x, e) - at(x, in) : at(x, e);
        }
        return at(x, y);
    };
    int inner = 0;
    for (int iy = 0; iy < rows; iy++)
        for (int ix = 0; ix < m_nx; ix++) {
            if (!isSelected(ix, iy)) continue;
            double sum = 0;
            int n = 0;
            bool interior = true;
            for (int dy = (m_isMap ? -1 : 0); dy <= (m_isMap ? 1 : 0) && interior; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    if (dx == 0 && dy == 0) continue;
                    const int x = ix + dx, y = iy + dy;
                    const bool inside = x >= 0 && x < m_nx && y >= 0 && y < rows;
                    // край выделенного внутри таблицы стоит на месте; край самой таблицы - сглаживается
                    if (inside && !isSelected(x, y)) { interior = false; break; }
                    sum += ext(x, y);
                    n++;
                }
            if (!interior || n == 0) continue;
            inner++;
            const int c = iy * m_nx + ix;
            next[c] = m_z[c] + kAmount * (sum / n - m_z[c]);
        }
    if (inner == 0) {
        setResult(m_isMap ? tr("Nothing inside to smooth: the edge of the selection stays - select an area at least 3×3")
                          : tr("Nothing inside to smooth: the end points stay - select at least 3 points"), false);
        return;
    }
    apply(next, tr("Smoothing"));
}

void TableModel::stepBy(double steps)
{
    if (!m_loaded || !hasSelection()) return;
    QVector<double> v = m_z;
    for (int c = 0; c < v.size(); c++)
        if (isSelected(c % m_nx, c / m_nx)) v[c] += steps * m_step;
    apply(v, steps > 0 ? tr("Increase") : tr("Decrease"));
}

void TableModel::shiftBy(double delta)
{
    if (!m_loaded || !hasSelection() || delta == 0) return;
    QVector<double> v = m_z;
    for (int c = 0; c < v.size(); c++)
        if (isSelected(c % m_nx, c / m_nx)) v[c] += delta;
    apply(v, tr("Drag"));
}

void TableModel::applyOp(const QString &op, const QString &text)
{
    if (!m_loaded || !hasSelection()) return;
    bool ok = false;
    double x = text.trimmed().toDouble(&ok);
    if (!ok) x = QLocale().toDouble(text.trimmed(), &ok);
    if (!ok) x = QString(text).trimmed().replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok);
    if (!ok) {
        setResult(tr("Not a number"), false);
        return;
    }
    QVector<double> v = m_z;
    for (int c = 0; c < v.size(); c++) {
        if (!isSelected(c % m_nx, c / m_nx)) continue;
        if (op == QLatin1String("*")) v[c] *= x;
        else if (op == QLatin1String("+")) v[c] += x;
        else if (op == QLatin1String("%")) v[c] *= 1.0 + x / 100.0;
        else v[c] = x;
    }
    apply(v, op == QLatin1String("*") ? tr("Multiply by %1").arg(x)
             : op == QLatin1String("+") ? tr("Add %1").arg(x)
             : op == QLatin1String("%") ? tr("Change by %1 %").arg(x) : tr("Set value"));
}

void TableModel::setValue(const QString &text)
{
    if (!m_loaded || !hasSelection()) return;
    bool ok = false;
    double val = text.toDouble(&ok);
    if (!ok) val = QLocale().toDouble(text, &ok);
    if (!ok) {
        setResult(tr("Not a number"), false);
        return;
    }
    QVector<double> v = m_z;
    for (int c = 0; c < v.size(); c++)
        if (isSelected(c % m_nx, c / m_nx)) v[c] = val;
    apply(v, tr("Set value"));
}
