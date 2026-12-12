#include "objects/Object.h"
#include <algorithm>
#include <utility>

using namespace std;

bool AABB::intersect(const Ray& ray, double tMin, double tMax) const {
    const double orig[3] = {ray.origem.x, ray.origem.y, ray.origem.z};
    const double dir[3]  = {ray.direcao.x, ray.direcao.y, ray.direcao.z};
    const double bMin[3] = {min.x, min.y, min.z};
    const double bMax[3] = {max.x, max.y, max.z};

    for (int axis = 0; axis < 3; ++axis) {
        if (abs(dir[axis]) < 1e-12) {
            if (orig[axis] < bMin[axis] || orig[axis] > bMax[axis]) {
                return false;
            }
            continue;
        }

        double invD = 1.0 / dir[axis];
        double t0 = (bMin[axis] - orig[axis]) * invD;
        double t1 = (bMax[axis] - orig[axis]) * invD;
        if (invD < 0.0) {
            swap(t0, t1);
        }

        tMin = std::max(tMin, t0);
        tMax = std::min(tMax, t1);
        if (tMax < tMin) {
            return false;
        }
    }
    return true;
}

Object::Object(string name, ObjectType type, shared_ptr<Material> material)
    : name_(move(name)),
      type_(type),
      material_(move(material)),
      modelMatrix_(Mat4::identity()),
      invModelMatrix_(Mat4::identity()),
      normalMatrix_(Mat4::identity()) {}

bool Object::intersect(const Ray& worldRay, double tMin, double tMax, HitRecord& rec) const {
    if (!visible_) {
        return false;
    }

    //nao normaliza direcao no espaço local para preservar o parametro escalar t
    Ray localRay(
        invModelMatrix_.transformPoint(worldRay.origem),
        invModelMatrix_.transformVector(worldRay.direcao)
    );

    HitRecord localRec;
    if (!intersectLocal(localRay, tMin, tMax, localRec)) {
        return false;
    }

    rec.t = localRec.t;
    rec.point = modelMatrix_.transformPoint(localRec.point);
    rec.uv = localRec.uv;
    rec.material = material_;
    rec.object = const_cast<Object*>(this);

    Vec3 worldOutwardNormal = normalMatrix_.transformVector(localRec.normal).normalized();
    rec.setFaceNormal(worldRay, worldOutwardNormal);
    return true;
}

AABB Object::getWorldBounds() const {
    AABB local = getLocalBounds();
    Point3 corners[8] = {
        {local.min.x, local.min.y, local.min.z},
        {local.max.x, local.min.y, local.min.z},
        {local.min.x, local.max.y, local.min.z},
        {local.max.x, local.max.y, local.min.z},
        {local.min.x, local.min.y, local.max.z},
        {local.max.x, local.min.y, local.max.z},
        {local.min.x, local.max.y, local.max.z},
        {local.max.x, local.max.y, local.max.z}
    };

    Point3 wMin = modelMatrix_.transformPoint(corners[0]);
    Point3 wMax = wMin;
    for (int i = 1; i < 8; ++i) {
        Point3 p = modelMatrix_.transformPoint(corners[i]);
        wMin = Vec3::minimo(wMin, p);
        wMax = Vec3::maximo(wMax, p);
    }
    return AABB{wMin, wMax};
}

void Object::setTransform(const Mat4& modelMatrix) {
    modelMatrix_ = modelMatrix;
    invModelMatrix_ = modelMatrix_.inverse();
    normalMatrix_ = invModelMatrix_.transpose();
}

void Object::applyTransform(const Mat4& transform) {
    setTransform(transform * modelMatrix_);
}