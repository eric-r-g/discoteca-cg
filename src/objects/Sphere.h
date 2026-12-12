#pragma once

#include "objects/Object.h"

//esfera canônica centrada na origem no espaço local
class Sphere : public Object {
public:
    Sphere(std::string name, double radius, std::shared_ptr<Material> material);

    double getRadius() const { return radius_; }

protected:
    bool intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const override;
    AABB getLocalBounds() const override;

private:
    double radius_ = 1.0;
};