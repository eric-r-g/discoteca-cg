// src/math/Quaternion.h
#pragma once
#include "Mat4.h"
#include "Vec3.h"
#include <cmath>

struct Quaternion {
    double w, x, y, z;

    // Cria quatérnio unitário para rotação de angleRad em torno do eixo arbitrário 'axis'
    static Quaternion fromAxisAngle(const Vec3& axis, double angleRad) {
        Vec3 u = axis.normalized();
        double half = angleRad * 0.5;
        double s = std::sin(half);
        return {std::cos(half), u.x * s, u.y * s, u.z * s};
    }

    Mat4 toMat4() const {
        Mat4 r = Mat4::identity();
        r.m[0][0] = 1.0 - 2.0*(y*y + z*z);
        r.m[0][1] = 2.0*(x*y - w*z);
        r.m[0][2] = 2.0*(x*z + w*y);

        r.m[1][0] = 2.0*(x*y + w*z);
        r.m[1][1] = 1.0 - 2.0*(x*x + z*z);
        r.m[1][2] = 2.0*(y*z - w*x);

        r.m[2][0] = 2.0*(x*z - w*y);
        r.m[2][1] = 2.0*(y*z + w*x);
        r.m[2][2] = 1.0 - 2.0*(x*x + y*y);
        return r;
    }

    // Rotação em torno de um eixo arbitrário que passa por um ponto 'pivot'
    static Mat4 rotateAroundAxis(const Vec3& pivot, const Vec3& axis, double angleRad) {
        return Mat4::translate(pivot.x, pivot.y, pivot.z)
             * fromAxisAngle(axis, angleRad).toMat4()
             * Mat4::translate(-pivot.x, -pivot.y, -pivot.z);
    }
};