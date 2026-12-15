#include "app.h"

// =============================================================================
// Ciclo de vida
// =============================================================================
App::App() : window(nullptr), io(nullptr), gl_context(nullptr) {
}

bool App::init() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "SDL_Init falhou: " << SDL_GetError() << "\n";
        return false;
    }

#if defined(IMGUI_IMPL_OPENGL_ES2)
    const char* glsl_version = "#version 100";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    const char* glsl_version = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    window = SDL_CreateWindow("Disco Scene",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              windowWidth_, windowHeight_,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "SDL_CreateWindow falhou: " << SDL_GetError() << "\n";
        return false;
    }

    gl_context = SDL_GL_CreateContext(window);
    if (!gl_context) {
        std::cerr << "SDL_GL_CreateContext falhou: " << SDL_GetError() << "\n";
        return false;
    }
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // vsync

    // --- ImGui ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    io = &ImGui::GetIO();
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // --- Textura do viewport ---
    GLuint tex = 0;
    glGenTextures(1, &tex);
    viewportTextureId_ = static_cast<uint32_t>(tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    // --- Cena ---
    DiscoSceneBuilder::build(scene_, "assets/textures/pista_danca.png");
    DiscoSceneBuilder::applyCameraPreset(camera_, CameraPreset::Overview);

    // --- Renderer ---
    renderSettings_.width  = 600;
    renderSettings_.height = 600;
    renderer_.resize(renderSettings_.width, renderSettings_.height);

    sceneDirty_ = true;
    running_    = true;
    return true;
}

void App::run() {
    while (running_) {
        processEvents();

        // ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // UI primeiro (para capturar mudanças de estado nesta frame)
        drawUI();

        // Render ImGui
        ImGui::Render();
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }
}

void App::shutdown() {
    if (viewportTextureId_ != 0) {
        GLuint tex = static_cast<GLuint>(viewportTextureId_);
        glDeleteTextures(1, &tex);
        viewportTextureId_ = 0;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    if (gl_context) { SDL_GL_DeleteContext(gl_context); gl_context = nullptr; }
    if (window)     { SDL_DestroyWindow(window);         window     = nullptr; }
    SDL_Quit();
}

// =============================================================================
// Eventos
// =============================================================================
void App::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);

        if (event.type == SDL_QUIT) { running_ = false; break; }

        if (event.type == SDL_WINDOWEVENT &&
            event.window.event == SDL_WINDOWEVENT_CLOSE &&
            event.window.windowID == SDL_GetWindowID(window)) {
            running_ = false;
            break;
        }
    }
}

// =============================================================================
// Render
// =============================================================================
void App::renderFrame() {
    renderer_.resize(renderSettings_.width, renderSettings_.height);
    renderer_.render(scene_, camera_, renderSettings_);
    uploadFramebufferToTexture();
}

void App::uploadFramebufferToTexture() {
    const auto& fb = renderer_.getFramebufferRGBA();
    const int w = renderer_.getWidth();
    const int h = renderer_.getHeight();
    if (fb.empty() || w <= 0 || h <= 0 || viewportTextureId_ == 0) return;

    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(viewportTextureId_));
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, fb.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

// =============================================================================
// UI
// =============================================================================
void App::drawUI() {
    drawViewportPanel();
    drawCameraPanel();
    drawLightsPanel();
    drawPickInspectorPanel();
}

