#include "matrix.h"
#include "point.h"
#include "quad.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

Matrix::Matrix() {
    m[0] = 1; m[1] = 0; m[2] = 0;
    m[3] = 0; m[4] = 1; m[5] = 0;
    m[6] = 0; m[7] = 0; m[8] = 1;
}

Matrix::Matrix(float m00, float m01, float m02,
               float m10, float m11, float m12,
               float m20, float m21, float m22) {
    m[0] = m00; m[1] = m01; m[2] = m02;
    m[3] = m10; m[4] = m11; m[5] = m12;
    m[6] = m20; m[7] = m21; m[8] = m22;
}

Matrix Matrix::makeIdentity() { return Matrix(); }

Matrix Matrix::makeTranslate(float tx, float ty) {
    return Matrix(1, 0, tx, 0, 1, ty, 0, 0, 1);
}

Matrix Matrix::makeTranslate(const PointF& t) { return makeTranslate(t.x, t.y); }

Matrix Matrix::makeScale(float sx, float sy) {
    return Matrix(sx, 0, 0, 0, sy, 0, 0, 0, 1);
}

Matrix Matrix::makeRotate(float rad) {
    float c = std::cos(rad);
    float s = std::sin(rad);
    return Matrix(c, -s, 0, s, c, 0, 0, 0, 1);
}

Matrix Matrix::makeRotateDeg(float deg) { return makeRotate(deg * M_PI / 180.0f); }

Matrix Matrix::makeShear(float shx, float shy) {
    return Matrix(1, shx, 0, shy, 1, 0, 0, 0, 1);
}

Matrix Matrix::makeFlip(bool flipX, bool flipY) {
    return Matrix(flipX ? -1.0f : 1.0f, 0, 0,
                  0, flipY ? -1.0f : 1.0f, 0,
                  0, 0, 1);
}

Matrix Matrix::makeRotateAround(float deg, float px, float py) {
    return makeTranslate(px, py) * makeRotateDeg(deg) * makeTranslate(-px, -py);
}

Matrix Matrix::makeHomography(const Quad& src, const Quad& dst) {
    // 源点与目标点数组化，方便循环
    PointF s[4] = { src.p1, src.p2, src.p3, src.p4 };
    PointF d[4] = { dst.p1, dst.p2, dst.p3, dst.p4 };

    // 建立 8x8 矩阵 A 和 8x1 向量 B (Ah = B)
    double A[8][8] = {0};
    double B[8] = {0};

    for (int i = 0; i < 4; ++i) {
        A[i*2][0] = s[i].x;  A[i*2][1] = s[i].y;  A[i*2][2] = 1;
        A[i*2][3] = 0;       A[i*2][4] = 0;       A[i*2][5] = 0;
        A[i*2][6] = -s[i].x * d[i].x;  A[i*2][7] = -s[i].y * d[i].x;
        B[i*2] = d[i].x;

        A[i*2+1][0] = 0;       A[i*2+1][1] = 0;       A[i*2+1][2] = 0;
        A[i*2+1][3] = s[i].x;  A[i*2+1][4] = s[i].y;  A[i*2+1][5] = 1;
        A[i*2+1][6] = -s[i].x * d[i].y;  A[i*2+1][7] = -s[i].y * d[i].y;
        B[i*2+1] = d[i].y;
    }

    // --- 高斯消元法求解 (Gaussian Elimination) ---
    for (int i = 0; i < 8; ++i) {
        // 寻找主元
        int pivot = i;
        for (int j = i + 1; j < 8; ++j) {
            if (std::abs(A[j][i]) > std::abs(A[pivot][i])) pivot = j;
        }

        // 交换行
        for (int j = 0; j < 8; ++j) std::swap(A[i][j], A[pivot][j]);
        std::swap(B[i], B[pivot]);

        if (std::abs(A[i][i]) < 1e-10) return Matrix::makeIdentity(); // 奇异矩阵

        // 消元
        for (int j = i + 1; j < 8; ++j) {
            double factor = A[j][i] / A[i][i];
            B[j] -= factor * B[i];
            for (int k = i; k < 8; ++k) A[j][k] -= factor * A[i][k];
        }
    }

    // 回代求解
    float h[8];
    for (int i = 7; i >= 0; --i) {
        double sum = 0;
        for (int j = i + 1; j < 8; ++j) sum += A[i][j] * h[j];
        h[i] = (float)((B[i] - sum) / A[i][i]);
    }

    return Matrix(h[0], h[1], h[2],
                  h[3], h[4], h[5],
                  h[6], h[7], 1.0f);
}

