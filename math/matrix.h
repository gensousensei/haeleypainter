#ifndef GEOMETRY_MATRIX_H
#define GEOMETRY_MATRIX_H

class Point;
class PointF;
class Quad;

class Matrix {
public:
    // 使用一维数组存储 3x3 矩阵 (行主序)
    float m[9];

    Matrix();
    Matrix(float m00, float m01, float m02,
           float m10, float m11, float m12,
           float m20, float m21, float m22);

    // 基础操作
    float operator()(int row, int col) const { return m[row * 3 + col]; }
    float& operator()(int row, int col) { return m[row * 3 + col]; }

    // 静态工厂 (命名优化)
    static Matrix makeIdentity();
    static Matrix makeTranslate(float tx, float ty);
    static Matrix makeTranslate(const PointF& t);
    static Matrix makeScale(float sx, float sy);
    static Matrix makeRotate(float radians);
    static Matrix makeRotateDeg(float degrees);
    static Matrix makeShear(float shx, float shy);
    static Matrix makeRotateAround(float degrees, float px, float py);
    static Matrix makeFlip(bool flipX, bool flipY);
    static Matrix makeHomography(const Quad &src, const Quad &dst);

    // 矩阵运算
    Matrix operator*(const Matrix& other) const;
    Matrix& operator*=(const Matrix& other);
    Matrix inverted() const;

    // 点/图形变换 (区分投影变换与仿射变换)
    void transform(float x, float y, float* tx, float* ty) const;
    void transformAffine(float x, float y, float* tx, float* ty) const;

    Point  mapPoint(const Point& p) const;
    PointF mapPoint(const PointF& p) const;
    Point  mapPointAffine(const Point& p) const;
    PointF mapPointAffine(const PointF& p) const;
    Quad   mapQuadAffine(const Quad& q) const;

    // 插值与分解
    static void decomposeAffine(const Matrix& mat, float* trans, float* rot, float* scale);
    static Matrix recompose(float tx, float ty, float rotRad, float sx, float sy);
    static Matrix lerp(const Matrix& a, const Matrix& b, float t);
    static Matrix slerp(const Matrix& a, const Matrix& b, float t);

};

#endif
