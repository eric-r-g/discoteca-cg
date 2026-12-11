// src/math/Vec3.h
#pragma once
#include <cmath>

struct Vec3 {
    double x = 0, y = 0, z = 0;

    Vec3() = default;
    Vec3(double x, double y, double z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vec3 operator-(const Vec3& v) const { return {x - v.x, y - v.y, z - v.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator*(const Vec3& v) const { return {x * v.x, y * v.y, z * v.z}; } // produto componente a componente (cores)
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }

    double dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }

    Vec3 cross(const Vec3& v) const {
        return {
            y * v.z - z * v.y,
            z * v.x - x * v.z,
            x * v.y - y * v.x
        };
    }

    double lengthSquared() const { return dot(*this); }
    double length() const { return std::sqrt(lengthSquared()); }

    Vec3 normalized() const {
        double len = length();
        return (len > 1e-12) ? (*this / len) : Vec3(0, 0, 0);
    }
};

inline Vec3 operator*(double s, const Vec3& v) { return v * s; }
using Color = Vec3;