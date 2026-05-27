#include "math_utils.h"

namespace math {

// 平方距离：性能极高，适合用于距离判定（如 distance < R*R）
float sqrDistance(float x1, float y1, float x2, float y2) {
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    return dx * dx + dy * dy;
}

float distance(float x1, float y1, float x2, float y2) {
    return std::sqrt(sqrDistance(x1, y1, x2, y2));
}

float distance(const Point& p1, const Point& p2) {
    return distance(static_cast<float>(p1.x), static_cast<float>(p1.y),
                    static_cast<float>(p2.x), static_cast<float>(p2.y));
}

float distance(const PointF& p1, const PointF& p2) {
    return distance(p1.x, p1.y, p2.x, p2.y);
}

float angle(float x1, float y1, float x2, float y2) {
    // 自动处理 dx, dy 为 0 的情况
    return std::atan2(y2 - y1, x2 - x1);
}

float angle(const PointF& p1, const PointF& p2) {
    return std::atan2(p2.y - p1.y, p2.x - p1.x);
}

// 将点 p 绕原点旋转 rad 弧度
PointF rotate(const PointF& p, float rad) {
    float s = std::sin(rad);
    float c = std::cos(rad);
    return { p.x * c - p.y * s, p.x * s + p.y * c };
}

} // namespace math
