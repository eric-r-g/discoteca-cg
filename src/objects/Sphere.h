// src/objects/Sphere.h
#pragma once
#include "Object.h"
#include <cmath>

const double pi = acos(-1);

class Sphere : public Object {
public:
    Sphere(const std::string& name, const Material& mat) : Object(name, mat) {}

    // Esfera canônica: centro (0,0,0), raio 1
    bool intersect(const Ray& worldRay, double tMin, double tMax, HitRecord& rec) const override {
        Ray local = toLocalRay(worldRay);

        double a = local.dir.dot(local.dir);
        double h = local.origin.dot(local.dir);
        double c = local.origin.dot(local.origin) - 1.0;
        double disc = h * h - a * c;
        if (disc < 0.0) return false;

        double sqrtD = std::sqrt(disc);
        double t = (-h - sqrtD) / a;
        if (t < tMin || t > tMax) {
            t = (-h + sqrtD) / a;
            if (t < tMin || t > tMax) return false;
        }

        Vec3 localHit = local.at(t);
        rec.t = t;
        rec.point = worldRay.at(t);
        rec.normal = toWorldNormal(localHit, worldRay.dir);
        rec.u = 0.5 + std::atan2(localHit.z, localHit.x) / (2.0 * pi);
        rec.v = 0.5 - std::asin(std::clamp(localHit.y, -1.0, 1.0)) / pi;
        rec.object = this;
        return true;
    }
};