#pragma once

#include "../core/Camera.h"
#include "../core/Texture.h"
#include "../scene/Scene.h"

//presets para demonstrar requisitos de projecaoo e pontos de fuga
enum class CameraPreset {
    Overview,
    OnePointPerspective,
    TwoPointPerspective,
    ThreePointPerspective,
    OrthographicView,
    ObliqueView,
    CloseUpDiscoBall
};

class DiscoSceneBuilder {
public:
    //monta toda a discoteca estritamente no 1o octante
    static void build(Scene& scene, const std::string& floorTexturePath = "assets/textures/pista_danca.png");

    //aplica configurações prontas de câmera na cena
    static void applyCameraPreset(Camera& camera, CameraPreset preset);

private:
    static void addRoomAndDanceFloor(Scene& scene, const std::string& floorTexturePath);
    static void addDiscoBall(Scene& scene);
    static void addRobloxDancer(Scene& scene, const std::string& namePrefix,
                                const Point3& basePos, double yawRad,
                                double armRaiseRad, const Color& shirtColor,
                                const Color& pantsColor);
    static void addFuturisticTable(Scene& scene, const std::string& namePrefix,
                                   const Point3& basePos);
    static void addSpeakersAndDecor(Scene& scene); // Inclui exemplos de cisalhamento e espelho
    static void addLights(Scene& scene);
};