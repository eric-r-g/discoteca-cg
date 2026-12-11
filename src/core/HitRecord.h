// src/core/HitRecord.h
#pragma once
#include "../math/Vec3.h"

class Object;

struct HitRecord {
    double t = 0.0;
    Vec3 point;
    Vec3 normal;
    double u = 0.0, v = 0.0; // coordenadas de textura
    const Object* object = nullptr;
};