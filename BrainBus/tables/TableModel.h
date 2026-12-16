#pragma once

#include <QObject>
#include <QPointF>
#include <QString>
#include <QVariantList>
#include <QVector>
#include <QtQml/qqmlregistration.h>

// Модель таблицы для редакторов модуля BrainBus.Tables (MapTableEditor, CurveTableEditor).
// Не знает, откуда данные: источник (ЭБУ, панель, файл) - наследник, см. README.md модуля.
//
//   Карта (3D-таблица):   z(x, y) - оси xAxis[nx], yAxis[ny], значения построчно values[iy*nx + ix]
//   Кривая (2D-таблица):  y(x)    - ось xAxis[nx], значения values[ix]; ny = 1, isMap = false
//
// Выделение - прямоугольник ячеек (у кривой - отрезок по X). Операции над выделенным считают
// новые значения и отдают их наследнику через commitValues() (записать в источник); модель
// сразу показывает новые значения, чтобы следующая операция шла от них.
//
// Рабочая точка - где сейчас «живая» величина на таблице: setCursorValues(значение по X, по Y)
// -> дробные номера ячеек cursorX/cursorY (за краями - край, NaN - нет точки).
class TableModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TableModel is a base class: use a source-specific model (e.g. EcuMap)")

    // ── описание ─────────────────────────────────────────────────────────────
    Q_PROPERTY(QString title  READ title  NOTIFY layoutChanged)   // имя таблицы
    Q_PROPERTY(QString unit   READ unit   NOTIFY layoutChanged)   // единицы значений
    Q_PROPERTY(QString xTitle READ xTitle NOTIFY layoutChanged)   // подпись оси X («Обороты, об/мин»)
    Q_PROPERTY(QString yTitle READ yTitle NOTIFY layoutChanged)   // подпись оси Y (у кривой - пусто)
    Q_PROPERTY(bool    isMap  READ isMap  NOTIFY layoutChanged)
    Q_PROPERTY(bool    readOnly READ readOnly NOTIFY layoutChanged)
    Q_PROPERTY(int     nx     READ nx     NOTIFY layoutChanged)
    Q_PROPERTY(int     ny     READ ny     NOTIFY layoutChanged)

    // ── данные ───────────────────────────────────────────────────────────────
    Q_PROPERTY(bool    loaded READ loaded NOTIFY dataChanged)
    Q_PROPERTY(QVariantList xAxis  READ xAxis  NOTIFY dataChanged)  // числа
    Q_PROPERTY(QVariantList yAxis  READ yAxis  NOTIFY dataChanged)
    Q_PROPERTY(QVariantList values READ values NOTIFY dataChanged)
    Q_PROPERTY(double  zMin   READ zMin   NOTIFY dataChanged)       // разброс значений (цвет, график)
    Q_PROPERTY(double  zMax   READ zMax   NOTIFY dataChanged)
    Q_PROPERTY(double  valueMin READ valueMin NOTIFY layoutChanged) // допустимые значения (min < max)
    Q_PROPERTY(double  valueMax READ valueMax NOTIFY layoutChanged)
    Q_PROPERTY(int     decimals READ decimals NOTIFY stepChanged)   // знаков после запятой (по шагу)
    Q_PROPERTY(double  step   READ step WRITE setStep NOTIFY stepChanged) // шаг ± и колеса

    // ── выделение ────────────────────────────────────────────────────────────
    Q_PROPERTY(int  selX0 READ selX0 NOTIFY selectionChanged)
    Q_PROPERTY(int  selY0 READ selY0 NOTIFY selectionChanged)
    Q_PROPERTY(int  selX1 READ selX1 NOTIFY selectionChanged)
    Q_PROPERTY(int  selY1 READ selY1 NOTIFY selectionChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    // выделение - маска ячеек любой формы (прямоугольник, кисть, лассо); selX0..selY1 - рамка вокруг
    Q_PROPERTY(int  selCount READ selCount NOTIFY selectionChanged)
    Q_PROPERTY(int  selRevision READ selRevision NOTIFY selectionChanged)
    Q_PROPERTY(QString selectionText READ selectionText NOTIFY selectionChanged)

    // ── рабочая точка ────────────────────────────────────────────────────────
    Q_PROPERTY(double  cursorX READ cursorX NOTIFY cursorChanged)   // дробный номер ячейки, -1 - нет
    Q_PROPERTY(double  cursorY READ cursorY NOTIFY cursorChanged)
    Q_PROPERTY(QString cursorText READ cursorText NOTIFY cursorChanged)

    // ── результат последней операции ─────────────────────────────────────────
    Q_PROPERTY(QString statusText READ statusText NOTIFY resultChanged)
    Q_PROPERTY(bool    lastOk     READ lastOk     NOTIFY resultChanged)

public:
    explicit TableModel(QObject *parent);

    QString title() const { return m_title; }
    QString unit() const { return m_unit; }
    QString xTitle() const { return m_xTitle; }
    QString yTitle() const { return m_isMap ? m_yTitle : QString(); }
    bool isMap() const { return m_isMap; }
    bool readOnly() const { return m_readOnly; }
    int nx() const { return m_nx; }
    int ny() const { return m_isMap ? m_ny : 1; }

    bool loaded() const { return m_loaded; }
    QVariantList xAxis() const;
    QVariantList yAxis() const;
    QVariantList values() const;
    double zMin() const { return m_zMin; }
    double zMax() const { return m_zMax; }
    double valueMin() const { return m_vMin; }
    double valueMax() const { return m_vMax; }
    int decimals() const;
    double step() const { return m_step; }
    void setStep(double s);

    int selX0() const { return m_sx0; }
    int selY0() const { return m_sy0; }
    int selX1() const { return m_sx1; }
    int selY1() const { return m_sy1; }
    bool hasSelection() const { return m_selCount > 0; }
    int selCount() const { return m_selCount; }
    int selRevision() const { return m_selRev; }
    QString selectionText() const;

    double cursorX() const { return m_cx; }
    double cursorY() const { return m_cy; }
    QString cursorText() const { return m_cursorText; }

    QString statusText() const { return m_statusText; }
    bool lastOk() const { return m_lastOk; }

    // ── выделение ────────────────────────────────────────────────────────────
    Q_INVOKABLE void select(int x0, int y0, int x1, int y1);              // прямоугольник (заменяет)
    Q_INVOKABLE void selectRect(int x0, int y0, int x1, int y1, bool add); // add - к выделенному
    Q_INVOKABLE void selectCell(int ix, int iy, bool on);                  // кисть: одна ячейка вкл / выкл
    Q_INVOKABLE void selectPolygon(const QVariantList &pts, bool add);    // лассо: [x, y, x, y ...] в ячейках
    Q_INVOKABLE void beginStroke(bool add);                               // начало кисти / лассо: add=false - снять старое
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE bool isSelected(int ix, int iy) const;
    const QVector<char> &selectionMask() const { return m_mask; }
    void setSelectionMask(const QVector<char> &mask);   // для видов (2D-сетка, 3D): маска целиком
    const QVector<double> &zValues() const { return m_z; } // значения без QVariantList (виды на C++)
    double axisValueX(int i) const { return m_x.value(i); }
    double axisValueY(int i) const { return m_y.value(i); }
    // шлейф рабочей точки: последние положения (дробные номера ячеек), новое - в конце
    const QVector<QPointF> &trail() const { return m_trail; }
    Q_INVOKABLE void clearTrail();
    // трек выделенного участка записи логгера (связь логгера с картами): значения по осям X / Y по порядку
    // времени -> дробные номера ячеек; точки за краями таблицы - разрыв (NaN). Пусто - трека нет.
    void setTrackValues(const QVector<QPointF> &values);
    const QVector<QPointF> &track() const { return m_track; }

    // ── операции над выделенным (результат -> commitValues) ────────────────
    Q_INVOKABLE void interpolateH();      // по строке: прямая между крайними ячейками (по оси X)
    Q_INVOKABLE void interpolateV();      // по столбцу (только карта)
    Q_INVOKABLE void smooth();            // 1/4 к среднему соседей 3×3 (кривая - 3 точки) за вызов
    Q_INVOKABLE void stepBy(double steps); // ± steps · step
    Q_INVOKABLE void shiftBy(double delta); // выделенным + delta (перетаскивание на графике)
    Q_INVOKABLE void setValue(const QString &text);
    // выделенным: op "=" - значение, "*" - умножить, "+" - прибавить, "%" - изменить на проценты
    // (+10 - на 10 % больше, -5 - на 5 % меньше)
    Q_INVOKABLE void applyOp(const QString &op, const QString &text);
    // отменить последнюю операцию (до 50 шагов; новая таблица / перечитали - история пуста)
    Q_INVOKABLE bool undo();
    int undoDepth() const { return int(m_undo.size()); }

    Q_INVOKABLE double value(int ix, int iy = 0) const;
    Q_INVOKABLE QString valueText(int cell) const;

signals:
    void layoutChanged();
    void dataChanged();
    void stepChanged();
    void selectionChanged();
    void cursorChanged();
    void trailChanged();
    void trackChanged();
    void resultChanged();

protected:
    // ── для наследника (источника данных) ───────────────────────────────────
    struct Layout {
        QString title, unit, xTitle, yTitle;
        bool isMap = true;
        bool readOnly = false;
        int nx = 0, ny = 1;
        double valueMin = 0, valueMax = 0; // min >= max - без ограничений
    };
    void setLayout(const Layout &l);
    // Данные прочитаны: оси и значения (физические); шаг - по умолчанию из диапазона
    void setData(const QVector<double> &xAxis, const QVector<double> &yAxis, const QVector<double> &values);
    void clearData();
    void setResult(const QString &text, bool ok);
    // Рабочая точка по значениям осей (NaN - нет); text - подпись («Двигатель сейчас: ...»)
    void setCursorValues(double vx, double vy, const QString &text);

    // Записать изменённые ячейки в источник. next - все значения после операции, changed -
    // номера изменённых ячеек (iy*nx + ix), what - название операции (для сообщений).
    // Вернуть false - отказ (значения в модели не меняются). Наследник сообщает результат
    // через setResult; при отказе источника позже - перечитывает данные (setData).
    virtual bool commitValues(const QVector<double> &next, const QVector<int> &changed, const QString &what);

private:
    void apply(QVector<double> next, const QString &what);
    void selectionUpdated();   // рамка, счёт, ревизия -> selectionChanged
    void updateRange();
    double axisX(int i) const { return m_x.value(i); }
    double axisY(int i) const { return m_y.value(i); }

    QString m_title, m_unit, m_xTitle, m_yTitle;
    bool m_isMap = true, m_readOnly = false;
    int m_nx = 0, m_ny = 1;
    double m_vMin = 0, m_vMax = 0;
    bool m_loaded = false;
    QVector<double> m_x, m_y, m_z;
    double m_zMin = 0, m_zMax = 1;
    double m_step = 1;
    int m_sx0 = -1, m_sy0 = -1, m_sx1 = -1, m_sy1 = -1;   // рамка вокруг выделенного
    QVector<char> m_mask;
    QVector<QPointF> m_trail;
    QVector<QPointF> m_track;   // трек участка логгера (NaN - разрыв)                                 // nx*ny: 1 - выделена
    int m_selCount = 0;
    int m_selRev = 0;
    double m_cx = -1, m_cy = -1;
    QString m_cursorText;
    QString m_statusText;
    bool m_lastOk = true;
    QVector<QVector<double>> m_undo;   // значения до каждой операции
    bool m_undoing = false;
};
