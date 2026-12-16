#include "GaugeArc.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

GaugeArc::GaugeArc(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    connect(this, &GaugeArc::changed, this, &QQuickItem::update);
}

QSGNode *GaugeArc::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(old);
    if (m_sweep <= 0.01 || m_thickness <= 0 || m_radius <= 0) {
        delete node;
        return nullptr;
    }
    if (!node) {
        node = new QSGGeometryNode;
        auto *geo = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geo->setDrawingMode(QSGGeometry::DrawTriangleStrip);
        node->setGeometry(geo);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }
    // три полосы по радиусу: кайма (прозрачная -> цвет), сама дуга, кайма (цвет -> прозрачная);
    // одна лента треугольников: полосы соединены вырожденными треугольниками
    const int steps = std::max(2, int(std::ceil(m_sweep / 2.0)));   // шаг не больше 2 градусов
    const double cx = width() / 2, cy = height() / 2;
    const double rIn = m_radius - m_thickness / 2, rOut = m_radius + m_thickness / 2;
    const double rr[4] = {rIn - 0.6, rIn + 0.6, rOut - 0.6, rOut + 0.6};
    const int al[4] = {0, 255, 255, 0};
    const int perBand = (steps + 1) * 2;
    QSGGeometry *geo = node->geometry();
    geo->allocate(perBand * 3 + 4);   // + по 2 вершины на стык между полосами
    QSGGeometry::ColoredPoint2D *v = geo->vertexDataAsColoredPoint2D();
    const int r = m_color.red(), g = m_color.green(), bl = m_color.blue(), ca = m_color.alpha();
    auto put = [&](int &n, double rad, double deg, int alpha) {
        const double a = deg * M_PI / 180.0;
        const int aa = alpha * ca / 255;   // цвет в вершине - с умноженной прозрачностью
        v[n++].set(float(cx + rad * std::sin(a)), float(cy - rad * std::cos(a)), uchar(r * aa / 255), uchar(g * aa / 255),
                   uchar(bl * aa / 255), uchar(aa));
    };
    int n = 0;
    for (int band = 0; band < 3; band++) {
        if (band > 0) {   // стык: повторить последнюю вершину и первую новой полосы
            v[n] = v[n - 1];
            n++;
            put(n, rr[band], m_start, al[band]);
        }
        for (int i = 0; i <= steps; i++) {
            const double deg = m_start + m_sweep * i / steps;
            put(n, rr[band], deg, al[band]);
            put(n, rr[band + 1], deg, al[band + 1]);
        }
    }
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
