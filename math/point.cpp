#include "point.h"
#include <QPoint>
#include <QPointF>

// 实现层才包含 Qt 依赖，避免污染全局头文件
PointF PointF::fromQt(const QPointF& qp) {
    return { static_cast<float>(qp.x()), static_cast<float>(qp.y()) };
}

QPointF PointF::toQt() const {
    return QPointF(x, y);
}

Point Point::fromQt(const QPoint& qp) {
    return { qp.x(), qp.y() };
}

QPoint Point::toQt() const {
    return QPoint(x, y);
}
