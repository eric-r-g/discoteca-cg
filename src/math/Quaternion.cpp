#include "math/Quaternion.h"

Quaternion Quaternion::fromAxisAngle(const Vec3& eixo, double radianos) {
    Vec3 u = eixo.normalized();
    if (u.lengthSquared() < 1e-12) {
        return Quaternion(1.0, 0.0, 0.0, 0.0);
    }

    double halfAngle = radianos * 0.5;
    double s = std::sin(halfAngle);
    double c = std::cos(halfAngle);

    return Quaternion(c, u.x * s, u.y * s, u.z * s);
}

double Quaternion::norm() const {
    return std::sqrt(w * w + x * x + y * y + z * z);
}

Quaternion Quaternion::normalized() const {
    double n = norm();
    if (n < 1e-12) {
        return Quaternion(1.0, 0.0, 0.0, 0.0);
    }
    double inv = 1.0 / n;
    return Quaternion(w * inv, x * inv, y * inv, z * inv);
}

Quaternion Quaternion::conjugate() const {
    return Quaternion(w, -x, -y, -z);
}

Quaternion Quaternion::inverse() const {
    double normSq = w * w + x * x + y * y + z * z;
    if (normSq < 1e-12) {
        return Quaternion(1.0, 0.0, 0.0, 0.0);
    }
    double inv = 1.0 / normSq;
    return Quaternion(w * inv, -x * inv, -y * inv, -z * inv);
}

Quaternion Quaternion::operator*(const Quaternion& q) const {
    return Quaternion(
        w * q.w - x * q.x - y * q.y - z * q.z,
        w * q.x + x * q.w + y * q.z - z * q.y,
        w * q.y - x * q.z + y * q.w + z * q.x,
        w * q.z + x * q.y - y * q.x + z * q.w
    );
}

Vec3 Quaternion::rotate(const Vec3& v) const {
    Quaternion q = normalized();
    Quaternion p(0.0, v.x, v.y, v.z);
    Quaternion res = q * p * q.conjugate();
    return Vec3(res.x, res.y, res.z);
}