// src/objects/Object.h
#pragma once
#include "../core/HitRecord.h"
#include "../core/Material.h"
#include "../math/Mat4.h"
#include "../math/Ray.h"
#include <string>

class Object {
public:
    std::string name;
    Material material;
    bool castsShadow = true; // Defina false no globo de luz

    Mat4 M = Mat4::identity();
    Mat4 M_inv = Mat4::identity();
    Mat4 M_inv_T = Mat4::identity();

    Object(std::string name, Material mat) : name(std::move(name)), material(mat) {}
    virtual ~Object() = default;

    void setTransform(const Mat4& transform) {
        M = transform;
        M_inv = M.inverse();
        M_inv_T = M_inv.transpose();
    }

    // Interseção no espaço do mundo (delega para a primitiva canônica)
    virtual bool intersect(const Ray& worldRay, double tMin, double tMax, HitRecord& rec) const = 0;

protected:
    Ray toLocalRay(const Ray& worldRay) const {
        return Ray(M_inv.transformPoint(worldRay.origin),
                   M_inv.transformVector(worldRay.dir));
    }

    Vec3 toWorldNormal(const Vec3& localNormal, const Vec3& worldRayDir) const {
        Vec3 n = M_inv_T.transformVector(localNormal).normalized();
        return (n.dot(worldRayDir) > 0.0) ? -n : n;
    }
};