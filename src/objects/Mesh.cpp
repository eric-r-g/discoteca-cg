/*
convenção geométrica: createBox, createPlaneXZ e 
createSpeakerCabinet geram a malha centralizada em 
X e Z ([-w/2, +w/2] e [-d/2, +d/2]) com a base apoiada
em Y = 0 ([0, h])
assim, ao transladar para (x, 1.0, z), o objeto fica
apoiado diretamente sobre o chão em Y = 1
*/

#include "objects/Mesh.h"
#include <utility>

Mesh::Mesh(std::string name, std::shared_ptr<Material> material)
    : Object(std::move(name), ObjectType::Mesh, std::move(material)) {}

void Mesh::addTriangle(const Point3& v0, const Point3& v1, const Point3& v2,
                       const Vec2& uv0, const Vec2& uv1, const Vec2& uv2) {
    Triangle tri;
    tri.v0 = v0;
    tri.v1 = v1;
    tri.v2 = v2;
    tri.uv0 = uv0;
    tri.uv1 = uv1;
    tri.uv2 = uv2;
    tri.faceNormal = Vec3::cross(v1 - v0, v2 - v0).normalized();

    if (triangles_.empty()) {
        localBounds_.min = Vec3::minimo(v0, Vec3::minimo(v1, v2));
        localBounds_.max = Vec3::maximo(v0, Vec3::maximo(v1, v2));
    } else {
        localBounds_.min = Vec3::minimo(localBounds_.min, Vec3::minimo(v0, Vec3::minimo(v1, v2)));
        localBounds_.max = Vec3::maximo(localBounds_.max, Vec3::maximo(v0, Vec3::maximo(v1, v2)));
    }

    triangles_.push_back(tri);
}

void Mesh::addQuad(const Point3& v0, const Point3& v1, const Point3& v2, const Point3& v3,
                   const Vec2& uv0, const Vec2& uv1, const Vec2& uv2, const Vec2& uv3) {
    addTriangle(v0, v1, v2, uv0, uv1, uv2);
    addTriangle(v0, v2, v3, uv0, uv2, uv3);
}

void Mesh::rebuildBounds() {
    if (triangles_.empty()) {
        localBounds_ = AABB{};
        return;
    }

    Point3 bMin = triangles_[0].v0;
    Point3 bMax = triangles_[0].v0;
    for (const auto& tri : triangles_) {
        bMin = Vec3::minimo(bMin, Vec3::minimo(tri.v0, Vec3::minimo(tri.v1, tri.v2)));
        bMax = Vec3::maximo(bMax, Vec3::maximo(tri.v0, Vec3::maximo(tri.v1, tri.v2)));
    }
    localBounds_ = AABB{bMin, bMax};
}

bool Mesh::intersectTriangle(const Ray& ray, const Triangle& tri,
                             double tMin, double tMax, HitRecord& rec) const {
    //algoritmo de moller-trumbore
    Vec3 edge1 = tri.v1 - tri.v0;
    Vec3 edge2 = tri.v2 - tri.v0;
    Vec3 pvec = Vec3::cross(ray.direcao, edge2);
    double det = Vec3::dot(edge1, pvec);

    if (std::abs(det) < 1e-12) {
        return false;
    }

    double invDet = 1.0 / det;
    Vec3 tvec = ray.origem - tri.v0;
    double u = Vec3::dot(tvec, pvec) * invDet;
    if (u < 0.0 || u > 1.0) {
        return false;
    }

    Vec3 qvec = Vec3::cross(tvec, edge1);
    double v = Vec3::dot(ray.direcao, qvec) * invDet;
    if (v < 0.0 || u + v > 1.0) {
        return false;
    }

    double t = Vec3::dot(edge2, qvec) * invDet;
    if (t < tMin || t > tMax) {
        return false;
    }

    double w = 1.0 - u - v;
    rec.t = t;
    rec.point = ray.at(t);
    rec.normal = tri.faceNormal;
    rec.uv = Vec2(
        w * tri.uv0.u + u * tri.uv1.u + v * tri.uv2.u,
        w * tri.uv0.v + u * tri.uv1.v + v * tri.uv2.v
    );
    return true;
}

bool Mesh::intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const {
    if (triangles_.empty() || !localBounds_.intersect(localRay, tMin, tMax)) {
        return false;
    }

    bool hitAnything = false;
    double closestT = tMax;
    HitRecord tempRec;

    for (const auto& tri : triangles_) {
        if (intersectTriangle(localRay, tri, tMin, closestT, tempRec)) {
            hitAnything = true;
            closestT = tempRec.t;
            rec = tempRec;
        }
    }
    return hitAnything;
}

AABB Mesh::getLocalBounds() const {
    return localBounds_;
}

