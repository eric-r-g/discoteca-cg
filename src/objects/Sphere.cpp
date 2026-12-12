#include "objects/Sphere.h"
#include <algorithm>
#include <utility>

using namespace std;

const double pi = acos(-1.0);

Sphere::Sphere(string name, double radius, shared_ptr<Material> material)
    : Object(move(name), ObjectType::Sphere, move(material)),
      radius_(radius) {}

bool Sphere::intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const {
    const Vec3& oc = localRay.origem; //centro canonico em (0, 0, 0)
    double a = Vec3::dot(localRay.direcao, localRay.direcao);
    double halfB = Vec3::dot(oc, localRay.direcao);
    double c = Vec3::dot(oc, oc) - radius_ * radius_;

    double discriminant = halfB * halfB - a * c;
    if (discriminant < 0.0 || a < 1e-15) {
        return false;
    }

    double sqrtd = sqrt(discriminant);
    double root = (-halfB - sqrtd) / a;
    if (root < tMin || root > tMax) {
        root = (-halfB + sqrtd) / a;
        if (root < tMin || root > tMax) {
            return false;
        }
    }

    rec.t = root;
    rec.point = localRay.at(root);
    Vec3 outwardNormal = rec.point / radius_;
    rec.normal = outwardNormal;

    //mapeamento UV esferico
    double theta = acos(clamp(-outwardNormal.y, -1.0, 1.0));
    double phi = atan2(-outwardNormal.z, outwardNormal.x) + pi;
    rec.uv = Vec2(phi / (2.0 * pi), theta / pi);

    return true;
}

AABB Sphere::getLocalBounds() const {
    return AABB{
        Point3(-radius_, -radius_, -radius_),
        Point3( radius_,  radius_,  radius_)
    };
}