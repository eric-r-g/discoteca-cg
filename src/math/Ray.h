#pragma once

#include "math/Vec3.h"

struct Ray {
    Point3 origem;
    Vec3 direcao;

    constexpr Ray() = default;
    constexpr Ray(const Point3& origem_, const Vec3& direcao_)
        : origem(origem_), direcao(direcao_) {}

    Point3 at(double t) const {
        return origem + direcao * t;
    }
};