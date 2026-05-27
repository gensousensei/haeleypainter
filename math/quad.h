#ifndef QUAD_H
#define QUAD_H

#include "point.h"
#include "rect.h"

// 内部极致性能工具
#define Q_MIN(a, b) ((a) < (b) ? (a) : (b))
#define Q_MAX(a, b) ((a) > (b) ? (a) : (b))
#define Q_ABS(x)    ((x) >= 0 ? (x) : -(x))

struct Quad {
    PointF p1, p2, p3, p4;

    // --- 构造函数 ---
    Quad() : p1(), p2(), p3(), p4() {}
    Quad(const PointF& a, const PointF& b, const PointF& c, const PointF& d)
        : p1(a), p2(b), p3(c), p4(d) {}

    // 静态工厂
    static Quad fromRect(const RectF& r) {
        return Quad(r.topLeft(), {r.right(), r.top()}, r.bottomRight(), {r.left(), r.bottom()});
    }

    // --- 核心几何属性 ---

    RectF getBoundingRect() const {
        float minX = Q_MIN(Q_MIN(p1.x, p2.x), Q_MIN(p3.x, p4.x));
        float minY = Q_MIN(Q_MIN(p1.y, p2.y), Q_MIN(p3.y, p4.y));
        float maxX = Q_MAX(Q_MAX(p1.x, p2.x), Q_MAX(p3.x, p4.x));
        float maxY = Q_MAX(Q_MAX(p1.y, p2.y), Q_MAX(p3.y, p4.y));
        return RectF(minX, minY, maxX, maxY);
    }

    float area() const {
        // 使用行列式叉积公式计算（Shoelace Formula）
        auto cross = [](const PointF& a, const PointF& b) { return a.x * b.y - a.y * b.x; };
        float a = cross(p1, p2) + cross(p2, p3) + cross(p3, p4) + cross(p4, p1);
        return Q_ABS(a) * 0.5f;
    }

    // --- 逻辑判断 ---

    // 判断点是否在四边形内部
    // 算法：对于简单四边形，如果点落在由边分割的四个半平面内侧，则在内。
    bool contains(const PointF& p) const {
        auto cross = [](const PointF& a, const PointF& b, const PointF& pt) {
            return (b.x - a.x) * (pt.y - a.y) - (b.y - a.y) * (pt.x - a.x);
        };

        float d1 = cross(p1, p2, p);
        float d2 = cross(p2, p3, p);
        float d3 = cross(p3, p4, p);
        float d4 = cross(p4, p1, p);

        // 检查点是否在所有边的同一侧（考虑顺时针或逆时针排列）
        bool has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0) || (d4 < 0);
        bool has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0) || (d4 > 0);

        // 如果既没有正号也没有负号（全为0），说明点在边或顶点上。
        // 这里返回 !(has_neg && has_pos) 表示点在凸四边形内部或边缘。
        return !(has_neg && has_pos);
    }
      //凸多边形
    bool isConvex() const {
        /*
        auto cross = [](const PointF& a, const PointF& b, const PointF& c) {
            return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (p.x - a.x); // 此处修正逻辑见下
        };
        */
        // 修正后的叉积逻辑
        auto cp = [](const PointF& a, const PointF& b, const PointF& c) {
            return (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        };
        float c1 = cp(p1, p2, p3);
        float c2 = cp(p2, p3, p4);
        float c3 = cp(p3, p4, p1);
        float c4 = cp(p4, p1, p2);
        return ((c1 > 0 && c2 > 0 && c3 > 0 && c4 > 0) || (c1 < 0 && c2 < 0 && c3 < 0 && c4 < 0));
    }

    bool isValid() const {
        auto cp = [](const PointF& a, const PointF& b, const PointF& c) {
            float val = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
            return (val > 1e-6f || val < -1e-6f);
        };
        return cp(p1, p2, p3) && cp(p2, p3, p4) && cp(p3, p4, p1) && cp(p4, p1, p2);
    }

    // --- 变换 ---
    Quad translated(PointF offset) const {
        return {p1 + offset, p2 + offset, p3 + offset, p4 + offset};
    }
};

#endif // GEOMETRY_QUAD_HPP
