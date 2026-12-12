#include "Vec3.h"
#include <algorithm>

using namespace std;

Vec3 Vec3::operator+(const Vec3& v) const {
    return Vec3(x + v.x, y + v.y, z + v.z);
}

Vec3 Vec3::operator-(const Vec3& v) const {
    return Vec3(x - v.x, y - v.y, z - v.z);
}

Vec3 Vec3::operator-() const {
    return Vec3(-x, -y, -z);
}

Vec3 Vec3::operator*(double s) const {
    return Vec3(x * s, y * s, z * s);
}

Vec3 Vec3::operator*(const Vec3& v) const {
    return Vec3(x * v.x, y * v.y, z * v.z);
}

Vec3 Vec3::operator/(double s) const {
    double inv = 1.0 / s;
    return Vec3(x * inv, y * inv, z * inv);
}

Vec3& Vec3::operator+=(const Vec3& v) {
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

Vec3& Vec3::operator-=(const Vec3& v) {
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

Vec3& Vec3::operator*=(double s) {
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

Vec3& Vec3::operator/=(double s) {
    double inv = 1.0 / s;
    x *= inv;
    y *= inv;
    z *= inv;
    return *this;
}

double Vec3::lengthSquared() const {
    return x * x + y * y + z * z;
}

double Vec3::length() const {
    return sqrt(lengthSquared());
}

Vec3 Vec3::normalized() const {
    double len = length();
    if (len < 1e-12) {
        return Vec3(0.0, 0.0, 0.0);
    }
    return *this / len;
}

double Vec3::dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Vec3::cross(const Vec3& a, const Vec3& b) {
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

//assume incidente apontando em direcao a superficie e normal unitaria
Vec3 Vec3::reflect(const Vec3& incidente, const Vec3& normal) {
    return incidente - normal * (2.0 * dot(incidente, normal));
}

Vec3 Vec3::clamp(const Vec3& v, double minVal, double maxVal) {
    return Vec3(
        std::clamp(v.x, minVal, maxVal),
        std::clamp(v.y, minVal, maxVal),
        std::clamp(v.z, minVal, maxVal)
    );
}

Vec3 Vec3::minimo(const Vec3& a, const Vec3& b) {
    return Vec3(
        min(a.x, b.x),
        min(a.y, b.y),
        min(a.z, b.z)
    );
}

Vec3 Vec3::maximo(const Vec3& a, const Vec3& b) {
    return Vec3(
        max(a.x, b.x),
        max(a.y, b.y),
        max(a.z, b.z)
    );
}