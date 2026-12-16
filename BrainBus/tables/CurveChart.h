#pragma once

#include <QQuickPaintedItem>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// График кривой y(x) под 2D-таблицей (CurveTableEditor). Рисуется сам (QPainter).
//
//   Входы:  xAxis[n], values[n] (числа), подписи xTitle / yTitle, decimals - формат подписей,
//           selFrom..selTo - выделенные точки (-1 - нет), cursor - рабочая точка (дробный номер
//           точки, -1 - нет), lineColor.
//   Мышь:   взять точку (до 12 пикселей от неё) и тянуть вверх-вниз - перетаскивание значения:
//           выделенная точка тянет все выделенные, невыделенная - только себя; на графике сразу
//           видно новое положение (шаг - snapStep), при отпускании -> valueDragged(i, сдвиг).
//           Нажать в стороне от точки -> pointPressed(i); тянуть -> pointDragged(i) (выделение
//           отрезка). Колесо -> wheelStep(±1 · (Shift ? 10 : 1), i) - точка под курсором.
//           dragEnabled = false - перетаскивать нельзя (только выделение).
// По X: evenX = true - точки через равный шаг (столбец сетки на точку, подпись - значение оси,
// как столбцы таблицы), false - по значениям оси (неравномерная ось видна как есть). По Y -
// разброс значений с запасом 10 %.
class CurveChart : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantList xAxis MEMBER m_x NOTIFY changed)
    Q_PROPERTY(QVariantList values MEMBER m_v NOTIFY changed)
    Q_PROPERTY(QString xTitle MEMBER m_xTitle NOTIFY changed)
    Q_PROPERTY(QString yTitle MEMBER m_yTitle NOTIFY changed)
    Q_PROPERTY(int decimals MEMBER m_decimals NOTIFY changed)
    Q_PROPERTY(int selFrom MEMBER m_selFrom NOTIFY changed)
    Q_PROPERTY(int selTo MEMBER m_selTo NOTIFY changed)
    Q_PROPERTY(double cursor MEMBER m_cursor NOTIFY changed)
    Q_PROPERTY(QColor lineColor MEMBER m_line NOTIFY changed)
    Q_PROPERTY(bool dragEnabled MEMBER m_dragEnabled NOTIFY changed)
    Q_PROPERTY(double snapStep MEMBER m_snap NOTIFY changed)   // шаг перетаскивания (0 - без)
    Q_PROPERTY(double valueMin MEMBER m_vMin NOTIFY changed)   // допустимые значения (перетаскивание - не дальше)
    Q_PROPERTY(double valueMax MEMBER m_vMax NOTIFY changed)
    Q_PROPERTY(bool evenX MEMBER m_evenX NOTIFY changed)

public:
    explicit CurveChart(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;

    // Положение точки i на графике (пиксели элемента) - для подсказок и проверок
    Q_INVOKABLE QPointF pointPos(int index) const;

signals:
    void changed();
    void pointPressed(int index);
    void pointDragged(int index);
    void wheelStep(int steps, int index);
    // перетаскивание закончено: точка index, сдвиг значения (уже округлён по snapStep)
    void valueDragged(int index, double delta);

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    // мышь «отобрали» (окно потеряло захват, отпустили вне окна) - перетаскивание отменяется
    void mouseUngrabEvent() override;
    void wheelEvent(QWheelEvent *e) override;

private:
    QRectF plotRect() const;
    int nearest(double px) const;
    double xPix(double xv) const;
    double xAt(int i) const;            // пиксель X точки i
    double yPix(double yv) const;
    void range(double &x0, double &x1, double &y0, double &y1) const;
    double yValue(double py) const;     // пиксель -> значение
    bool affected(int i) const;         // точка сдвигается текущим перетаскиванием
    double shown(int i) const;          // значение с учётом перетаскивания

    QVariantList m_x, m_v;
    QString m_xTitle, m_yTitle;
    int m_decimals = 1;
    int m_selFrom = -1, m_selTo = -1;
    double m_cursor = -1;
    QColor m_line{0x3B, 0x8F, 0xD4};
    bool m_dragEnabled = true;
    bool m_evenX = true;
    double m_snap = 0;
    double m_vMin = -1e30, m_vMax = 1e30;
    enum class Drag { None, Select, Value } m_drag = Drag::None;
    int m_dragIndex = -1;
    double m_pressValue = 0, m_dragDelta = 0;
    bool m_frozen = false;              // на время перетаскивания шкала Y не «прыгает»
    double m_fy0 = 0, m_fy1 = 1;
};
