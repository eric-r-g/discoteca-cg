#pragma once

#include "../core/HitRecord.h"
#include "../core/Material.h"
#include "../math/Mat4.h"
#include "../math/Ray.h"
#include <memory>
#include <string>

enum class ObjectType {
    Sphere,
    Cylinder,
    Cone,
    Mesh
};

struct AABB {
    Point3 min{0.0, 0.0, 0.0};
    Point3 max{0.0, 0.0, 0.0};

    bool intersect(const Ray& ray, double tMin, double tMax) const;
};

class Object {
public:
    Object(std::string name, ObjectType type, std::shared_ptr<Material> material);
    virtual ~Object() = default;

    //transforma o raio para o espaço local (sem normalizar direction, preserva t),
    //delega para intersectLocal() e converte ponto/normal de volta para o mundo.
    bool intersect(const Ray& worldRay, double tMin, double tMax, HitRecord& rec) const;

    AABB getWorldBounds() const;

    void setTransform(const Mat4& modelMatrix);
    void applyTransform(const Mat4& transform); // Pre-multiplica: transform * modelMatrix_

    const std::string& getName() const { return name_; }
    ObjectType getType() const { return type_; }
    const Mat4& getModelMatrix() const { return modelMatrix_; }

    const std::shared_ptr<Material>& getMaterial() const { return material_; }
    void setMaterial(std::shared_ptr<Material> material) { material_ = std::move(material); }

    bool castsShadow() const { return castsShadow_; }
    void setCastsShadow(bool casts) { castsShadow_ = casts; }

    bool isVisible() const { return visible_; }
    void setVisible(bool visible) { visible_ = visible; }

protected:
    virtual bool intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const = 0;
    virtual AABB getLocalBounds() const = 0;

    std::string name_;
    ObjectType type_;
    std::shared_ptr<Material> material_;

    Mat4 modelMatrix_;
    Mat4 invModelMatrix_;
    Mat4 normalMatrix_; //transposta da inversa

    bool castsShadow_ = true;
    bool visible_ = true;
};