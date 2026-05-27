#ifndef RECT_H
#define RECT_H

#include "point.h"

// 前置声明减少头文件依赖
class QRect;
class QRectF;

struct RectF {
    float x1, y1, x2, y2;

    RectF() : x1(0), y1(0), x2(0), y2(0) {}
    RectF(float left, float top, float right, float bottom)
        : x1(left), y1(top), x2(right), y2(bottom) {}
    RectF(const PointF& p1, const PointF& p2)
        : x1(p1.x), y1(p1.y), x2(p2.x), y2(p2.y) {}

    // 静态工厂
    static RectF fromQt(const QRectF& qr);
    static RectF fromLTWH(float l, float t, float w, float h) { return {l, t, l + w, t + h}; }
    QRectF toQt() const;

    // 基础属性
    float left()   const { return x1 < x2 ? x1 : x2; }
    float top()    const { return y1 < y2 ? y1 : y2; }
    float right()  const { return x1 < x2 ? x2 : x1; }
    float bottom() const { return y1 < y2 ? y2 : y1; }
    float width()  const { return right() - left(); }
    float height() const { return bottom() - top(); }
    PointF size()  const { return {width(), height()}; }
    PointF center() const { return {(x1 + x2) * 0.5f, (y1 + y2) * 0.5f}; }

    bool isEmpty() const { return x1 >= x2 || y1 >= y2; }
    bool contains(const PointF& p) const {
        return p.x >= left() && p.x <= right() && p.y >= top() && p.y <= bottom();
    }
    bool contains(const RectF& o) const {
        if (isEmpty() || o.isEmpty()) return false;
        return o.left() >= left() && o.right() <= right() &&
                o.top() >= top() && o.bottom() <= bottom();
    }
    // 几何运算
    bool intersects(const RectF& o) const;
    RectF intersected(const RectF& o) const;
    static RectF united(const RectF& a, const RectF& b);

    // 变换
    RectF translated(PointF p) const { return {x1 + p.x, y1 + p.y, x2 + p.x, y2 + p.y}; }
    RectF adjusted(float dl, float dt, float dr, float db) const { return {x1 + dl, y1 + dt, x2 + dr, y2 + db}; }

    RectF moveCenter(PointF p) const;
    RectF moveCenter(PointF p, PointF& offset) const;

    // 顶点
    PointF topLeft()     const { return {left(), top()}; }
    PointF bottomRight() const { return {right(), bottom()}; }
};

struct Rect {
    int x1, y1, x2, y2;

    Rect() : x1(0), y1(0), x2(0), y2(0) {}
    Rect(int left, int top, int right, int bottom)
        : x1(left), y1(top), x2(right), y2(bottom) {}
    Rect(const Point& p1, const Point& p2)
        : x1(p1.x), y1(p1.y), x2(p2.x), y2(p2.y) {}
    Rect(const Point& topLeft, int w, int h)
        : x1(topLeft.x), y1(topLeft.y), x2(topLeft.x + w), y2(topLeft.y + h) {}

    static Rect fromQt(const QRect& qr);
    static Rect fromFloat(const RectF& rf) {
        return { fast_round(rf.x1), fast_round(rf.y1), fast_round(rf.x2), fast_round(rf.y2) };
    }
    QRect toQt() const;

    int left()   const { return x1 < x2 ? x1 : x2; }
    int top()    const { return y1 < y2 ? y1 : y2; }
    int right()  const { return x1 < x2 ? x2 : x1; }
    int bottom() const { return y1 < y2 ? y2 : y1; }
    int width()  const { return right() - left(); }
    int height() const { return bottom() - top(); }
    Point size()  const { return {width(), height()}; }
    Point center() const { return {(x1 + x2) / 2, (y1 + y2) / 2}; }

    bool isEmpty() const { return x1 >= x2 || y1 >= y2; }
    bool contains(const Point& p) const {
        return p.x >= left() && p.x <= right() && p.y >= top() && p.y <= bottom();
    }
    bool contains(const Rect& o) const {
        if (isEmpty() || o.isEmpty()) return false;
        return o.left() >= left() && o.right() <= right() &&
                o.top() >= top() && o.bottom() <= bottom();
    }

    bool intersects(const Rect& o) const;
    Rect intersected(const Rect& o) const;
    static Rect united(const Rect& a, const Rect& b);

    Rect translated(Point p) const { return {x1 + p.x, y1 + p.y, x2 + p.x, y2 + p.y}; }
    Rect adjusted(int dl, int dt, int dr, int db) const { return {x1 + dl, y1 + dt, x2 + dr, y2 + db}; }

    Rect moveCenter(Point p) const;
};

#endif
