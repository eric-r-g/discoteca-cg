#include "Camera.h"
#include <cmath>

namespace {
    constexpr double kPi = 3.14159265358979323846;
}

Camera::Camera() {
    updateBasis();
}

void Camera::lookAt(const Point3& eye, const Point3& at, const Vec3& up) {
    eye_ = eye;
    at_  = at;
    up_  = up;
    updateBasis();
}

void Camera::setFocalDistance(double d) {
    if (d > 0.0) {
        d_ = d;
    }
}

void Camera::setWindow(double xmin, double xmax, double ymin, double ymax) {
    xmin_ = xmin;
    xmax_ = xmax;
    ymin_ = ymin;
    ymax_ = ymax;
}

void Camera::zoomIn(double factor) {
    if (factor <= 0.0) return;

    double cx = 0.5 * (xmin_ + xmax_);
    double cy = 0.5 * (ymin_ + ymax_);
    double halfW = 0.5 * (xmax_ - xmin_) / factor;
    double halfH = 0.5 * (ymax_ - ymin_) / factor;

    xmin_ = cx - halfW;
    xmax_ = cx + halfW;
    ymin_ = cy - halfH;
    ymax_ = cy + halfH;
}

void Camera::zoomOut(double factor) {
    if (factor <= 0.0) return;

    double cx = 0.5 * (xmin_ + xmax_);
    double cy = 0.5 * (ymin_ + ymax_);
    double halfW = 0.5 * (xmax_ - xmin_) * factor;
    double halfH = 0.5 * (ymax_ - ymin_) * factor;

    xmin_ = cx - halfW;
    xmax_ = cx + halfW;
    ymin_ = cy - halfH;
    ymax_ = cy + halfH;
}

void Camera::setProjectionType(ProjectionType type) {
    projectionType_ = type;
}

void Camera::setObliqueParams(double factor, double angleDeg) {
    obliqueFactor_   = factor;
    obliqueAngleDeg_ = angleDeg;
}

void Camera::updateBasis() {
    // Base ortonormal destra: câmera olha na direção -w_
    w_ = (eye_ - at_).normalized();
    u_ = Vec3::cross(up_, w_).normalized();
    v_ = Vec3::cross(w_, u_);
}

Ray Camera::generateRay(int pixelX, int pixelY, int imageWidth, int imageHeight) const {
    // Mapeia o centro do pixel para a janela [xmin_, xmax_] x [ymin_, ymax_]
    // pixelY = 0 corresponde ao topo da imagem (ymax_)
    double x = xmin_ + (xmax_ - xmin_) * (static_cast<double>(pixelX) + 0.5) / static_cast<double>(imageWidth);
    double y = ymax_ - (ymax_ - ymin_) * (static_cast<double>(pixelY) + 0.5) / static_cast<double>(imageHeight);

    switch (projectionType_) {
        case ProjectionType::Perspective: {
            Vec3 direction = (x * u_ + y * v_ - d_ * w_).normalized();
            return Ray(eye_, direction);
        }

        case ProjectionType::Orthographic: {
            Point3 origin = eye_ + x * u_ + y * v_;
            Vec3 direction = -w_;
            return Ray(origin, direction);
        }

        case ProjectionType::Oblique: {
            Point3 origin = eye_ + x * u_ + y * v_;
            double angleRad = obliqueAngleDeg_ * (kPi / 180.0);
            double dx = obliqueFactor_ * std::cos(angleRad);
            double dy = obliqueFactor_ * std::sin(angleRad);

            Vec3 direction = (-w_ - dx * u_ - dy * v_).normalized();
            return Ray(origin, direction);
        }
    }

    return Ray(eye_, -w_);
}