Matrix Matrix::operator*(const Matrix& o) const {
    return Matrix(
        m[0]*o.m[0] + m[1]*o.m[3] + m[2]*o.m[6], m[0]*o.m[1] + m[1]*o.m[4] + m[2]*o.m[7], m[0]*o.m[2] + m[1]*o.m[5] + m[2]*o.m[8],
        m[3]*o.m[0] + m[4]*o.m[3] + m[5]*o.m[6], m[3]*o.m[1] + m[4]*o.m[4] + m[5]*o.m[7], m[3]*o.m[2] + m[4]*o.m[5] + m[5]*o.m[8],
        m[6]*o.m[0] + m[7]*o.m[3] + m[8]*o.m[6], m[6]*o.m[1] + m[7]*o.m[4] + m[8]*o.m[7], m[6]*o.m[2] + m[7]*o.m[5] + m[8]*o.m[8]
    );
}


Matrix& Matrix::operator*=(const Matrix& other) {
    *this = *this * other;
    return *this;
}

Matrix Matrix::inverted() const {
    float det = m[0] * (m[4]*m[8] - m[5]*m[7]) - m[1] * (m[3]*m[8] - m[5]*m[6]) + m[2] * (m[3]*m[7] - m[4]*m[6]);
    if (std::abs(det) < 1e-6f) return Matrix();
    float invDet = 1.0f / det;
    return Matrix(
        (m[4]*m[8] - m[5]*m[7]) * invDet, -(m[1]*m[8] - m[2]*m[7]) * invDet,  (m[1]*m[5] - m[2]*m[4]) * invDet,
       -(m[3]*m[8] - m[5]*m[6]) * invDet,  (m[0]*m[8] - m[2]*m[6]) * invDet, -(m[0]*m[5] - m[2]*m[3]) * invDet,
        (m[3]*m[7] - m[4]*m[6]) * invDet, -(m[0]*m[7] - m[1]*m[6]) * invDet,  (m[0]*m[4] - m[1]*m[3]) * invDet
    );
}

// 投影变换：包含 w 分量除法（适用于透视/投影矩阵）
PointF Matrix::mapPoint(const PointF& p) const {
    // 将矩阵元素加载到局部变量（寄存器），避免 9 次内存寻址
    const float m0 = m[0], m1 = m[1], m2 = m[2];
    const float m3 = m[3], m4 = m[4], m5 = m[5];
    const float m6 = m[6], m7 = m[7], m8 = m[8];

    const float px = p.x;
    const float py = p.y;

    // 计算齐次坐标分量 w
    float w = m6 * px + m7 * py + m8;

    // 快速除零检查与倒数计算
    float invW = (std::abs(w) > 1e-7f) ? (1.0f / w) : 1.0f;

    return PointF(
        (m0 * px + m1 * py + m2) * invW,
        (m3 * px + m4 * py + m5) * invW
    );
}

PointF Matrix::mapPointAffine(const PointF& p) const {
    // 仅加载前两行，仿射变换下第三行固定为 [0, 0, 1]
    const float m0 = m[0], m1 = m[1], m2 = m[2];
    const float m3 = m[3], m4 = m[4], m5 = m[5];

    const float px = p.x;
    const float py = p.y;

    return PointF(
        m0 * px + m1 * py + m2,
        m3 * px + m4 * py + m5
    );
}

