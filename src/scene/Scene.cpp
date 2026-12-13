#include "Scene.h"

#include <limits>
#include <utility>

void Scene::addObject(std::shared_ptr<Object> object) {
    if (object) {
        objects_.push_back(std::move(object));
    }
}

void Scene::addLight(const Light& light) {
    lights_.push_back(light);
}

void Scene::clear() {
    objects_.clear();
    lights_.clear();
}

bool Scene::intersect(const Ray& ray, double tMin, double tMax, HitRecord& closestHit) const {
    bool hitAnything = false;
    double closestSoFar = tMax;
    HitRecord tempHit;

    for (const auto& obj : objects_) {
        if (!obj || !obj->isVisible()) {
            continue;
        }

        if (obj->intersect(ray, tMin, closestSoFar, tempHit)) {
            hitAnything = true;
            closestSoFar = tempHit.t;
            closestHit = tempHit;
        }
    }

    return hitAnything;
}

bool Scene::isOccluded(const Ray& shadowRay, double maxDistance) const {
    constexpr double kShadowTMin = 1e-5;
    HitRecord tempHit;

    for (const auto& obj : objects_) {
        if (!obj || !obj->isVisible() || !obj->castsShadow()) {
            continue;
        }

        if (obj->intersect(shadowRay, kShadowTMin, maxDistance, tempHit)) {
            return true; // saída imediata ao encontrar qualquer bloqueio
        }
    }

    return false;
}

bool Scene::validateFirstOctant(Point3* outMinCorner) const {
    if (objects_.empty()) {
        if (outMinCorner != nullptr) {
            *outMinCorner = Point3{0.0, 0.0, 0.0};
        }
        return true;
    }

    const double inf = std::numeric_limits<double>::infinity();
    Point3 minCorner{inf, inf, inf};
    bool hasValidObject = false;

    for (const auto& obj : objects_) {
        if (!obj) {
            continue;
        }

        AABB bounds = obj->getWorldBounds();
        minCorner = Vec3::minimo(minCorner, bounds.min);
        hasValidObject = true;
    }

    if (!hasValidObject) {
        minCorner = Point3{0.0, 0.0, 0.0};
    }

    if (outMinCorner != nullptr) {
        *outMinCorner = minCorner;
    }

    return minCorner.x >= 0.0 && minCorner.y >= 0.0 && minCorner.z >= 0.0;
} 