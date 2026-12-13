#pragma once

#include "../math/Vec3.h"
#include <string>

enum class LightType {
    Ambient,
    Point,
    Spot,
    Directional
};

struct Light {
    std::string name = "Light";
    LightType type = LightType::Point;
    Color intensity{1.0, 1.0, 1.0};
    bool enabled = true;

    Point3 position{0.0, 0.0, 0.0};  // Point e Spot
    Vec3   direction{0.0, -1.0, 0.0}; // Spot e Directional (unitário, sentido da luz)

    // Exclusivo de Spot
    double innerAngleDeg = 18.0;
    double outerAngleDeg = 30.0;
    double spotExponent  = 1.0;

    // Atenuação de distância (Point e Spot): 1 / (c + l*d + q*d^2)
    double attConstant  = 1.0;
    double attLinear    = 0.0;
    double attQuadratic = 0.0;

    static Light createAmbient(const std::string& name, const Color& intensity);
    static Light createPoint(const std::string& name, const Point3& pos, const Color& intensity);
    static Light createSpot(const std::string& name, const Point3& pos, const Vec3& dir,
                            const Color& intensity, double innerDeg, double outerDeg);
    static Light createDirectional(const std::string& name, const Vec3& dir, const Color& intensity);
};