#pragma once

#include "core/Texture.h"
#include "math/Vec3.h"
#include <memory>
#include <string>

struct Material {
    std::string name = "Default";

    Color ka{0.1, 0.1, 0.1};
    Color kd{0.7, 0.7, 0.7};
    Color ks{0.3, 0.3, 0.3};
    Color ke{0.0, 0.0, 0.0};
    double shininess = 32.0; //expoente especular (Phong)

    //textura 
    std::shared_ptr<Texture> diffuseTexture = nullptr;
    double uvScaleU = 1.0;
    double uvScaleV = 1.0;

    Color sampleDiffuse(double u, double v) const;
};