std::shared_ptr<Mesh> Mesh::createBox(const std::string& name,
                                      double width, double height, double depth,
                                      std::shared_ptr<Material> material) {
    auto mesh = std::make_shared<Mesh>(name, std::move(material));
    double hx = width * 0.5;
    double hz = depth * 0.5;

    //base em y = 0, topo em y = height
    Point3 p000(-hx, 0.0, -hz);
    Point3 p100( hx, 0.0, -hz);
    Point3 p110( hx, height, -hz);
    Point3 p010(-hx, height, -hz);

    Point3 p001(-hx, 0.0,  hz);
    Point3 p101( hx, 0.0,  hz);
    Point3 p111( hx, height,  hz);
    Point3 p011(-hx, height,  hz);

    mesh->addQuad(p001, p101, p111, p011); // Frente (+Z)
    mesh->addQuad(p100, p000, p010, p110); // Trás (-Z)
    mesh->addQuad(p101, p100, p110, p111); // Direita (+X)
    mesh->addQuad(p000, p001, p011, p010); // Esquerda (-X)
    mesh->addQuad(p011, p111, p110, p010); // Topo (+Y)
    mesh->addQuad(p000, p100, p101, p001); // Base (-Y)

    mesh->rebuildBounds();
    return mesh;
}

std::shared_ptr<Mesh> Mesh::createPlaneXZ(const std::string& name,
                                          double width, double depth,
                                          std::shared_ptr<Material> material) {
    auto mesh = std::make_shared<Mesh>(name, std::move(material));
    double hx = width * 0.5;
    double hz = depth * 0.5;

    Point3 v0(-hx, 0.0,  hz);
    Point3 v1( hx, 0.0,  hz);
    Point3 v2( hx, 0.0, -hz);
    Point3 v3(-hx, 0.0, -hz);

    mesh->addQuad(v0, v1, v2, v3,
                  {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0});
    mesh->rebuildBounds();
    return mesh;
}

std::shared_ptr<Mesh> Mesh::createSpeakerCabinet(const std::string& name,
                                                 double width, double height, double depth,
                                                 std::shared_ptr<Material> material) {
    auto mesh = std::make_shared<Mesh>(name, std::move(material));
    double hx = width * 0.5;
    double hz = depth * 0.5;
    double bezel = std::min(width, height) * 0.08;
    double recess = depth * 0.06;

    //corpo principal (traseira, laterais, topo e base)
    Point3 b000(-hx, 0.0, -hz), b100(hx, 0.0, -hz), b110(hx, height, -hz), b010(-hx, height, -hz);
    Point3 f001(-hx, 0.0,  hz), f101(hx, 0.0,  hz), f111(hx, height,  hz), f011(-hx, height,  hz);

    mesh->addQuad(b100, b000, b010, b110); //trás
    mesh->addQuad(f101, b100, b110, f111); //direita
    mesh->addQuad(b000, f001, f011, b010); //esquerda
    mesh->addQuad(f011, f111, b110, b010); //topo
    mesh->addQuad(b000, b100, f101, f001); //base

    //moldura frontal chanfrada + painel interno recuado (baffle)
    double ix = hx - bezel;
    double iyBot = bezel;
    double iyTop = height - bezel;
    double iz = hz - recess;

    Point3 r00( -ix, iyBot, iz), r10( ix, iyBot, iz), r11( ix, iyTop, iz), r01( -ix, iyTop, iz);

    mesh->addQuad(f001, f101, r10, r00);
    mesh->addQuad(f101, f111, r11, r10);
    mesh->addQuad(f111, f011, r01, r11);
    mesh->addQuad(f011, f001, r00, r01);
    mesh->addQuad(r00, r10, r11, r01); //painel frontal recuado

    //cones de woofer e tweeter em relevo no painel frontal (aneis poligonais de 16 lados)
    auto addSpeakerConeRing = [&](double centerY, double outerR, double innerR, double coneDepth) {
        constexpr int segments = 16;
        constexpr double twoPi = 6.28318530717958647692;
        double frontZ = iz + coneDepth * 0.35;
        double centerZ = iz - coneDepth * 0.65;
        Point3 center(0.0, centerY, centerZ);

        for (int i = 0; i < segments; ++i) {
            double a0 = (twoPi * i) / segments;
            double a1 = (twoPi * (i + 1)) / segments;

            Point3 o0(std::cos(a0) * outerR, centerY + std::sin(a0) * outerR, iz);
            Point3 o1(std::cos(a1) * outerR, centerY + std::sin(a1) * outerR, iz);
            Point3 i0(std::cos(a0) * innerR, centerY + std::sin(a0) * innerR, frontZ);
            Point3 i1(std::cos(a1) * innerR, centerY + std::sin(a1) * innerR, frontZ);

            mesh->addQuad(o0, o1, i1, i0); //aro externo do alto-falante
            mesh->addTriangle(i0, i1, center); //cone interno concavo
        }
    };

    double maxR = ix * 0.72;
    addSpeakerConeRing(height * 0.34, maxR, maxR * 0.80, recess * 1.4);
    addSpeakerConeRing(height * 0.74, maxR * 0.55, maxR * 0.42, recess * 1.1);

    mesh->rebuildBounds();
    return mesh;
}