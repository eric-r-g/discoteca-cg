#pragma once

#include "objects/Object.h"

namespace cg {

//cilindro canônico ao longo do eixo Y no espaço local: y em [0, height], raio = radius
class Cylinder : public Object {
public:
    Cylinder(std::string name, double radius, double height,
             std::shared_ptr<Material> material,
             bool hasBottomCap = true, bool hasTopCap = true);

    double getRadius() const { return radius_; }
    double getHeight() const { return height_; }

protected:
    bool intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const override;
    AABB getLocalBounds() const override;

private:
    double radius_ = 1.0;
    double height_ = 1.0;
    bool hasBottomCap_ = true;
    bool hasTopCap_ = true;
};

} // namespace cg