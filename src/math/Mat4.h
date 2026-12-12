#pragma once

#include "math/Quaternion.h"
#include "math/Vec3.h"
#include <array>

//matriz 4x4 row-major com vetores coluna (M * v)
struct Mat4 {
    std::array<std::array<double, 4>, 4> m{};

    Mat4(); //identidade

    Mat4 operator*(const Mat4& o) const;
    Mat4 transpose() const;
    double determinant() const;
    Mat4 inverse() const;

    Point3 transformPoint(const Point3& p) const;  // w = 1
    Vec3 transformVector(const Vec3& v) const;     // w = 0

    //transformações
    static Mat4 identity();
    static Mat4 translation(double tx, double ty, double tz);
    static Mat4 translation(const Vec3& t);
    static Mat4 scale(double sx, double sy, double sz);

    static Mat4 rotationX(double radianos);
    static Mat4 rotationY(double radianos);
    static Mat4 rotationZ(double radianos);

    //rotação em eixo arbitrário via quaternion
    static Mat4 fromQuaternion(const Quaternion& q);
    static Mat4 rotationArbitraryAxis(const Point3& axisPoint,
                                      const Vec3& axisDir,
                                      double radians);

    //cisalhamento
    static Mat4 shear(double xy, double xz,
                      double yx, double yz,
                      double zx, double zy);

    //espelho em relação a um plano arbitrário
    static Mat4 mirrorArbitraryPlane(const Point3& planePoint,
                                     const Vec3& planeNormal);
};