Point Matrix::mapPointAffine(const Point& p) const {
    const float m0 = m[0], m1 = m[1], m2 = m[2];
    const float m3 = m[3], m4 = m[4], m5 = m[5];

    // 直接在寄存器中完成计算并调用 fast_round
    return Point(
        fast_round(m0 * p.x + m1 * p.y + m2),
        fast_round(m3 * p.x + m4 * p.y + m5)
    );
}

Quad Matrix::mapQuadAffine(const Quad& q) const {
    const float m0 = m[0], m1 = m[1], m2 = m[2];
    const float m3 = m[3], m4 = m[4], m5 = m[5];

    // 一次性展开四个点的计算，最大化 CPU 流水线效率
    return Quad(
        PointF(m0 * q.p1.x + m1 * q.p1.y + m2, m3 * q.p1.x + m4 * q.p1.y + m5),
        PointF(m0 * q.p2.x + m1 * q.p2.y + m2, m3 * q.p2.x + m4 * q.p2.y + m5),
        PointF(m0 * q.p3.x + m1 * q.p3.y + m2, m3 * q.p3.x + m4 * q.p3.y + m5),
        PointF(m0 * q.p4.x + m1 * q.p4.y + m2, m3 * q.p4.x + m4 * q.p4.y + m5)
    );
}

Point Matrix::mapPoint(const Point& p) const {
    float tx, ty;
    transform(static_cast<float>(p.x), static_cast<float>(p.y), &tx, &ty);
    return Point(fast_round(tx), fast_round(ty));
}


void Matrix::transform(float x, float y, float* tx, float* ty) const {
    float w = m[6] * x + m[7] * y + m[8];
    // 防御除零：若 w 趋近于 0，通常保持原值或设为 0
    float invW = (std::abs(w) > 1e-7f) ? 1.0f / w : 1.0f;
    *tx = (m[0] * x + m[1] * y + m[2]) * invW;
    *ty = (m[3] * x + m[4] * y + m[5]) * invW;
}

void Matrix::transformAffine(float x, float y, float* tx, float* ty) const {
    *tx = m[0]*x + m[1]*y + m[2];
    *ty = m[3]*x + m[4]*y + m[5];
}


// 线性插值辅助函数
static inline float flerp(float a, float b, float t) { return a + (b - a) * t; }

void Matrix::decomposeAffine(const Matrix& mat, float* trans, float* rot, float* scale) {
    trans[0] = mat.m[2]; trans[1] = mat.m[5];
    scale[0] = std::sqrt(mat.m[0]*mat.m[0] + mat.m[1]*mat.m[1]);
    scale[1] = std::sqrt(mat.m[3]*mat.m[3] + mat.m[4]*mat.m[4]);
    rot[0]   = std::atan2(mat.m[3], mat.m[0]);
}

Matrix Matrix::recompose(float tx, float ty, float rot, float sx, float sy) {
    float c = std::cos(rot), s = std::sin(rot);
    return Matrix(c*sx, -s*sy, tx, s*sx, c*sy, ty, 0, 0, 1);
}

// 线性插值：直接对分解后的参数进行 Lerp
Matrix Matrix::lerp(const Matrix& a, const Matrix& b, float t) {
    float ta[2], ra[1], sa[2], tb[2], rb[1], sb[2];
    decomposeAffine(a, ta, ra, sa);
    decomposeAffine(b, tb, rb, sb);

    return recompose(
        flerp(ta[0], tb[0], t),
        flerp(ta[1], tb[1], t),
        flerp(ra[0], rb[0], t),
        flerp(sa[0], sb[0], t),
        flerp(sa[1], sb[1], t)
    );
}

Matrix Matrix::slerp(const Matrix& a, const Matrix& b, float t) {
    float ta[2], ra[1], sa[2], tb[2], rb[1], sb[2];
    decomposeAffine(a, ta, ra, sa);
    decomposeAffine(b, tb, rb, sb);
    float angleDiff = std::fmod(rb[0] - ra[0] + M_PI, M_PI * 2.0f) - M_PI;
    return recompose(flerp(ta[0], tb[0], t), flerp(ta[1], tb[1], t), ra[0] + angleDiff * t, flerp(sa[0], sb[0], t), flerp(sa[1], sb[1], t));
}
