#pragma once

#include "core/Material.h"
#include "math/Ray.h"
#include <limits>
#include <memory>

class Object;

struct HitRecord {
    double t = std::numeric_limits<double>::infinity();
    Point3 point; //ponto de interseção no mundo
    Vec3 normal; //normal unitária voltada contra o raio
    Vec2 uv; //coordenadas de textura

    bool frontFace = true;
    std::shared_ptr<Material> material;
    Object* object = nullptr; //usado pelo Pick interativo

    bool hit() const { return object != nullptr; }

    void setFaceNormal(const Ray& ray, const Vec3& outwardUnitNormal) {
        frontFace = Vec3::dot(ray.direcao, outwardUnitNormal) < 0.0;
        normal = frontFace ? outwardUnitNormal : -outwardUnitNormal;
    }
};