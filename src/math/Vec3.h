#pragma once
#include <cmath>

struct Vec2 {
    double u = 0.0;
    double v = 0.0;

    constexpr Vec2() = default;
    constexpr Vec2(double u_, double v_) : u(u_), v(v_) {}
};

struct Vec3 {
    double x = 0, y = 0, z = 0;

    Vec3() = default;
    Vec3(double x, double y, double z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const;
    Vec3 operator-(const Vec3& v) const;
    Vec3 operator-() const;
    Vec3 operator*(double s) const;
    Vec3 operator*(const Vec3& v) const;
    Vec3 operator/(double s) const;

    Vec3& operator+=(const Vec3& v);
    Vec3& operator-=(const Vec3& v);
    Vec3& operator*=(double s);
    Vec3& operator/=(double s);

    double length() const;
    double lengthSquared() const;
    Vec3 normalized() const;

    static double dot(const Vec3& a, const Vec3& b);
    static Vec3 cross(const Vec3& a, const Vec3& b);
    static Vec3 reflect(const Vec3& incidente, const Vec3& normal);
    static Vec3 clamp(const Vec3& v, double minVal = 0.0, double maxVal = 1.0);
    static Vec3 minimo(const Vec3& a, const Vec3& b);
    static Vec3 maximo(const Vec3& a, const Vec3& b);
};

inline Vec3 operator*(double s, const Vec3& v) { return v * s; }

using Point3 = Vec3;
using Color = Vec3;