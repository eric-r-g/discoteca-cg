#pragma once

#include "objects/Object.h"
#include <vector>

struct Triangle {
    Point3 v0, v1, v2;
    Vec2 uv0, uv1, uv2;
    Vec3 faceNormal; //pre-calculada ao adicionar o triangulo
};

//nalha de triangulos com AABB local para acelerar interseção
class Mesh : public Object {
public:
    Mesh(std::string name, std::shared_ptr<Material> material);

    void addTriangle(const Point3& v0, const Point3& v1, const Point3& v2,
                     const Vec2& uv0 = {0.0, 0.0},
                     const Vec2& uv1 = {1.0, 0.0},
                     const Vec2& uv2 = {0.0, 1.0});

    void addQuad(const Point3& v0, const Point3& v1, const Point3& v2, const Point3& v3,
                 const Vec2& uv0 = {0.0, 0.0},
                 const Vec2& uv1 = {1.0, 0.0},
                 const Vec2& uv2 = {1.0, 1.0},
                 const Vec2& uv3 = {0.0, 1.0});

    //recalcula o AABB local após inserir os triângulos
    void rebuildBounds();

    const std::vector<Triangle>& getTriangles() const { return triangles_; }

    static std::shared_ptr<Mesh> createBox(const std::string& name,
                                           double width, double height, double depth,
                                           std::shared_ptr<Material> material);

    static std::shared_ptr<Mesh> createPlaneXZ(const std::string& name,
                                               double width, double depth,
                                               std::shared_ptr<Material> material);

    static std::shared_ptr<Mesh> createSpeakerCabinet(const std::string& name,
                                                      double width, double height, double depth,
                                                      std::shared_ptr<Material> material);

protected:
    bool intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const override;
    AABB getLocalBounds() const override;

private:
    bool intersectTriangle(const Ray& ray, const Triangle& tri,
                           double tMin, double tMax, HitRecord& rec) const;

    std::vector<Triangle> triangles_;
    AABB localBounds_;
};