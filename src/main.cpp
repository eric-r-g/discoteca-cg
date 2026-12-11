// src/main.cpp
#include "core/Camera.h"
#include "math/Quaternion.h"
#include "objects/Sphere.h"
#include "scene/Scene.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
    const int W = 500, H = 500;
    Scene scene;

    // Globo espelhado posicionado no 1º octante em (11, 9, 11) com raio 1.5
    Material globoMat{{0.2, 0.2, 0.3}, {0.85, 0.85, 1.0}, {1.0, 1.0, 1.0}, 128.0};
    auto globo = std::make_unique<Sphere>("Globo Espelhado", globoMat);
    globo->castsShadow = false;
    globo->setTransform(Mat4::translate(11, 9, 11) * Mat4::scale(1.5, 1.5, 1.5));
    scene.add(std::move(globo));

    // Câmera no 1º octante olhando para o globo
    Camera cam(
        {11, 9, 17},  // Eye
        {11, 9, 11},  // At
        {11, 10, 17}, // Up point
        1.0,          // d
        -1.0, 1.0, -1.0, 1.0
    );

    std::vector<Color> framebuffer(W * H);
    Vec3 luzTeste = Vec3(14, 12, 16);

    #pragma omp parallel for schedule(dynamic)
    for (int row = 0; row < H; ++row) {
        for (int col = 0; col < W; ++col) {
            Ray r = cam.generateRay(col, row, W, H);
            HitRecord rec;
            if (scene.intersect(r, 1e-4, 1e9, rec)) {
                Vec3 L = (luzTeste - rec.point).normalized();
                double diff = std::max(0.0, rec.normal.dot(L));
                framebuffer[row * W + col] = rec.object->material.ka + rec.object->material.kd * diff;
            } else {
                framebuffer[row * W + col] = {0.04, 0.02, 0.08}; // fundo roxo escuro da balada
            }
        }
    }

    // Exporta imagem 500x500 em PPM
    std::ofstream out("output.ppm");
    out << "P3\n" << W << " " << H << "\n255\n";
    for (const auto& c : framebuffer) {
        int r = static_cast<int>(std::clamp(c.x, 0.0, 1.0) * 255.0);
        int g = static_cast<int>(std::clamp(c.y, 0.0, 1.0) * 255.0);
        int b = static_cast<int>(std::clamp(c.z, 0.0, 1.0) * 255.0);
        out << r << " " << g << " " << b << "\n";
    }

    std::cout << "Renderizado com sucesso em output.ppm!\n";
    return 0;
}