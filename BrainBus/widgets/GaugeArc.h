#pragma once

#include <QColor>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

// Дуга значения прибора (controls/Gauge.qml): часть кольца от начала шкалы до значения.
//
// Назначение: замена Shape + PathAngleArc. Shape пересчитывал кривую процессором на каждом шаге анимации
// (10 приборов x 60 кадров в секунду) - дуга отставала от метки и грузила процессор (замер 2026-11-13).
// Здесь дуга - полоса треугольников, её рисует видеокарта (updatePaintNode); края сглажены полупрозрачной
// каймой в один пиксель.
// Входы: start - угол начала, градусы от верха по часовой; sweep - длина дуги, градусы (0 - дуги нет);
//   radius - радиус середины полосы; thickness - ширина полосы; color. Центр - середина элемента.
// Связи: только QML (Gauge.qml); данных приложения не касается.
class GaugeArc : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double start MEMBER m_start NOTIFY changed)
    Q_PROPERTY(double sweep MEMBER m_sweep NOTIFY changed)
    Q_PROPERTY(double radius MEMBER m_radius NOTIFY changed)
    Q_PROPERTY(double thickness MEMBER m_thickness NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)

public:
    explicit GaugeArc(QQuickItem *parent = nullptr);

signals:
    void changed();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    double m_start = -135, m_sweep = 0, m_radius = 100, m_thickness = 20;
    QColor m_color{0x2E, 0x6A, 0x86};
};
