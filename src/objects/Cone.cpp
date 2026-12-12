#include "objects/Cone.h"
#include <cmath>
#include <utility>

using namespace std;

const double pi = acos(-1.0);

Cone::Cone(string name, double radius, double height,
           shared_ptr<Material> material, bool hasBaseCap)
    : Object(move(name), ObjectType::Cone, move(material)),
      radius_(radius),
      height_(height),
      hasBaseCap_(hasBaseCap) {}

bool Cone::intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const {
    bool hitAnything = false;
    double closestT = tMax;

    const Point3& o = localRay.origem;
    const Vec3& d = localRay.direcao;

    //superficie lateral
    double k = radius_ / height_;
    double k2 = k * k;
    double y0 = o.y - height_;

    double a = d.x * d.x + d.z * d.z - k2 * d.y * d.y;
    double halfB = o.x * d.x + o.z * d.z - k2 * y0 * d.y;
    double c = o.x * o.x + o.z * o.z - k2 * y0 * y0;

    auto tryLateralCandidate = [&](double t) {
        if (t < tMin || t > closestT) return;
        double y = o.y + t * d.y;
        if (y < 0.0 || y > height_) return;

        Point3 p = localRay.at(t);
        Vec3 n(p.x, k2 * (height_ - p.y), p.z);
        if (n.lengthSquared() < 1e-15) {
            n = Vec3(0.0, 1.0, 0.0);
        } else {
            n = n.normalized();
        }

        closestT = t;
        hitAnything = true;
        rec.t = t;
        rec.point = p;
        rec.normal = n;

        double phi = atan2(-p.z, p.x) + pi;
        rec.uv = Vec2(phi / (2.0 * pi), y / height_);
    };

    if (abs(a) < 1e-12) {
        //raio paralelo a uma geratriz do cone (equacao degenera para linear)
        if (abs(halfB) > 1e-12) {
            tryLateralCandidate(-c / (2.0 * halfB));
        }
    } else {
        double disc = halfB * halfB - a * c;
        if (disc >= 0.0) {
            double sqrtd = sqrt(disc);
            double t1 = (-halfB - sqrtd) / a;
            double t2 = (-halfB + sqrtd) / a;
            if (t1 > t2) swap(t1, t2);
            tryLateralCandidate(t1);
            tryLateralCandidate(t2);
        }
    }

    //tampa da base (y = 0)
    if (hasBaseCap_ && abs(d.y) > 1e-12) {
        double t = -o.y / d.y;
        if (t >= tMin && t <= closestT) {
            Point3 p = localRay.at(t);
            if (p.x * p.x + p.z * p.z <= radius_ * radius_) {
                closestT = t;
                hitAnything = true;
                rec.t = t;
                rec.point = p;
                rec.normal = Vec3(0.0, -1.0, 0.0);
                rec.uv = Vec2(0.5 + p.x / (2.0 * radius_), 0.5 + p.z / (2.0 * radius_));
            }
        }
    }

    return hitAnything;
}

AABB Cone::getLocalBounds() const {
    return AABB{
        Point3(-radius_, 0.0, -radius_),
        Point3( radius_, height_, radius_)
    };
}