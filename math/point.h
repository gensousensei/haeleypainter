#ifndef POINT_H
#define POINT_H

// 仅在实现层引用必要的转换头文件，头文件保持最小化
class QPoint;
class QPointF;

// 基础工具函数：实现更稳健的四舍五入
inline int fast_round(float f) {
    return (f > 0.0f) ? static_cast<int>(f + 0.5f) : static_cast<int>(f - 0.5f);
}

// --- 浮点点坐标 ---
struct PointF {
    float x;
    float y;

    PointF() : x(0.0f), y(0.0f) {}
    PointF(float x_, float y_) : x(x_), y(y_) {}

    // 静态工厂：从 Qt 类型转换
    static PointF fromQt(const QPointF& qp);
    QPointF toQt() const;

    // 基础运算
    PointF operator+(const PointF& o) const { return {x + o.x, y + o.y}; }
    PointF operator-(const PointF& o) const { return {x - o.x, y - o.y}; }
    PointF operator*(float factor)    const { return {x * factor, y * factor}; }
    PointF operator/(float div)       const {
        return (div != 0.0f) ? PointF{x / div, y / div} : PointF{0, 0};
    }

    PointF& operator+=(const PointF& o) { x += o.x; y += o.y; return *this; }
    PointF& operator-=(const PointF& o) { x -= o.x; y -= o.y; return *this; }

    // 比较运算（使用 epsilon 避免浮点误差）
    bool operator==(const PointF& o) const {
        auto abs_f = [](float a) { return a < 0 ? -a : a; };
        return abs_f(x - o.x) < 1e-6f && abs_f(y - o.y) < 1e-6f;
    }
    bool operator!=(const PointF& o) const { return !(*this == o); }
};

// --- 整数点坐标 ---
struct Point {
    int x;
    int y;

    Point() : x(0), y(0) {}
    Point(int x_, int y_) : x(x_), y(y_) {}

    // 静态工厂：显式转换
    static Point fromQt(const QPoint& qp);
    static Point fromFloat(const PointF& pf) {
        return { fast_round(pf.x), fast_round(pf.y) };
    }

    QPoint toQt() const;

    // 基础运算
    Point operator+(const Point& o) const { return {x + o.x, y + o.y}; }
    Point operator-(const Point& o) const { return {x - o.x, y - o.y}; }
    Point operator*(float factor)    const { return {fast_round(x * factor), fast_round(y * factor)}; }

    Point& operator+=(const Point& o) { x += o.x; y += o.y; return *this; }
    Point& operator-=(const Point& o) { x -= o.x; y -= o.y; return *this; }

    bool operator==(const Point& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Point& o) const { return !(*this == o); }
};

#endif
