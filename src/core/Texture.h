#pragma once

#include "../math/Vec3.h"
#include <cstdint>
#include <string>
#include <vector>

struct Texture {
    int width = 0, height = 0, channels = 0;
    std::vector<uint8_t> pixels; // RGB/RGBA linearizado

    //carrega imagem de disco (via stb_image.h em deps/include/)
    bool loadFromFile(const std::string& filepath);

    //fallback procedural
    static Texture createDiscoFloorProcedural(int width = 512, int height = 512, int tiles = 8);

    bool isValid() const { return width > 0 && height > 0 && !pixels.empty(); }

    //amostragem UV com repetição (wrap)
    Color sample(double u, double v) const;
};