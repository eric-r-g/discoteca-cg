// src/core/Camera.h
#pragma once
#include "../math/Ray.h"
#include "../math/Vec3.h"

enum class ProjectionType { Perspective, Orthographic, Oblique };

class Camera {
public:
    Vec3 eye, at, up;
    double d;                                // distância focal
    double xmin, xmax, ymin, ymax;           // janela de visão
    ProjectionType projection = ProjectionType::Perspective;
    double obliqueAlpha = 0.25, obliqueBeta = 0.25;

    Vec3 i, j, k; // base ortonormal da câmera

    Camera(Vec3 eye, Vec3 at, Vec3 up, double d,
           double xmin, double xmax, double ymin, double ymax)
        : eye(eye), at(at), up(up), d(d),
          xmin(xmin), xmax(xmax), ymin(ymin), ymax(ymax) {
        updateBasis();
    }

    void updateBasis() {
        k = (eye - at).normalized();
        i = ((up - eye).cross(k)).normalized();
        j = k.cross(i);
    }

    // Zoom in: factor menor que 1 (ex: 0.8); Zoom out: factor maior que 1 (ex: 1.25)
    void zoom(double factor) {
        xmin *= factor; xmax *= factor;
        ymin *= factor; ymax *= factor;
    }

    Ray generateRay(int col, int row, int width, int height) const {
        double xw = xmin + ((col + 0.5) / width)  * (xmax - xmin);
        double yw = ymax - ((row + 0.5) / height) * (ymax - ymin);
        Vec3 pJan = eye - d * k + xw * i + yw * j;

        if (projection == ProjectionType::Perspective) {
            return Ray(eye, (pJan - eye).normalized());
        } else if (projection == ProjectionType::Orthographic) {
            return Ray(pJan, -k);
        } else {
            Vec3 obliqueDir = (-k + obliqueAlpha * i + obliqueBeta * j).normalized();
            return Ray(pJan, obliqueDir);
        }
    }
};