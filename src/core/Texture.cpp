#include "Texture.h"
#include <cmath>
#include <cstring>

// Define a implementação da stb_image neste arquivo de tradução
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

bool Texture::loadFromFile(const std::string& filepath) {
    // Inverte o eixo Y no carregamento para alinhar com o sistema UV padrão (0,0 no canto inferior esquerdo)
    // Remova ou defina como 0 caso suas coordenadas UV já considerem (0,0) no topo esquerdo
    stbi_set_flip_vertically_on_load(1);

    int w = 0, h = 0, c = 0;
    // Força 3 canais (RGB) para consistência, ou passe 0 no último parâmetro para manter original
    unsigned char* data = stbi_load(filepath.c_str(), &w, &h, &c, 3);

    if (!data) {
        width = 0;
        height = 0;
        channels = 0;
        pixels.clear();
        return false;
    }

    width = w;
    height = h;
    channels = 3;

    size_t totalBytes = static_cast<size_t>(width) * height * channels;
    pixels.resize(totalBytes);
    std::memcpy(pixels.data(), data, totalBytes);

    stbi_image_free(data);
    return true;
}

Texture Texture::createDiscoFloorProcedural(int width, int height, int tiles) {
    Texture tex;
    tex.width = width;
    tex.height = height;
    tex.channels = 3;
    tex.pixels.resize(static_cast<size_t>(width) * height * 3);

    // Paleta de cores vibrantes estilo pista de dança disco
    const uint8_t palette[6][3] = {
        {255,  45, 115}, // Rosa neon
        {  0, 210, 255}, // Ciano elétrico
        {170,  40, 255}, // Roxo vibrante
        {255, 200,   0}, // Amarelo ouro
        { 30, 240, 140}, // Verde menta
        {255, 100,  20}  // Laranja neon
    };

    int tileW = width / tiles;
    int tileH = height / tiles;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int tx = (tileW > 0) ? (x / tileW) : 0;
            int ty = (tileH > 0) ? (y / tileH) : 0;

            // Posição normalizada [0, 1] dentro do quadrado atual para desenhar a borda (rejunte)
            double localU = (tileW > 0) ? static_cast<double>(x % tileW) / tileW : 0.5;
            double localV = (tileH > 0) ? static_cast<double>(y % tileH) / tileH : 0.5;

            bool isBorder = (localU < 0.04 || localU > 0.96 || localV < 0.04 || localV > 0.96);

            size_t idx = (static_cast<size_t>(y) * width + x) * 3;

            if (isBorder) {
                // Borda escura entre os ladrilhos
                tex.pixels[idx + 0] = 20;
                tex.pixels[idx + 1] = 20;
                tex.pixels[idx + 2] = 25;
            } else {
                // Seleciona uma cor determinística com base nas coordenadas do ladrilho
                int colorIndex = (tx * 3 + ty * 5) % 6;
                
                // Efeito sutil de brilho central no ladrilho
                double dx = localU - 0.5;
                double dy = localV - 0.5;
                double distFromCenter = std::sqrt(dx * dx + dy * dy);
                double glow = 1.0 - (distFromCenter * 0.45);

                tex.pixels[idx + 0] = static_cast<uint8_t>(palette[colorIndex][0] * glow);
                tex.pixels[idx + 1] = static_cast<uint8_t>(palette[colorIndex][1] * glow);
                tex.pixels[idx + 2] = static_cast<uint8_t>(palette[colorIndex][2] * glow);
            }
        }
    }

    return tex;
}

Color Texture::sample(double u, double v) const {
    if (!isValid() || channels < 3) {
        return Color(1.0, 0.0, 1.0); // Magenta como indicador visual de textura inválida
    }

    // Wrap (repetição) suportando corretamente valores negativos e maiores que 1.0
    u = u - std::floor(u);
    v = v - std::floor(v);

    // Converte coordenadas normalizadas [0, 1) para índices de pixel
    int x = static_cast<int>(u * width);
    int y = static_cast<int>(v * height);

    // Garante segurança contra imprecisões de ponto flutuante (ex: u = 0.9999999999999999)
    if (x < 0) x = 0;
    if (x >= width) x = width - 1;
    if (y < 0) y = 0;
    if (y >= height) y = height - 1;

    size_t idx = (static_cast<size_t>(y) * width + x) * channels;

    // Normaliza de [0, 255] para [0.0, 1.0]
    constexpr double inv255 = 1.0 / 255.0;
    double r = pixels[idx + 0] * inv255;
    double g = pixels[idx + 1] * inv255;
    double b = pixels[idx + 2] * inv255;

    return Color(r, g, b);
}