void App::drawViewportPanel() {
    ImGui::Begin("Viewport");

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x > 0 && avail.y > 0 && viewportTextureId_ != 0) {
        const float aspect = static_cast<float>(renderer_.getWidth()) /
                             static_cast<float>(renderer_.getHeight());

        ImVec2 imgSize;
        if (avail.x / avail.y > aspect) {
            imgSize.y = avail.y;
            imgSize.x = imgSize.y * aspect;
        } else {
            imgSize.x = avail.x;
            imgSize.y = imgSize.x / aspect;
        }

        const ImVec2 cursor = ImGui::GetCursorScreenPos();
        const ImVec2 offset((avail.x - imgSize.x) * 0.5f, (avail.y - imgSize.y) * 0.5f);
        const ImVec2 imagePos(cursor.x + offset.x, cursor.y + offset.y);

        ImGui::SetCursorScreenPos(imagePos);
        ImGui::Image((ImTextureID)(intptr_t)viewportTextureId_, imgSize);

        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const float u = (mouse.x - imagePos.x) / imgSize.x;
            const float v = (mouse.y - imagePos.y) / imgSize.y;
            if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
                const int px = static_cast<int>(u * renderer_.getWidth());
                const int py = static_cast<int>(v * renderer_.getHeight());
                handleViewportClick(px, py);
            }
        }
    } else {
        ImGui::Text("Viewport indisponivel.");
    }

    ImGui::End();
}

void App::drawCameraPanel() {
    ImGui::Begin("Camera & Render");

    if (!sceneDirty_) {
        const ImVec4 sceneDirtyColor = ImVec4(0.60f, 0.60f, 0.60f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Button,        sceneDirtyColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, sceneDirtyColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  sceneDirtyColor);
    }

    bool bRenderFrame = ImGui::Button("Render image");
    
    if (!sceneDirty_) {
        ImGui::PopStyleColor(3);
    }

    if (sceneDirty_ && bRenderFrame) {
        renderFrame();
        sceneDirty_ = false;
        bRenderFrame = false;
    }

    if (ImGui::CollapsingHeader("Render Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        int w = renderSettings_.width;
        int h = renderSettings_.height;
        bool changed = false;
        changed |= ImGui::DragInt("Width",  &w, 1, 100, 4096);
        changed |= ImGui::DragInt("Height", &h, 1, 100, 4096);
        if (changed) {
            renderSettings_.width  = w;
            renderSettings_.height = h;
            sceneDirty_ = true;
        }

        bool shadows = renderSettings_.enableShadows;
        if (ImGui::Checkbox("Enable Shadows", &shadows)) {
            renderSettings_.enableShadows = shadows;
            sceneDirty_ = true;
        }

        float eps = static_cast<float>(renderSettings_.shadowEpsilon);
        if (ImGui::DragFloat("Shadow Epsilon", &eps, 0.0001f, 0.0f, 0.1f, "%.6f")) {
            renderSettings_.shadowEpsilon = eps;
            sceneDirty_ = true;
        }

        int threads = renderSettings_.numThreads;
        if (ImGui::DragInt("Threads (0=auto)", &threads, 1, 0, 64)) {
            renderSettings_.numThreads = threads;
            sceneDirty_ = true;
        }
    }

    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Eye
        {
            float e[3] = { (float)camera_.getEye().x, (float)camera_.getEye().y, (float)camera_.getEye().z };
            if (ImGui::DragFloat3("Eye", e, 0.1f)) {
                camera_.lookAt(Point3(e[0], e[1], e[2]), camera_.getAt(), camera_.getUp());
                sceneDirty_ = true;
            }
        }
        // At
        {
            float a[3] = { (float)camera_.getAt().x, (float)camera_.getAt().y, (float)camera_.getAt().z };
            if (ImGui::DragFloat3("At", a, 0.1f)) {
                camera_.lookAt(camera_.getEye(), Point3(a[0], a[1], a[2]), camera_.getUp());
                sceneDirty_ = true;
            }
        }
        // Up
        {
            float up[3] = { (float)camera_.getUp().x, (float)camera_.getUp().y, (float)camera_.getUp().z };
            if (ImGui::DragFloat3("Up", up, 0.05f)) {
                camera_.lookAt(camera_.getEye(), camera_.getAt(), Vec3(up[0], up[1], up[2]));
                sceneDirty_ = true;
            }
        }

        // Focal distance
        {
            float d = static_cast<float>(camera_.getFocalDistance());
            if (ImGui::DragFloat("Focal Distance", &d, 0.05f, 0.01f, 100.0f)) {
                camera_.setFocalDistance(d);
                sceneDirty_ = true;
            }
        }

        // Window
        {
            float xmin = (float)camera_.getXMin(), xmax = (float)camera_.getXMax();
            float ymin = (float)camera_.getYMin(), ymax = (float)camera_.getYMax();
            bool changed = false;
            changed |= ImGui::DragFloat("X Min", &xmin, 0.05f);
            changed |= ImGui::DragFloat("X Max", &xmax, 0.05f);
            changed |= ImGui::DragFloat("Y Min", &ymin, 0.05f);
            changed |= ImGui::DragFloat("Y Max", &ymax, 0.05f);
            if (changed) {
                camera_.setWindow(xmin, xmax, ymin, ymax);
                sceneDirty_ = true;
            }
        }

        // Zoom
        if (ImGui::Button("Zoom In"))  { camera_.zoomIn();  sceneDirty_ = true; }
        ImGui::SameLine();
        if (ImGui::Button("Zoom Out")) { camera_.zoomOut(); sceneDirty_ = true; }

        // Projection type
        {
            int proj = static_cast<int>(camera_.getProjectionType());
            const char* names[] = { "Perspective", "Orthographic", "Oblique" };
            if (ImGui::Combo("Projection", &proj, names, IM_ARRAYSIZE(names))) {
                camera_.setProjectionType(static_cast<ProjectionType>(proj));
                sceneDirty_ = true;
            }
        }

        // Oblique params
        if (camera_.getProjectionType() == ProjectionType::Oblique) {
            float f = (float)camera_.getObliqueFactor();
            float a = (float)camera_.getObliqueAngleDeg();
            bool changed = false;
            changed |= ImGui::SliderFloat("Oblique Factor", &f, 0.0f, 1.0f);
            changed |= ImGui::SliderFloat("Oblique Angle",  &a, 0.0f, 90.0f);
            if (changed) {
                camera_.setObliqueParams(f, a);
                sceneDirty_ = true;
            }
        }
    }

    if (ImGui::CollapsingHeader("Presets")) {
        const char* names[] = {
            "Overview", "1-Point", "2-Point", "3-Point",
            "Orthographic", "Oblique", "Close-up Ball"
        };
        for (int i = 0; i < 7; ++i) {
            if (ImGui::Button(names[i])) {
                DiscoSceneBuilder::applyCameraPreset(camera_, static_cast<CameraPreset>(i));
                sceneDirty_ = true;
            }
            if ((i % 2) == 0) ImGui::SameLine();
        }
    }

    ImGui::End();
}

