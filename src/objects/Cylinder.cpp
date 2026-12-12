#include "objects/Cylinder.h"
#include <utility>

using namespace std;

const double pi = acos(-1.0);

Cylinder::Cylinder(string name, double radius, double height,
                   shared_ptr<Material> material,
                   bool hasBottomCap, bool hasTopCap)
    : Object(move(name), ObjectType::Cylinder, move(material)),
      radius_(radius),
      height_(height),
      hasBottomCap_(hasBottomCap),
      hasTopCap_(hasTopCap) {}

bool Cylinder::intersectLocal(const Ray& localRay, double tMin, double tMax, HitRecord& rec) const {
    bool hitAnything = false;
    double closestT = tMax;

    const Point3& o = localRay.origem;
    const Vec3& d = localRay.direcao;

    //superficie lateral
    double a = d.x * d.x + d.z * d.z;
    double halfB = o.x * d.x + o.z * d.z;
    double c = o.x * o.x + o.z * o.z - radius_ * radius_;

    if (a > 1e-12) {
        double disc = halfB * halfB - a * c;
        if (disc >= 0.0) {
            double sqrtd = sqrt(disc);
            double roots[2] = {(-halfB - sqrtd) / a, (-halfB + sqrtd) / a};

            for (double t : roots) {
                if (t >= tMin && t <= closestT) {
                    double y = o.y + t * d.y;
                    if (y >= 0.0 && y <= height_) {
                        closestT = t;
                        hitAnything = true;
                        rec.t = t;
                        rec.point = localRay.at(t);
                        rec.normal = Vec3(rec.point.x / radius_, 0.0, rec.point.z / radius_);

                        double phi = atan2(-rec.point.z, rec.point.x) + pi;
                        rec.uv = Vec2(phi / (2.0 * pi), y / height_);
                        break;
                    }
                }
            }
        }
    }

    //tampa inferior (y = 0)
    if (hasBottomCap_ && abs(d.y) > 1e-12) {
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

    //tampa superior (y = height_)
    if (hasTopCap_ && abs(d.y) > 1e-12) {
        double t = (height_ - o.y) / d.y;
        if (t >= tMin && t <= closestT) {
            Point3 p = localRay.at(t);
            if (p.x * p.x + p.z * p.z <= radius_ * radius_) {
                closestT = t;
                hitAnything = true;
                rec.t = t;
                rec.point = p;
                rec.normal = Vec3(0.0, 1.0, 0.0);
                rec.uv = Vec2(0.5 + p.x / (2.0 * radius_), 0.5 + p.z / (2.0 * radius_));
            }
        }
    }

    return hitAnything;
}

AABB Cylinder::getLocalBounds() const {
    return AABB{
        Point3(-radius_, 0.0, -radius_),
        Point3( radius_, height_, radius_)
    };
}