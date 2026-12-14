#include "DiscoScene.h"

#include "../core/Light.h"
#include "../core/Material.h"
#include "../core/Texture.h"
#include "../math/Mat4.h"
#include "../objects/Cone.h"
#include "../objects/Cylinder.h"
#include "../objects/Mesh.h"
#include "../objects/Sphere.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include <iostream>

namespace {
constexpr double kPi = 3.14159265358979323846;

std::shared_ptr<Material> makeMaterial(const std::string& name,
                                       const Color& ka, const Color& kd, const Color& ks,
                                       double shininess,
                                       const Color& ke = Color{0.0, 0.0, 0.0}) {
    auto mat = std::make_shared<Material>();
    mat->name = name;
    mat->ka = ka; mat->kd = kd; mat->ks = ks; mat->ke = ke;
    mat->shininess = shininess;
    return mat;
}

std::shared_ptr<Mesh> boxAt(const std::string& name,
                            double w, double h, double d,
                            const Point3& center, double yawRad,
                            std::shared_ptr<Material> mat) {
    auto box = Mesh::createBox(name, w, h, d, std::move(mat));
    box->setTransform(Mat4::translation(center.x, center.y, center.z) *
                      Mat4::rotationY(yawRad));
    return box;
}

void addVerticalWall(Scene& scene, const std::string& name,
                     const Vec3& v0, const Vec3& v1, const Vec3& v2, const Vec3& v3,
                     std::shared_ptr<Material> mat) {
    auto wall = std::make_shared<Mesh>(name, std::move(mat));
    wall->addQuad(v0, v1, v2, v3);
    wall->rebuildBounds();
    scene.addObject(wall);
}
} // namespace

// ============================================================================
// build
// ============================================================================
//
// Monta a cena inteira no 1º octante estrito (x, y, z > 0).
// Coordenadas-chave:
//   piso em y = 0.2  (plano XZ, com textura procedural/arquivo)
//   teto em y = 7.5
//   sala   x, z ∈ [2, 20]   (18 × 18)
//   tudo  ≥ y = 0.2         (nada abaixo, garante validação estrita)
//
void DiscoSceneBuilder::build(Scene& scene, const std::string& floorTexturePath) {
    scene.clear();
    scene.setBackgroundColor(Color{0.03, 0.02, 0.06});

    addRoomAndDanceFloor(scene, floorTexturePath);
    addDiscoBall(scene);

    // Dançarinos sobre a pista (piso em y = 0.2)
    addRobloxDancer(scene, "Dancer1", Point3{8.5,  0.2, 10.5},  0.35, 2.2,
                    Color{0.95, 0.20, 0.45}, Color{0.15, 0.25, 0.75});
    addRobloxDancer(scene, "Dancer2", Point3{13.5, 0.2, 9.5},  -0.45, 1.8,
                    Color{0.15, 0.85, 0.75}, Color{0.20, 0.15, 0.35});

    // Mesas futuristas nas laterais
    addFuturisticTable(scene, "TableLeft",  Point3{3.5,  0.2, 12.0});
    addFuturisticTable(scene, "TableRight", Point3{18.5, 0.2, 12.0});

    addSpeakersAndDecor(scene);
    addLights(scene);
}

