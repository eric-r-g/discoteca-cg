#ifndef MNUI_APP
#define MNUI_APP

// Dear ImGui: standalone example application for SDL2 + OpenGL
// (SDL is a cross-platform general purpose library for handling windows, inputs, OpenGL/Vulkan/Metal graphics context creation, etc.)

// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).
// - Introduction, links and more at the top of imgui.cpp

#include "../../deps/include/imgui.h"
#include "../../deps/include/imgui_impl_sdl2.h"
#include "../../deps/include/imgui_impl_opengl3.h"

#pragma once

// #include "core/Camera.h"
// #include "core/Renderer.h"
// #include "scene/DiscoScene.h"
// #include "scene/Scene.h"
#include <cstdint>
#include <cfloat>
#include <stdio.h>
#include <SDL2/SDL.h>
#include <string>
#include <iostream>
#include <vector>

#if defined(IMGUI_IMPL_OPENGL_ES2)
#include <SDL2/SDL_opengles2.h>
#else
#include <SDL2/SDL_opengl.h>
#endif
#ifdef _WIN32
#include <windows.h>        // SetProcessDPIAware()
#endif


// TODO: Ajeitar para verificar aqui o que é realmente necessário
class App{
    public:
        App();
        //~App();

        bool init();
        void run();
        void shutdown();

    private:
        void processEvents();
        void renderFrame();
        void uploadFramebufferToTexture();

        void drawUI();
        void drawViewportPanel(); //exibe a imagem renderizada + trata clique do Pick
        void drawCameraPanel(); //eye, at, up, d, xmin/xmax/ymin/ymax, zoom, projecoes, presets
        void drawLightsPanel(); //liga/desliga e edita Pontual, Spot, Direcional, Ambiente
        void drawPickInspectorPanel(); //mostra objeto clicado e permite aplicar transformações

        void handleViewportClick(int pixelX, int pixelY);

        int windowWidth_ = 1200;
        int windowHeight_ = 720;
        bool running_ = false;
        bool sceneDirty_ = true; //re-renderiza somente quando algum parametro muda

        uint32_t viewportTextureId_ = 0;

        // Scene scene_;
        // Camera camera_;
        // Renderer renderer_;
        // RenderSettings renderSettings_;
        // HitRecord lastPick_;
        ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
        SDL_Window* window;
        ImGuiIO* io;
        SDL_GLContext gl_context;

    private:
        
};

#endif