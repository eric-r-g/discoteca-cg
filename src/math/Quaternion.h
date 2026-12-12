#pragma once

#include "math/Vec3.h"

//quatérnio unitário -> rotação em torno de eixo arbitrário
struct Quaternion {
    double w = 1.0, x = 0.0, y = 0.0, z = 0.0;

    Quaternion(double w_, double x_, double y_, double z_)
        : w(w_), x(x_), y(y_), z(z_) {}

    //criar a partir de eixo unitario e angulo em radianos
    static Quaternion fromAxisAngle(const Vec3& eixo, double radianos);

    double norm() const;
    Quaternion normalized() const;
    Quaternion conjugate() const;
    Quaternion inverse() const;

    Quaternion operator*(const Quaternion& q) const;

    Vec3 rotate(const Vec3& v) const;
};