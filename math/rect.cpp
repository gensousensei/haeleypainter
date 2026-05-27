#include "rect.h"
#include <QRect>
#include <QRectF>

// 以 RectF 为例，Rect 逻辑类似
bool RectF::intersects(const RectF& o) const {
    return !(left() > o.right() || right() < o.left() ||
             top() > o.bottom() || bottom() < o.top());
}

RectF RectF::intersected(const RectF& o) const {
    float l = left() > o.left() ? left() : o.left();
    float r = right() < o.right() ? right() : o.right();
    float t = top() > o.top() ? top() : o.top();
    float b = bottom() < o.bottom() ? bottom() : o.bottom();

    if (l >= r || t >= b) return {};
    return {l, t, r, b};
}

RectF RectF::moveCenter(PointF p) const {
    PointF c = center();
    float dx = p.x - c.x;
    float dy = p.y - c.y;
    return {x1 + dx, y1 + dy, x2 + dx, y2 + dy};
}

RectF RectF::moveCenter(PointF p, PointF& moved) const {
    PointF c = center();
    moved = {p.x - c.x, p.y - c.y};
    return {x1 + moved.x, y1 + moved.y, x2 + moved.x, y2 + moved.y};
}

RectF RectF::united(const RectF& a, const RectF& b) {
    if (a.isEmpty()) return b;
    if (b.isEmpty()) return a;
    return {
        a.left() < b.left() ? a.left() : b.left(),
        a.top() < b.top() ? a.top() : b.top(),
        a.right() > b.right() ? a.right() : b.right(),
        a.bottom() > b.bottom() ? a.bottom() : b.bottom()
    };
}
