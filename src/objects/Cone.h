#pragma once

#include "objects/Object.h"

//cone canônico ao longo do eixo Y no espaço local: base em y = 0 (raio = radius), vértice em y = height
class Cone : public Object {
public:
    Cone(std::string name, double radius, double height,
         std::shared_ptr<Material> material, bool hasBaseCap = true);

    double getRadius() const { return radius_; }
    double getHeight() const { return height_; }

protected:
    bool intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const override;
    AABB getLocalBounds() const override;

private:
    double radius_ = 1.0;
    double height_ = 1.0;
    bool hasBaseCap_ = true;
};