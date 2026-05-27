#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include "point.h"

#include <cmath>

// 宏定义常数以确保编译期可用
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif


namespace math {

// --- 基础常量 ---
constexpr float PI = 3.1415926535f;
constexpr float TWO_PI = 6.2831853071f;
constexpr float HALF_PI = 1.5707963267f;
constexpr float DEG_TO_RAD = PI / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI;

// --- 转换工具 ---
inline float toRad(float deg) { return deg * DEG_TO_RAD; }
inline float toDeg(float rad) { return rad * RAD_TO_DEG; }

// --- 距离计算 ---
// 提示：如果只是比较两个距离的大小，请优先使用 sqrDistance 以跳过 sqrt 运算
float distance(float x1, float y1, float x2, float y2);
float sqrDistance(float x1, float y1, float x2, float y2);

// 针对 Point/PointF 的重载（头文件仅使用前置声明或 inline）
float distance(const struct Point& p1, const struct Point& p2);
float distance(const struct PointF& p1, const struct PointF& p2);

// --- 角度计算 ---
float angle(float x1, float y1, float x2, float y2);
float angle(const struct PointF& p1, const struct PointF& p2);

PointF rotate(const PointF& p, float rad);

// --- 对数与指数 ---
inline float ln(float x)    { return std::log(x); }
inline float log10(float x) { return std::log10(x); }
inline float log(float base, float x) { return std::log(x) / std::log(base); }

// --- 数值限制与插值 ---
template<typename T>
inline T clamp(T val, T min, T max) {
    return (val < min) ? min : (val > max ? max : val);
}

inline float lerp(float start, float end, float t) {
    return start + t * (end - start);
}

} // namespace math

#endif
