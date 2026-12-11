// src/core/Material.h
#pragma once
#include "../math/Vec3.h"

struct Material {
    Color ka{0.1, 0.1, 0.1};
    Color kd{0.7, 0.7, 0.7};
    Color ks{0.5, 0.5, 0.5};
    double shininess = 32.0;
};