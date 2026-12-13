#include "Renderer.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <thread>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kRayTMin = 1e-4;
}

Renderer::Renderer(int width, int height) {
    resize(width, height);
}

void Renderer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    framebuffer_.assign(static_cast<size_t>(width_) * static_cast<size_t>(height_) * 4, 0);
}

void Renderer::render(const Scene& scene, const Camera& camera, const RenderSettings& settings) {
    if (settings.width != width_ || settings.height != height_) {
        resize(settings.width, settings.height);
    }

    int threadCount = settings.numThreads;
    if (threadCount <= 0) {
        unsigned int hw = std::thread::hardware_concurrency();
        threadCount = (hw > 0) ? static_cast<int>(hw) : 1;
    }
    threadCount = std::min(threadCount, height_);

    std::atomic<int> nextRow{0};

    auto renderWorker = [&]() {
        const double tMax = std::numeric_limits<double>::infinity();

        while (true) {
            int y = nextRow.fetch_add(1);
            if (y >= height_) {
                break;
            }

            for (int x = 0; x < width_; ++x) {
                Ray ray = camera.generateRay(x, y, width_, height_);
                HitRecord hit;

                Color pixelColor = scene.getBackgroundColor();
                if (scene.intersect(ray, kRayTMin, tMax, hit)) {
                    pixelColor = computeShading(scene, camera, hit, settings);
                }

                writePixel(x, y, pixelColor);
            }
        }
    };

    if (threadCount <= 1) {
        renderWorker();
        return;
    }

    std::vector<std::thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int i = 0; i < threadCount; ++i) {
        workers.emplace_back(renderWorker);
    }
    for (auto& worker : workers) {
        worker.join();
    }
}

HitRecord Renderer::pick(const Scene& scene, const Camera& camera, int pixelX, int pixelY) const {
    HitRecord hit;
    if (pixelX < 0 || pixelX >= width_ || pixelY < 0 || pixelY >= height_) {
        return hit;
    }

    Ray ray = camera.generateRay(pixelX, pixelY, width_, height_);
    scene.intersect(ray, kRayTMin, std::numeric_limits<double>::infinity(), hit);
    return hit;
}

Color Renderer::computeShading(const Scene& scene,
                               const Camera& camera,
                               const HitRecord& hit,
                               const RenderSettings& settings) const {
    if (!hit.material) {
        return Color{1.0, 0.0, 1.0}; // fallback visual para material nulo
    }

    const Material& mat = *hit.material;
    const Color diffuseAlbedo = mat.sampleDiffuse(hit.uv.u, hit.uv.v);

    Color totalColor = mat.ke; // emissão própria do material
    const Vec3 N = hit.normal;
    const Vec3 V = (camera.getEye() - hit.point).normalized();

    for (const Light& light : scene.getLights()) {
        if (!light.enabled) {
            continue;
        }

        if (light.type == LightType::Ambient) {
            totalColor += mat.ka * light.intensity;
            continue;
        }

        Vec3 L;
        double distance = std::numeric_limits<double>::infinity();
        double attenuation = 1.0;

        if (light.type == LightType::Directional) {
            L = (-light.direction).normalized();
        } else {
            // Point ou Spot
            Vec3 toLight = light.position - hit.point;
            distance = toLight.length();
            if (distance < 1e-8) {
                continue;
            }
            L = toLight / distance;

            double denom = light.attConstant
                         + light.attLinear * distance
                         + light.attQuadratic * distance * distance;
            if (denom > 1e-8) {
                attenuation = 1.0 / denom;
            }

            if (light.type == LightType::Spot) {
                Vec3 spotDir = light.direction.normalized();
                double cosTheta = Vec3::dot(-L, spotDir);
                double cosInner = std::cos(light.innerAngleDeg * kDegToRad);
                double cosOuter = std::cos(light.outerAngleDeg * kDegToRad);

                if (cosTheta <= cosOuter) {
                    continue;
                }
                if (cosTheta < cosInner) {
                    double t = (cosTheta - cosOuter) / std::max(cosInner - cosOuter, 1e-8);
                    attenuation *= std::pow(t, light.spotExponent);
                }
            }
        }

        double nDotL = Vec3::dot(N, L);
        if (nDotL <= 0.0) {
            continue;
        }

        if (settings.enableShadows) {
            Point3 shadowOrigin = hit.point + N * settings.shadowEpsilon;
            Ray shadowRay(shadowOrigin, L);
            double maxShadowDist = std::isinf(distance)
                                 ? distance
                                 : std::max(0.0, distance - settings.shadowEpsilon);

            if (scene.isOccluded(shadowRay, maxShadowDist)) {
                continue;
            }
        }

        // Difusa (Lambert)
        Color diffuse = diffuseAlbedo * light.intensity * nDotL;

        // Especular (Phong)
        Vec3 R = Vec3::reflect(-L, N).normalized();
        double rDotV = std::max(0.0, Vec3::dot(R, V));
        double specFactor = (rDotV > 0.0) ? std::pow(rDotV, mat.shininess) : 0.0;
        Color specular = mat.ks * light.intensity * specFactor;

        totalColor += (diffuse + specular) * attenuation;
    }

    // Destaque visual para o objeto selecionado pelo Pick
    if (settings.highlightedObject != nullptr && hit.object == settings.highlightedObject) {
        totalColor = totalColor * 0.75 + Color{1.0, 0.85, 0.2} * 0.25;
    }

    return Vec3::clamp(totalColor, 0.0, 1.0);
}

void Renderer::writePixel(int x, int y, const Color& color) {
    Color clamped = Vec3::clamp(color, 0.0, 1.0);
    size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)) * 4;

    framebuffer_[idx + 0] = static_cast<uint8_t>(std::round(clamped.x * 255.0));
    framebuffer_[idx + 1] = static_cast<uint8_t>(std::round(clamped.y * 255.0));
    framebuffer_[idx + 2] = static_cast<uint8_t>(std::round(clamped.z * 255.0));
    framebuffer_[idx + 3] = 255;
}