void App::drawLightsPanel() {
    ImGui::Begin("Lights");

    auto& lights = scene_.getLights();
    for (size_t i = 0; i < lights.size(); ++i) {
        auto& light = lights[i];
        ImGui::PushID(static_cast<int>(i));

        bool enabled = light.enabled;
        if (ImGui::Checkbox(light.name.c_str(), &enabled)) {
            light.enabled = enabled;
            sceneDirty_ = true;
        }

        if (ImGui::TreeNode("Settings")) {
            // Intensidade
            float col[3] = { (float)light.intensity.x, (float)light.intensity.y, (float)light.intensity.z };
            if (ImGui::ColorEdit3("Intensity", col)) {
                light.intensity = Color(col[0], col[1], col[2]);
                sceneDirty_ = true;
            }

            // Posição (Point/Spot)
            if (light.type == LightType::Point || light.type == LightType::Spot) {
                float p[3] = { (float)light.position.x, (float)light.position.y, (float)light.position.z };
                if (ImGui::DragFloat3("Position", p, 0.1f)) {
                    light.position = Point3(p[0], p[1], p[2]);
                    sceneDirty_ = true;
                }
            }

            // Direção (Spot/Directional)
            if (light.type == LightType::Spot || light.type == LightType::Directional) {
                float d[3] = { (float)light.direction.x, (float)light.direction.y, (float)light.direction.z };
                if (ImGui::DragFloat3("Direction", d, 0.05f)) {
                    Vec3 n(d[0], d[1], d[2]);
                    if (n.lengthSquared() > 1e-12) light.direction = n.normalized();
                    sceneDirty_ = true;
                }
            }

            // Parâmetros de Spot
            if (light.type == LightType::Spot) {
                float inner = (float)light.innerAngleDeg;
                float outer = (float)light.outerAngleDeg;
                float expo  = (float)light.spotExponent;
                bool changed = false;
                changed |= ImGui::SliderFloat("Inner Angle",   &inner, 0.0f, 90.0f);
                changed |= ImGui::SliderFloat("Outer Angle",   &outer, 0.0f, 90.0f);
                changed |= ImGui::SliderFloat("Spot Exponent", &expo,  0.0f, 32.0f);
                if (changed) {
                    light.innerAngleDeg = inner;
                    light.outerAngleDeg = outer;
                    light.spotExponent  = expo;
                    sceneDirty_ = true;
                }
            }

            // Atenuação (Point/Spot)
            if (light.type == LightType::Point || light.type == LightType::Spot) {
                float c = (float)light.attConstant;
                float l = (float)light.attLinear;
                float q = (float)light.attQuadratic;
                bool changed = false;
                changed |= ImGui::DragFloat("Att Constant",  &c, 0.01f, 0.0f, 10.0f);
                changed |= ImGui::DragFloat("Att Linear",    &l, 0.01f, 0.0f, 10.0f);
                changed |= ImGui::DragFloat("Att Quadratic", &q, 0.01f, 0.0f, 10.0f);
                if (changed) {
                    light.attConstant  = c;
                    light.attLinear    = l;
                    light.attQuadratic = q;
                    sceneDirty_ = true;
                }
            }

            ImGui::TreePop();
        }

        ImGui::PopID();
    }

    ImGui::End();
}

