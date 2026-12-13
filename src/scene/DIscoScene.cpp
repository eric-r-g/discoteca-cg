#include "DiscoScene.h"

#include "../core/Light.h"
#include "../core/Material.h"
#include "../core/Texture.h"
#include "../math/Mat4.h"
#include "../objects/Cone.h"
#include "../objects/Cylinder.h"
#include "../objects/Mesh.h"
#include "../objects/Sphere.h"

#include <cmath>
#include <memory>

namespace {
constexpr double kPi = 3.14159265358979323846;

std::shared_ptr<Material> makeMaterial(const std::string& name,
                                       const Color& ka,
                                       const Color& kd,
                                       const Color& ks,
                                       double shininess,
                                       const Color& ke = Color{0.0, 0.0, 0.0}) {
    auto mat = std::make_shared<Material>();
    mat->name = name;
    mat->ka = ka;
    mat->kd = kd;
    mat->ks = ks;
    mat->ke = ke;
    mat->shininess = shininess;
    return mat;
}
} // namespace

void DiscoSceneBuilder::build(Scene& scene, const std::string& floorTexturePath) {
    scene.clear();
    scene.setBackgroundColor(Color{0.03, 0.02, 0.06});

    addRoomAndDanceFloor(scene, floorTexturePath);
    addDiscoBall(scene);

    // Dançarinos sobre a pista (y = 0.2 é o topo do piso)
    addRobloxDancer(scene, "Dancer1", Point3{8.5, 0.2, 10.5},  0.35, 2.2,
                    Color{0.95, 0.20, 0.45}, Color{0.15, 0.25, 0.75});
    addRobloxDancer(scene, "Dancer2", Point3{13.5, 0.2, 9.5}, -0.45, 1.8,
                    Color{0.15, 0.85, 0.75}, Color{0.20, 0.15, 0.35});

    // Mesas futuristas nas laterais
    addFuturisticTable(scene, "TableLeft",  Point3{3.5, 0.2, 12.0});
    addFuturisticTable(scene, "TableRight", Point3{18.5, 0.2, 12.0});

    addSpeakersAndDecor(scene);
    addLights(scene);
}

void DiscoSceneBuilder::applyCameraPreset(Camera& camera, CameraPreset preset) {
    camera.setWindow(-1.0, 1.0, -1.0, 1.0);
    camera.setFocalDistance(1.5);

    switch (preset) {
        case CameraPreset::Overview:
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{11.0, 6.0, 20.0}, Point3{11.0, 3.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::OnePointPerspective:
            // Eixo óptico paralelo ao eixo Z (1 ponto de fuga)
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{11.0, 4.0, 19.5}, Point3{11.0, 4.0, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::TwoPointPerspective:
            // Câmera rotacionada na horizontal, mas nivelada em Y (2 pontos de fuga)
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{2.5, 4.0, 18.5}, Point3{11.0, 4.0, 9.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::ThreePointPerspective:
            // Câmera elevada e inclinada para baixo (3 pontos de fuga)
            camera.setProjectionType(ProjectionType::Perspective);
            camera.lookAt(Point3{2.5, 8.2, 18.5}, Point3{11.0, 2.5, 9.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::OrthographicView:
            camera.setProjectionType(ProjectionType::Orthographic);
            camera.setWindow(-11.0, 11.0, -5.5, 5.5);
            camera.lookAt(Point3{11.0, 4.5, 20.0}, Point3{11.0, 4.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::ObliqueView:
            camera.setProjectionType(ProjectionType::Oblique);
            camera.setObliqueParams(0.5, 45.0); // Projeção Cabinet
            camera.setWindow(-11.0, 11.0, -5.5, 5.5);
            camera.lookAt(Point3{11.0, 4.5, 20.0}, Point3{11.0, 4.5, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;

        case CameraPreset::CloseUpDiscoBall:
            camera.setProjectionType(ProjectionType::Perspective);
            camera.setFocalDistance(2.2);
            camera.lookAt(Point3{11.0, 6.8, 14.0}, Point3{11.0, 7.0, 10.0}, Vec3{0.0, 1.0, 0.0});
            break;
    }
}

void DiscoSceneBuilder::addRoomAndDanceFloor(Scene& scene, const std::string& floorTexturePath) {
    
}

void DiscoSceneBuilder::addDiscoBall(Scene& scene) {
    
}

void DiscoSceneBuilder::addRobloxDancer(Scene& scene, const std::string& namePrefix,
                                        const Point3& basePos, double yawRad,
                                        double armRaiseRad, const Color& shirtColor,
                                        const Color& pantsColor) {

}

void DiscoSceneBuilder::addFuturisticTable(Scene& scene, const std::string& namePrefix,
                                           const Point3& basePos) {
    
}

void DiscoSceneBuilder::addSpeakersAndDecor(Scene& scene) {
    
}

void DiscoSceneBuilder::addLights(Scene& scene) {
    
}