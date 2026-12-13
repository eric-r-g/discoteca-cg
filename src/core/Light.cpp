#include "Light.h"

#include <algorithm>
#include <cmath>

namespace {

// Normaliza com segurança: retorna `fallback` se o vetor for nulo/não-finito.
Vec3 safeNormalize(const Vec3& v, const Vec3& fallback) {
    const double len2 = v.lengthSquared();
    if (!(len2 > 0.0) || !std::isfinite(len2)) return fallback;
    return v / std::sqrt(len2);
}

} // namespace

// ---------------------------------------------------------------------------
// Fábricas
// ---------------------------------------------------------------------------

Light Light::createAmbient(const std::string& name, const Color& intensity) {
    Light l;
    l.name      = name;
    l.type      = LightType::Ambient;
    l.intensity = intensity;
    return l;
}

Light Light::createPoint(const std::string& name, const Point3& pos, const Color& intensity) {
    Light l;
    l.name      = name;
    l.type      = LightType::Point;
    l.intensity = intensity;
    l.position  = pos;
    return l;
}

Light Light::createSpot(const std::string& name, const Point3& pos, const Vec3& dir,
                        const Color& intensity, double innerDeg, double outerDeg) {
    Light l;
    l.name         = name;
    l.type         = LightType::Spot;
    l.intensity    = intensity;
    l.position     = pos;
    l.direction    = safeNormalize(dir, Vec3(0.0, -1.0, 0.0));

    // Garante outer >= inner (a convenção do cone).
    if (outerDeg < innerDeg) std::swap(innerDeg, outerDeg);

    l.innerAngleDeg = std::clamp(innerDeg, 0.0, 180.0);
    l.outerAngleDeg = std::clamp(outerDeg, 0.0, 180.0);
    return l;
}

Light Light::createDirectional(const std::string& name, const Vec3& dir, const Color& intensity) {
    Light l;
    l.name      = name;
    l.type      = LightType::Directional;
    l.intensity = intensity;
    l.direction = safeNormalize(dir, Vec3(0.0, -1.0, 0.0));
    return l;
}