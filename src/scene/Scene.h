#pragma once

#include "../core/Light.h"
#include "../objects/Object.h"
#include <memory>
#include <vector>

class Scene {
public:
    Scene() = default;

    void addObject(std::shared_ptr<Object> object);
    void addLight(const Light& light);
    void clear();

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& closestHit) const;
    bool isOccluded(const Ray& shadowRay, double maxDistance) const;

    bool validateFirstOctant(Point3* outMinCorner = nullptr) const;

    const std::vector<std::shared_ptr<Object>>& getObjects() const { return objects_; }
    std::vector<std::shared_ptr<Object>>& getObjects() { return objects_; }

    const std::vector<Light>& getLights() const { return lights_; }
    std::vector<Light>& getLights() { return lights_; }

    const Color& getBackgroundColor() const { return backgroundColor_; }
    void setBackgroundColor(const Color& color) { backgroundColor_ = color; }

private:
    std::vector<std::shared_ptr<Object>> objects_;
    std::vector<Light> lights_;
    Color backgroundColor_{0.03, 0.02, 0.06};
};