void App::drawPickInspectorPanel() {
    ImGui::Begin("Pick Inspector");

    if (!lastPick_.hit()) {
        ImGui::Text("Clique no viewport para selecionar um objeto.");
        ImGui::End();
        return;
    }

    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;

    Object* obj = lastPick_.object;
    ImGui::Text("Object: %s", obj->getName().c_str());
    ImGui::Text("Type ID: %d", static_cast<int>(obj->getType()));
    ImGui::Text("t = %.4f", lastPick_.t);
    ImGui::Text("Point: (%.3f, %.3f, %.3f)",
                lastPick_.point.x, lastPick_.point.y, lastPick_.point.z);
    ImGui::Text("Normal: (%.3f, %.3f, %.3f)",
                lastPick_.normal.x, lastPick_.normal.y, lastPick_.normal.z);
    ImGui::Text("UV: (%.3f, %.3f)", lastPick_.uv.u, lastPick_.uv.v);
    ImGui::Text("Front Face: %s", lastPick_.frontFace ? "yes" : "no");

    // --- Translação ---
    ImGui::Separator();
    ImGui::Text("Translation");

    static float step = 0.1f;
    ImGui::DragFloat("Step", &step, 0.01f, 0.001f, 5.0f);

    if (ImGui::Button("+X")) { obj->applyTransform(Mat4::translation( step, 0, 0)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("-X")) { obj->applyTransform(Mat4::translation(-step, 0, 0)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("+Y")) { obj->applyTransform(Mat4::translation(0,  step, 0)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("-Y")) { obj->applyTransform(Mat4::translation(0, -step, 0)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("+Z")) { obj->applyTransform(Mat4::translation(0, 0,  step)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("-Z")) { obj->applyTransform(Mat4::translation(0, 0, -step)); sceneDirty_ = true; }

    // --- Rotação nos eixos X, Y, Z ---
    ImGui::Separator();
    ImGui::Text("Rotation (Axes)");

    static float angleDeg = 15.0f;
    ImGui::DragFloat("Angle (deg)", &angleDeg, 1.0f, 0.1f, 180.0f);
    const double rad = static_cast<double>(angleDeg) * kDegToRad;

    if (ImGui::Button("Rot +X")) { obj->applyTransform(Mat4::rotationX( rad)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("Rot -X")) { obj->applyTransform(Mat4::rotationX(-rad)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("Rot +Y")) { obj->applyTransform(Mat4::rotationY( rad)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("Rot -Y")) { obj->applyTransform(Mat4::rotationY(-rad)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("Rot +Z")) { obj->applyTransform(Mat4::rotationZ( rad)); sceneDirty_ = true; }
    ImGui::SameLine();
    if (ImGui::Button("Rot -Z")) { obj->applyTransform(Mat4::rotationZ(-rad)); sceneDirty_ = true; }

    // --- Rotação em Eixo Arbitrário ---
    if (ImGui::TreeNode("Arbitrary Axis Rotation")) {
        static float axisPoint[3] = { 0.0f, 0.0f, 0.0f };
        static float axisDir[3]   = { 0.0f, 1.0f, 0.0f };

        ImGui::DragFloat3("Axis Point", axisPoint, 0.1f);
        if (ImGui::Button("Use Pick Point##Axis")) {
            axisPoint[0] = static_cast<float>(lastPick_.point.x);
            axisPoint[1] = static_cast<float>(lastPick_.point.y);
            axisPoint[2] = static_cast<float>(lastPick_.point.z);
        }
        ImGui::DragFloat3("Axis Dir", axisDir, 0.05f);

        Vec3 dir(axisDir[0], axisDir[1], axisDir[2]);
        Point3 pt(axisPoint[0], axisPoint[1], axisPoint[2]);

        if (ImGui::Button("Rotate +Axis")) {
            if (dir.lengthSquared() > 1e-12) {
                obj->applyTransform(Mat4::rotationArbitraryAxis(pt, dir, rad));
                sceneDirty_ = true;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Rotate -Axis")) {
            if (dir.lengthSquared() > 1e-12) {
                obj->applyTransform(Mat4::rotationArbitraryAxis(pt, dir, -rad));
                sceneDirty_ = true;
            }
        }

        ImGui::TreePop();
    }

    ImGui::Separator();
    ImGui::Text("Scale");

    static float scaleFactors[3] = { 1.0f, 1.0f, 1.0f };
    static float uniformScale = 1.0f;

    ImGui::DragFloat3("Scale XYZ", scaleFactors, 0.05f, 0.01f, 10.0f);
    if (ImGui::Button("Apply Scale")) {
        obj->applyTransform(Mat4::scale(scaleFactors[0], scaleFactors[1], scaleFactors[2]));
        sceneDirty_ = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Scale Input")) {
        scaleFactors[0] = scaleFactors[1] = scaleFactors[2] = 1.0f;
    }

    ImGui::DragFloat("Uniform", &uniformScale, 0.05f, 0.01f, 10.0f);
    if (ImGui::Button("Apply Uniform")) {
        obj->applyTransform(Mat4::scale(uniformScale, uniformScale, uniformScale));
        sceneDirty_ = true;
    }

    // --- Shear (Cisalhamento) ---
    if (ImGui::TreeNode("Shear")) {
        static float shXY = 0.0f, shXZ = 0.0f;
        static float shYX = 0.0f, shYZ = 0.0f;
        static float shZX = 0.0f, shZY = 0.0f;

        ImGui::DragFloat("XY", &shXY, 0.05f, -5.0f, 5.0f);
        ImGui::DragFloat("XZ", &shXZ, 0.05f, -5.0f, 5.0f);
        ImGui::DragFloat("YX", &shYX, 0.05f, -5.0f, 5.0f);
        ImGui::DragFloat("YZ", &shYZ, 0.05f, -5.0f, 5.0f);
        ImGui::DragFloat("ZX", &shZX, 0.05f, -5.0f, 5.0f);
        ImGui::DragFloat("ZY", &shZY, 0.05f, -5.0f, 5.0f);

        if (ImGui::Button("Apply Shear")) {
            obj->applyTransform(Mat4::shear(shXY, shXZ, shYX, shYZ, shZX, shZY));
            sceneDirty_ = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset Shear")) {
            shXY = shXZ = shYX = shYZ = shZX = shZY = 0.0f;
        }

        ImGui::TreePop();
    }

    // --- Espelho (Reflexão em Plano Arbitrário) ---
    if (ImGui::TreeNode("Mirror (Reflection)")) {
        static float planePoint[3]  = { 0.0f, 0.0f, 0.0f };
        static float planeNormal[3] = { 1.0f, 0.0f, 0.0f };

        if (ImGui::Button("Plane YZ (X=0)")) {
            planePoint[0] = planePoint[1] = planePoint[2] = 0.0f;
            planeNormal[0] = 1.0f; planeNormal[1] = 0.0f; planeNormal[2] = 0.0f;
        }
        ImGui::SameLine();
        if (ImGui::Button("Plane XZ (Y=0)")) {
            planePoint[0] = planePoint[1] = planePoint[2] = 0.0f;
            planeNormal[0] = 0.0f; planeNormal[1] = 1.0f; planeNormal[2] = 0.0f;
        }
        ImGui::SameLine();
        if (ImGui::Button("Plane XY (Z=0)")) {
            planePoint[0] = planePoint[1] = planePoint[2] = 0.0f;
            planeNormal[0] = 0.0f; planeNormal[1] = 0.0f; planeNormal[2] = 1.0f;
        }

        ImGui::DragFloat3("Plane Point", planePoint, 0.1f);
        if (ImGui::Button("Use Pick Point##Mirror")) {
            planePoint[0] = static_cast<float>(lastPick_.point.x);
            planePoint[1] = static_cast<float>(lastPick_.point.y);
            planePoint[2] = static_cast<float>(lastPick_.point.z);
        }
        ImGui::DragFloat3("Plane Normal", planeNormal, 0.05f);

        if (ImGui::Button("Apply Mirror")) {
            Vec3 normal(planeNormal[0], planeNormal[1], planeNormal[2]);
            if (normal.lengthSquared() > 1e-12) {
                Point3 pt(planePoint[0], planePoint[1], planePoint[2]);
                obj->applyTransform(Mat4::mirrorArbitraryPlane(pt, normal));
                sceneDirty_ = true;
            }
        }

        ImGui::TreePop();
    }

    // --- Material ---
    if (auto mat = obj->getMaterial()) {
        ImGui::Separator();
        ImGui::Text("Material: %s", mat->name.c_str());

        float kd[3] = { (float)mat->kd.x, (float)mat->kd.y, (float)mat->kd.z };
        if (ImGui::ColorEdit3("Diffuse", kd)) {
            mat->kd = Color(kd[0], kd[1], kd[2]);
            sceneDirty_ = true;
        }
        float ks[3] = { (float)mat->ks.x, (float)mat->ks.y, (float)mat->ks.z };
        if (ImGui::ColorEdit3("Specular", ks)) {
            mat->ks = Color(ks[0], ks[1], ks[2]);
            sceneDirty_ = true;
        }
        float shine = (float)mat->shininess;
        if (ImGui::DragFloat("Shininess", &shine, 1.0f, 1.0f, 2000.0f)) {
            mat->shininess = shine;
            sceneDirty_ = true;
        }
    }

    ImGui::End();
}

// =============================================================================
// Pick
// =============================================================================
void App::handleViewportClick(int pixelX, int pixelY) {
    lastPick_ = renderer_.pick(scene_, camera_, pixelX, pixelY);

    // Se o seu Renderer usar highlightedObject para desenhar uma borda:
    // renderSettings_.highlightedObject = lastPick_.hit() ? lastPick_.object : nullptr;
    // sceneDirty_ = true;
}