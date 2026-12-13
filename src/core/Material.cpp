#include "Material.h"

Color Material::sampleDiffuse(double u, double v) const {
    // Sem textura: o difuso é apenas a cor kd (constante).
    if (!diffuseTexture) {
        return kd;
    }

    // Com textura: aplica o escalonamento de UV (tiling/repetição)
    // antes de consultar a textura.
    const double su = u * uvScaleU;
    const double sv = v * uvScaleV;

    return diffuseTexture->sample(su, sv);
}