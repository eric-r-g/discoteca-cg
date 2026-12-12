#pragma once

#include "core/Camera.h"
#include "scene/Scene.h"
#include <cstdint>
#include <vector>

struct RenderSettings {
    int width = 600, height = 600;
    int numThreads = 0;
    bool enableShadows = true;
    double shadowEpsilon = 1e-4;
    const Object* highlightedObject = nullptr;
};

class Renderer {
public:
    Renderer(int width = 600, int height = 600);

    void resize(int width, int height);
    void render(const Scene& scene, const Camera& camera, const RenderSettings& settings);

    HitRecord pick(const Scene& scene, const Camera& camera, int pixelX, int pixelY) const;

    const std::vector<uint8_t>& getFramebufferRGBA() const { return framebuffer_; }

    int getWidth() const { return width_; }
    int getHeight() const { return height_; }

private:
    Color computeShading(const Scene& scene,
                         const Camera& camera,
                         const HitRecord& hit,
                         const RenderSettings& settings) const;

    void writePixel(int x, int y, const Color& color);

    int width_ = 0, height_ = 0;
    std::vector<uint8_t> framebuffer_;
};