// ============================================================================
// applyCameraPreset
// ============================================================================
void DiscoSceneBuilder::applyCameraPreset(Camera& camera, CameraPreset preset) {
    // Base comum
    camera.setWindow(-1.0, 1.0, -1.0, 1.0);
    camera.setFocalDistance(1.5);

    switch (preset) {
        case CameraPreset::Overview:
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{11.0, 6.0, 20.0},
                          Point3{11.0, 3.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::OnePointPerspective:
            // Eixo óptico paralelo a Z → 1 ponto de fuga
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{11.0, 4.0, 19.5},
                          Point3{11.0, 4.0, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::TwoPointPerspective:
            // Rotação em Y, sem inclinação em X → 2 pontos de fuga
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{2.5, 4.0, 18.5},
                          Point3{11.0, 4.0, 9.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::ThreePointPerspective:
            // Câmera elevada + inclinada → 3 pontos de fuga.
            // y = 6.5 mantém a câmera abaixo do teto (y = 7.5).
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{2.5, 6.5, 18.5},
                          Point3{11.0, 2.5, 9.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::OrthographicView:
            camera.setProjectionType(ProjectionType::Orthographic);
            camera.setWindow(-11.0, 11.0, -5.5, 5.5);
            camera.lookAt(Point3{11.0, 4.5, 20.0},
                          Point3{11.0, 4.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::ObliqueView:
            camera.setProjectionType(ProjectionType::Oblique);
            camera.setObliqueParams(0.5, 45.0);   // Cabinet
            camera.setWindow(-11.0, 11.0, -5.5, 5.5);
            camera.lookAt(Point3{11.0, 4.5, 20.0},
                          Point3{11.0, 4.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::CloseUpDiscoBall:
            camera.setProjectionType(ProjectionType::Perspective);
            camera.setFocalDistance(2.2);
            camera.lookAt(Point3{11.0, 6.8, 14.0},
                          Point3{11.0, 7.0, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;
    }
}

// ============================================================================
// addRoomAndDanceFloor
// ============================================================================
void DiscoSceneBuilder::addRoomAndDanceFloor(Scene& scene,
                                             const std::string& floorTexturePath) {
    constexpr double xMin = 2.0, xMax = 20.0;
    constexpr double zMin = 2.0, zMax = 20.0;
    constexpr double yFloor = 0.2;    // piso acima de 0 → 1º octante estrito
    constexpr double yCeil  = 7.5;
    constexpr double cx = (xMin + xMax) * 0.5;
    constexpr double cz = (zMin + zMax) * 0.5;
    constexpr double roomW = xMax - xMin;
    constexpr double roomD = zMax - zMin;

    auto wallMat = makeMaterial("RoomWall",
        Color{0.03, 0.01, 0.06}, Color{0.08, 0.04, 0.16},
        Color{0.20, 0.20, 0.25}, 32.0);
    auto ceilMat = makeMaterial("RoomCeiling",
        Color{0.02, 0.02, 0.02}, Color{0.04, 0.04, 0.04},
        Color{0.10, 0.10, 0.10}, 8.0);

    // Piso texturizado (procedural como fallback)
    auto floorMat = std::make_shared<Material>();
    floorMat->name      = "DanceFloor";
    floorMat->ka        = Color{0.02, 0.02, 0.02};
    floorMat->kd        = Color{0.95, 0.95, 0.95};
    floorMat->ks        = Color{0.80, 0.80, 0.80};
    floorMat->shininess = 200.0;

    auto tex = std::make_shared<Texture>();
    if (floorTexturePath.empty() || !tex->loadFromFile(floorTexturePath)) {
        *tex = Texture::createDiscoFloorProcedural(1024, 1024, 8);
    }
    floorMat->diffuseTexture = tex;
    floorMat->uvScaleU = 3.0;
    floorMat->uvScaleV = 3.0;

    // Piso
    {
        auto floor = Mesh::createPlaneXZ("DanceFloor", roomW, roomD, floorMat);
        floor->setTransform(Mat4::translation(cx, yFloor, cz));
        scene.addObject(floor);
    }

    // Teto (plano XZ rotacionado 180° em X para facear -y)
    {
        auto ceil = Mesh::createPlaneXZ("Ceiling", roomW, roomD, ceilMat);
        ceil->setTransform(Mat4::translation(cx, yCeil, cz) *
                           Mat4::rotationX(kPi));
        scene.addObject(ceil);
    }

    // Paredes — CCW vistas de dentro → normal externa aponta para o interior
    addVerticalWall(scene, "WallBack",
        Vec3{xMin, yFloor, zMin}, Vec3{xMax, yFloor, zMin},
        Vec3{xMax, yCeil,  zMin}, Vec3{xMin, yCeil,  zMin}, wallMat);
    addVerticalWall(scene, "WallFront",
        Vec3{xMax, yFloor, zMax}, Vec3{xMin, yFloor, zMax},
        Vec3{xMin, yCeil,  zMax}, Vec3{xMax, yCeil,  zMax}, wallMat);
    addVerticalWall(scene, "WallLeft",
        Vec3{xMin, yFloor, zMax}, Vec3{xMin, yFloor, zMin},
        Vec3{xMin, yCeil,  zMin}, Vec3{xMin, yCeil,  zMax}, wallMat);
    addVerticalWall(scene, "WallRight",
        Vec3{xMax, yFloor, zMin}, Vec3{xMax, yFloor, zMax},
        Vec3{xMax, yCeil,  zMax}, Vec3{xMax, yCeil,  zMin}, wallMat);
}

// ============================================================================
// addDiscoBall
// ============================================================================
// Textura procedural de bola de espelhos: grade de "tiles" com brilho
// e cor ligeiramente variáveis por célula, e rejunte escuro entre elas.
Texture createDiscoBallProcedural(int width = 512, int height = 256,
                                  int cols = 16, int rows = 8) {
    Texture tex;
    tex.width    = width;
    tex.height   = height;
    tex.channels = 3;
    tex.pixels.resize(static_cast<std::size_t>(width) * height * 3);

    auto hash = [](uint32_t x, uint32_t y) -> uint32_t {
        uint32_t h = x * 73856093u ^ y * 19349663u;
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        h ^= h >> 15;
        return h;
    };

    const int groutX = std::max(1, (width  / cols) / 10);
    const int groutY = std::max(1, (height / rows) / 10);

    for (int y = 0; y < height; ++y) {
        const int row    = (y * rows) / height;
        const int localY = (y * rows) % height;

        for (int x = 0; x < width; ++x) {
            const int col    = (x * cols) / width;
            const int localX = (x * cols) % width;

            const uint32_t h = hash(static_cast<uint32_t>(col),
                                    static_cast<uint32_t>(row));
            const double base = 0.55 + ((h & 0xFF) / 255.0) * 0.45;

            double r = base * (0.85 + ((h >>  8) & 0xFF) / 255.0 * 0.15);
            double g = base * (0.85 + ((h >> 16) & 0xFF) / 255.0 * 0.15);
            double b = base * (0.85 + ((h >> 24) & 0xFF) / 255.0 * 0.15);

            if (localX < groutX || localY < groutY) {
                r = g = b = 0.15;   // rejunte escuro
            }

            const std::size_t idx = (static_cast<std::size_t>(y) * width + x) * 3;
            tex.pixels[idx + 0] = static_cast<uint8_t>(std::lround(std::clamp(r, 0.0, 1.0) * 255.0));
            tex.pixels[idx + 1] = static_cast<uint8_t>(std::lround(std::clamp(g, 0.0, 1.0) * 255.0));
            tex.pixels[idx + 2] = static_cast<uint8_t>(std::lround(std::clamp(b, 0.0, 1.0) * 255.0));
        }
    }
    return tex;
}

void DiscoSceneBuilder::addDiscoBall(Scene& scene) {
    const Point3 center{11.0, 6.8, 10.0};
    constexpr double radius = 0.5;
    constexpr double ceilY  = 7.5;

    // --- Material da bola com textura ---
    // ks = 1.0 e shininess = 800 continuam: a textura dá o padrão dos
    // espelhinhos (difuso), o especular dá os brilhos coloridos das luzes.
    auto ballMat = std::make_shared<Material>();
    ballMat->name      = "DiscoBall";
    ballMat->ka        = Color{0.02, 0.02, 0.02};
    ballMat->kd        = Color{0.90, 0.90, 0.90};
    ballMat->ks        = Color{1.00, 1.00, 1.00};
    ballMat->shininess = 800.0;

    auto ballTex = std::make_shared<Texture>();
    // TODO: Padronizar onde os caminhos das texturas são definidos
    static const char* const kBallTexPath = "assets/textures/globo_danca.png";
    if (!ballTex->loadFromFile(kBallTexPath)) {
        *ballTex = createDiscoBallProcedural(512, 256, 16, 8);
    }
    ballMat->diffuseTexture = ballTex;
    ballMat->uvScaleU = 1.0;
    ballMat->uvScaleV = 1.0;

    auto cableMat = makeMaterial("Cable",
        Color{0.02, 0.02, 0.02}, Color{0.08, 0.08, 0.08},
        Color{0.30, 0.30, 0.30}, 32.0);

    // Bola (agora com textura)
    {
        auto ball = std::make_shared<Sphere>("DiscoBall", radius, ballMat);
        ball->setTransform(Mat4::translation(center.x, center.y, center.z));
        scene.addObject(ball);
    }

    // Cabo
    {
        const double cableBase = center.y + radius;
        const double cableLen  = ceilY - cableBase;
        auto cable = std::make_shared<Cylinder>("Cable", 0.015, cableLen, cableMat);
        cable->setTransform(Mat4::translation(center.x, cableBase, center.z));
        scene.addObject(cable);
    }

    // Canopy (cone canônico invertido)
    {
        auto canopy = std::make_shared<Cone>("Canopy", 0.18, 0.10, cableMat);
        canopy->setTransform(Mat4::translation(center.x, ceilY, center.z) *
                             Mat4::rotationX(kPi));
        scene.addObject(canopy);
    }
}

// ============================================================================
// addRobloxDancer
// ============================================================================
void DiscoSceneBuilder::addRobloxDancer(Scene& scene, const std::string& namePrefix,
                                        const Point3& basePos, double yawRad,
                                        double armRaiseRad, const Color& shirtColor,
                                        const Color& pantsColor) {
    auto skinMat = makeMaterial(namePrefix + "_Skin",
        Color{0.15, 0.08, 0.05}, Color{0.85, 0.65, 0.45},
        Color{0.15, 0.15, 0.15}, 16.0);
    auto shirtMat = makeMaterial(namePrefix + "_Shirt",
        Color{0.10, 0.10, 0.10}, shirtColor,
        Color{0.25, 0.25, 0.25}, 32.0);
    auto pantsMat = makeMaterial(namePrefix + "_Pants",
        Color{0.10, 0.10, 0.10}, pantsColor,
        Color{0.25, 0.25, 0.25}, 32.0);

    constexpr double headS  = 0.32;
    constexpr double torsoW = 0.50, torsoH = 0.60, torsoD = 0.28;
    constexpr double armW   = 0.16, armH   = 0.55, armD   = 0.16;
    constexpr double legW   = 0.20, legH   = 0.65, legD   = 0.24;

    const Mat4 root = Mat4::translation(basePos.x, basePos.y, basePos.z) *
                      Mat4::rotationY(yawRad);

    auto addPart = [&](const std::string& nm, double w, double h, double d,
                       double lx, double ly, double lz,
                       std::shared_ptr<Material> m) {
        auto box = Mesh::createBox(nm, w, h, d, std::move(m));
        box->setTransform(root * Mat4::translation(lx, ly, lz));
        scene.addObject(box);
    };

    // Pernas
    const double yLeg = legH * 0.5;
    for (int sgn : {-1, 1}) {
        const std::string suf = (sgn < 0) ? "_L" : "_R";
        addPart(namePrefix + "_Leg" + suf, legW, legH, legD,
                sgn * torsoW * 0.25, yLeg, 0.0, pantsMat);
    }

    // Torso
    const double yTorso = legH + torsoH * 0.5;
    addPart(namePrefix + "_Torso", torsoW, torsoH, torsoD,
            0.0, yTorso, 0.0, shirtMat);

    // Cabeça
    const double yHead = legH + torsoH + headS * 0.5;
    addPart(namePrefix + "_Head", headS, headS, headS,
            0.0, yHead, 0.0, skinMat);

    // Braços (pivô no ombro, girados em Z)
    const double shoulderY = legH + torsoH * 0.90;
    for (int sgn : {-1, 1}) {
        const std::string suf = (sgn < 0) ? "_L" : "_R";
        const double shoulderX = sgn * (torsoW * 0.5 + armW * 0.5);

        auto arm = Mesh::createBox(namePrefix + "_Arm" + suf, armW, armH, armD, shirtMat);
        const Mat4 armLocal =
            Mat4::translation(shoulderX, shoulderY, 0.0) *
            Mat4::rotationZ(sgn * armRaiseRad) *
            Mat4::translation(0.0, -armH * 0.5, 0.0);
        arm->setTransform(root * armLocal);
        scene.addObject(arm);
    }
}

// ============================================================================
// addFuturisticTable
// ============================================================================
void DiscoSceneBuilder::addFuturisticTable(Scene& scene, const std::string& namePrefix,
                                           const Point3& basePos) {
    auto metalMat = makeMaterial(namePrefix + "_Metal",
        Color{0.04, 0.04, 0.05}, Color{0.25, 0.25, 0.30},
        Color{0.90, 0.90, 0.95}, 128.0);
    auto topMat = makeMaterial(namePrefix + "_Top",
        Color{0.02, 0.02, 0.03}, Color{0.10, 0.05, 0.20},
        Color{0.50, 0.50, 0.55}, 64.0);
    auto glowMat = makeMaterial(namePrefix + "_Glow",
        Color{0.05, 0.05, 0.05}, Color{0.30, 0.70, 0.95},
        Color{0.00, 0.00, 0.00}, 8.0,
        Color{0.30, 0.70, 1.20});

    constexpr double pedR = 0.08, pedH = 0.85;
    constexpr double topR = 0.55, topH = 0.05;
    constexpr double ringH = 0.02;

    {
        auto ped = std::make_shared<Cylinder>(namePrefix + "_Pedestal", pedR, pedH, metalMat);
        ped->setTransform(Mat4::translation(basePos.x, basePos.y, basePos.z));
        scene.addObject(ped);
    }
    {
        auto top = std::make_shared<Cylinder>(namePrefix + "_Top", topR, topH, topMat);
        top->setTransform(Mat4::translation(basePos.x, basePos.y + pedH, basePos.z));
        scene.addObject(top);
    }
    {
        auto ring = std::make_shared<Cylinder>(namePrefix + "_Ring",
                                               topR * 1.02, ringH, glowMat);
        ring->setTransform(Mat4::translation(basePos.x,
                                             basePos.y + pedH + topH - ringH,
                                             basePos.z));
        scene.addObject(ring);
    }
}

// ============================================================================
// addSpeakersAndDecor  —  inclui exemplos de cisalhamento e espelho
// ============================================================================
void DiscoSceneBuilder::addSpeakersAndDecor(Scene& scene) {
    auto cabinetMat = makeMaterial("SpeakerCabinet",
        Color{0.02, 0.02, 0.02}, Color{0.05, 0.05, 0.05},
        Color{0.15, 0.15, 0.15}, 16.0);
    auto grilleMat = makeMaterial("SpeakerGrille",
        Color{0.02, 0.02, 0.02}, Color{0.08, 0.08, 0.08},
        Color{0.30, 0.30, 0.30}, 32.0);

    constexpr double cabW = 0.80, cabH = 1.40, cabD = 0.70;
    constexpr double yBase = 0.2;   // base dos speakers = nível do piso

    // --- [CISALHAMENTO] ----------------------------------------------------
    // Tweeter em cima de cada cabinet, com shear que inclina o topo em +z.
    // Convenção Mat4::shear(xy, xz, yx, yz, zx, zy) → coord += coef * outra.
    // Aqui: z += 2.5 * y (topo desloca 2.5 * h/2 ≈ 0.19 em +z).
    // O cisalhamento pivota na BASE da caixa (não no centro), para o pé
    // permanecer apoiado no topo do cabinet.
    auto makeShearedTweeter = [&](const std::string& nm, const Point3& basePos) {
        constexpr double tw = 0.40, th = 0.15, td = 0.40;
        auto tw_mesh = Mesh::createBox(nm, tw, th, td, grilleMat);

        const Mat4 shear_z = Mat4::shear(0.0, 0.0, 0.0, 0.0, 0.0, 2.5);

        // Cadeia: local → (base p/ origem) → shear → (origem p/ centro) → mundo
        const Mat4 base_to_origin   = Mat4::translation(0.0, +th * 0.5, 0.0);
        const Mat4 origin_to_center = Mat4::translation(0.0, -th * 0.5, 0.0);
        const Mat4 to_world = Mat4::translation(basePos.x,
                                                basePos.y + th * 0.5,
                                                basePos.z);

        tw_mesh->setTransform(to_world * origin_to_center * shear_z * base_to_origin);
        scene.addObject(tw_mesh);
    };

    const Point3 corners[] = {
        { 3.0, yBase,  3.0}, {19.0, yBase,  3.0},
        { 3.0, yBase, 19.0}, {19.0, yBase, 19.0},
    };

    for (std::size_t i = 0; i < std::size(corners); ++i) {
        const Point3& p = corners[i];
        const Point3 cabCenter{p.x, p.y + cabH * 0.5, p.z};

        auto cab = Mesh::createSpeakerCabinet(
            "Speaker" + std::to_string(i), cabW, cabH, cabD, cabinetMat);
        cab->setTransform(Mat4::translation(cabCenter.x, cabCenter.y, cabCenter.z));
        scene.addObject(cab);

        makeShearedTweeter("Tweeter" + std::to_string(i),
                           Point3{p.x, p.y + cabH, p.z});
    }

    // --- [ESPELHO] ---------------------------------------------------------
    // Duas lâmpadas de parede: a da esquerda é o "original"; a da direita é
    // gerada espelhando-a pelo plano x = 11 (centro da sala).
    //
    // Efeito de borda: `mirrorArbitraryPlane` tem det = -1, então a malha
    // espelhada fica com winding invertido. Como o `HitRecord::setFaceNormal`
    // reorienta a normal contra o raio, o *shading* continua correto (só não
    // há culling de backface de qualquer forma em ray tracing).
    auto lampMat = makeMaterial("WallLamp",
        Color{0.10, 0.10, 0.10}, Color{0.20, 0.20, 0.20},
        Color{0.00, 0.00, 0.00}, 8.0,
        Color{1.00, 0.40, 1.00});   // emissivo magenta (renderer deve somar ke)

    const Point3 lampBase{5.0, 5.0, 2.15};
    auto lampL = boxAt("WallLampL", 0.30, 0.30, 0.15, lampBase, 0.0, lampMat);
    scene.addObject(lampL);

    // Clona a transformação da lâmpada esquerda e aplica o espelho por cima.
    // `applyTransform` pré-multiplica: novo = M_espelho * M_lampL.
    auto lampR = boxAt("WallLampR", 0.30, 0.30, 0.15, lampBase, 0.0, lampMat);
    lampR->applyTransform(Mat4::mirrorArbitraryPlane(
        Point3{11.0, 0.0, 0.0}, Vec3{1.0, 0.0, 0.0}));
    scene.addObject(lampR);
}

// ============================================================================
// addLights
// ============================================================================
void DiscoSceneBuilder::addLights(Scene& scene) {
    scene.addLight(Light::createAmbient("AmbientMain", Color{0.15, 0.10, 0.20}));

    const struct { const char* name; Point3 pos; Color col; } pts[] = {
        {"RedPoint",    { 5.0, 4.5,  5.0}, {1.0, 0.10, 0.10}},
        {"GreenPoint",  {17.0, 4.5,  5.0}, {0.10, 1.00, 0.10}},
        {"BluePoint",   { 5.0, 4.5, 17.0}, {0.10, 0.10, 1.00}},
        {"MagentaPoint",{17.0, 4.5, 17.0}, {1.00, 0.10, 1.00}},
    };
    for (const auto& p : pts) {
        Light l = Light::createPoint(p.name, p.pos, p.col);
        l.attConstant  = 0.5;
        l.attLinear    = 0.2;
        l.attQuadratic = 0.02;
        scene.addLight(l);
    }

    {
        Point3 from{11.0, 7.0, 12.0};
        Point3 target{8.5, 0.2, 10.5}; // Dancer1
        Light spot = Light::createSpot("DanceSpot",
            from, target - from,
            Color{1.0, 1.0, 0.8}, 15.0, 30.0);
        spot.attConstant  = 0.2;
        spot.attLinear    = 0.10;
        spot.attQuadratic = 0.01;
        spot.spotExponent = 2.0;
        scene.addLight(spot);
    }

    {
        const Point3 from{5.0, 5.5, 15.0};
        const Point3 to  {11.0, 6.8, 10.0};
        Light ballSpot = Light::createSpot("BallSpot",
            from, to - from, Color{1.0, 0.9, 0.8}, 8.0, 25.0);
        ballSpot.spotExponent = 4.0;
        scene.addLight(ballSpot);
    }

    scene.addLight(Light::createDirectional("FillDir",
        Vec3{-0.3, -1.0, -0.2}, Color{0.18, 0.18, 0.22}));
}