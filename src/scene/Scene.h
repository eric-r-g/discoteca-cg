// src/scene/Scene.h
#pragma once
#include "../objects/Object.h"
#include <limits>
#include <memory>
#include <vector>

class Scene {
public:
    std::vector<std::unique_ptr<Object>> objects;

    void add(std::unique_ptr<Object> obj) {
        objects.push_back(std::move(obj));
    }

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& outRec, bool shadowMode = false) const {
        bool hitAnything = false;
        double closest = tMax;
        HitRecord temp;

        for (const auto& obj : objects) {
            if (shadowMode && !obj->castsShadow) continue;
            if (obj->intersect(ray, tMin, closest, temp)) {
                hitAnything = true;
                closest = temp.t;
                outRec = temp;
                if (shadowMode) return true; // para sombra, qualquer obstáculo já bloqueia
            }
        }
        return hitAnything;
    }

    // Função de Pick: retorna o objeto clicado (ou nullptr se clicar no fundo)
    const Object* pick(const Ray& ray) const {
        HitRecord rec;
        if (intersect(ray, 1e-4, std::numeric_limits<double>::infinity(), rec)) {
            return rec.object;
        }
        return nullptr;
    }
};