#include "Renderer.h"
#include "AppState.h"
#include "Utils.h"
#include "imgui_impl_glfw.h"
#include <ImGuizmo.h>
#include <bgfx/bgfx.h>
#include <imgui.h>

#include <imgui_impl_bgfx.hpp>

Renderer::Renderer(const Camera &ref) : cameraRef(ref), app{2560, 1440} {
    bgfx::RendererType::Enum type = bgfx::getRendererType();

    switch (type) {
    case bgfx::RendererType::OpenGL:
        app.loadSceneProgram("build/shaders/glsl/vs_scene.sc.bin",
                             "build/shaders/glsl/fs_scene.sc.bin");
        app.loadShadowProgram("build/shaders/glsl/vs_shadow.sc.bin",
                              "build/shaders/glsl/fs_shadow.sc.bin");
        break;
    case bgfx::RendererType::Vulkan:
        app.loadSceneProgram("build/shaders/spirv/vs_scene.sc.bin",
                             "build/shaders/spirv/fs_scene.sc.bin");
        app.loadShadowProgram("build/shaders/spirv/vs_shadow.sc.bin",
                              "build/shaders/spirv/fs_shadow.sc.bin");
        break;
    default:
        throw std::runtime_error("Unsupported graphics type");
    }

    u_texColor = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);
    u_sunDir = bgfx::createUniform("u_sunDir", bgfx::UniformType::Vec4);
    u_lightPos = bgfx::createUniform("u_lightPos", bgfx::UniformType::Vec4);
    u_cameraPos = bgfx::createUniform("u_cameraPos", bgfx::UniformType::Vec4);
    u_isLight = bgfx::createUniform("u_isLight", bgfx::UniformType::Vec4);

    uint64_t textureFlags =
        BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

    shadowTex = bgfx::createTexture2D(2048, 2048, false, 1,
                                      bgfx::TextureFormat::D24S8, textureFlags);
    u_shadow = bgfx::createUniform("s_shadow", bgfx::UniformType::Sampler);
    u_lightViewProj =
        bgfx::createUniform("u_lightViewProj", bgfx::UniformType::Mat4);

    u_shadowParams =
        bgfx::createUniform("u_shadowParams", bgfx::UniformType::Vec4);
    shadowMap = bgfx::createFrameBuffer(1, &shadowTex, true);

    u_sunIntensity =
        bgfx::createUniform("u_sunIntensity", bgfx::UniformType::Vec4);
}

void Renderer::addEntity(std::shared_ptr<Renderable> entity) {
    entities.push_back(entity);
}

void Renderer::moveLight(bx::Vec3 p) { lightPosition = p; }

void Renderer::key_callback(GLFWwindow *window, int key, int scancode,
                            int action, int mods) {
    ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
    if (action == GLFW_PRESS) {
        state.keys[key] = true;
    } else if (action == GLFW_RELEASE) {
        state.keys[key] = false;
    }
}

bool Renderer::stopping() const { return app.appShouldClose(); }
double Renderer::getDeltaTime() const { return deltaTime; }
bool Renderer::drawGizmo(const float *view, const float *projection,
                         float *model) {
    static ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
    static ImGuizmo::MODE mode = ImGuizmo::WORLD;

    ImGui::Begin("Gizmo");

    if (ImGui::RadioButton("Translate", operation == ImGuizmo::TRANSLATE)) {
        operation = ImGuizmo::TRANSLATE;
    }

    ImGui::SameLine();

    if (ImGui::RadioButton("Rotate", operation == ImGuizmo::ROTATE)) {
        operation = ImGuizmo::ROTATE;
    }

    ImGui::SameLine();

    if (ImGui::RadioButton("Scale", operation == ImGuizmo::SCALE)) {
        operation = ImGuizmo::SCALE;
    }

    if (ImGui::RadioButton("World", mode == ImGuizmo::WORLD)) {
        mode = ImGuizmo::WORLD;
    }

    ImGui::SameLine();

    if (ImGui::RadioButton("Local", mode == ImGuizmo::LOCAL)) {
        mode = ImGuizmo::LOCAL;
    }

    ImGui::End();

    ImGuizmo::SetDrawlist(ImGui::GetForegroundDrawList());
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetRect(0.0f, 0.0f, app.width, app.height);

    return ImGuizmo::Manipulate(view, projection, operation, mode, model);
}

void Renderer::placeGizmo(std::shared_ptr<Renderable> obj) {
    // Rebuild the gizmo matrix from the physics body only while idle.
    // While dragging, ImGuizmo applies each frame's delta to gizmoModel
    // itself; reseeding it from the body mid-drag fed the body's (lossy,
    // transposed) Euler round-trip back into the drag -> backlash.
    if (!ImGuizmo::IsUsing()) {
        obj->asGizmoMatrix(gizmoModel);
    }

    if (this->drawGizmo(view, projection, gizmoModel)) {
        obj->setFromGizmoMatrix(gizmoModel);
    }
}

void Renderer::render() {

    const float aspect =
        static_cast<float>(app.width) / static_cast<float>(app.height);

    app.setCallback(this->key_callback);

    glfwPollEvents();

    // hyprland does this cool thing where if you set a window as not
    // resizable it first sets the size to as it would be if it was a tile,
    // then proceeds to make it a float window. this is very stupid and it
    // should really just keep the requested width height if its
    // nonresizable and keep as a float. because it doesn't you have to use
    // this stupid hack
    // and to make matters more fun, because we resize it, you have to turn
    // on resizing which makes it always a tile by default :clown:

    static int frames = 0;
    if (frames++ == 5) {
        app.setScreen();
    }

    double currentTime = glfwGetTime();
    deltaTime = float(currentTime - lastTime);
    lastTime = currentTime;

    bx::Vec3 sunPosition = bx::Vec3(sx, sy, sz);

    // 1st pass (shadow mapping)
    bgfx::setViewFrameBuffer(0, shadowMap);
    bgfx::setViewClear(0, BGFX_CLEAR_DEPTH, 0, 1.0f, 0);

    bx::mtxOrtho(projection, -25.0f, 25.0f, -25.0f, 25.0f, 0.1f, 100.0f, 0.0f,
                 bgfx::getCaps()->homogeneousDepth);
    bx::mtxLookAt(view, sunPosition, bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 1});
    bgfx::setViewTransform(0, view, projection);

    float lightViewProj[16];
    bx::mtxMul(lightViewProj, view, projection);

    bgfx::setUniform(u_lightViewProj, lightViewProj);

    const bgfx::Caps *caps = bgfx::getCaps();
    float shadowParams[4] = {caps->homogeneousDepth ? 1.0f : 0.0f,
                             caps->originBottomLeft ? 1.0f : 0.0f, 0, 0};

    bgfx::setUniform(u_shadowParams, shadowParams);

    bgfx::setViewRect(0, 0, 0, 2048, 2048);

    for (auto &entity : entities) {
        auto transform = entity->asTransform();
        transform.toMatrix(model);
        bgfx::setTransform(model);
        bgfx::setVertexBuffer(0, entity->getVertexBuffer());
        bgfx::setIndexBuffer(entity->getIndexBuffer());

        bgfx::setState(BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS);

        bgfx::submit(0, app.shadow_program);
    }

    // 2nd pass
    bgfx::setViewFrameBuffer(2, BGFX_INVALID_HANDLE);
    bgfx::setViewClear(2, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x20232aff, 1.0f,
                       0);
    cameraRef.asView(view);
    float cameraPos[4] = {cameraRef.cameraPos.x, cameraRef.cameraPos.y,
                          cameraRef.cameraPos.z, 0.0f};
    bx::mtxProj(projection, 50.0f, aspect, 0.1f, 100.0f,
                bgfx::getCaps()->homogeneousDepth);

    bgfx::setViewRect(2, 0, 0, static_cast<uint16_t>(app.width),
                      static_cast<uint16_t>(app.height));
    bgfx::setViewTransform(2, view, projection);

    bgfx::setUniform(u_lightViewProj, lightViewProj);
    bgfx::setUniform(u_shadowParams, shadowParams);

    float s4[4] = {sunIntensity, 0.0f, 0.0f, 0.0f};
    bgfx::setUniform(u_sunIntensity, s4);

    for (auto &entity : entities) {
        auto transform = entity->asTransform();
        transform.toMatrix(model);
        bgfx::setTransform(model);

        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
                       BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS |
                       BGFX_STATE_CULL_CW);
        bgfx::setVertexBuffer(0, entity->getVertexBuffer());
        bgfx::setIndexBuffer(entity->getIndexBuffer());

        bgfx::setTexture(0, u_texColor, entity->getTextureHandle());
        bgfx::setTexture(1, u_shadow, shadowTex);
        bgfx::setUniform(u_cameraPos, cameraPos);

        float sunDir[4] = {sunPosition.x, sunPosition.y, sunPosition.z, 0.0f};
        bgfx::setUniform(u_sunDir, sunDir);

        float lightPos[4] = {lightPosition.x, lightPosition.y, lightPosition.z,
                             0.0f};
        bgfx::setUniform(u_lightPos, lightPos);

        float isLight[4] = {0, 0, 0, 0};
        if (entity->getLit())
            isLight[0] = 1;
        bgfx::setUniform(u_isLight, isLight);

        bgfx::submit(2, app.scene_program);
    }

    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    ImGui::Begin("Ballistic Debug");

    ImGui::Text("Hello from bgfx!");
    ImGui::Text("Engine Stats: %.3f FPS", 1.0f / deltaTime);

    ImGui::Text("X");
    ImGui::SameLine(100);
    ImGui::InputFloat("##X", &sx);

    ImGui::Text("Y");
    ImGui::SameLine(100);
    ImGui::InputFloat("##Y", &sy);

    ImGui::Text("Z");
    ImGui::SameLine(100);
    ImGui::InputFloat("##Z", &sz);

    ImGui::Text("Sun Intensity");
    ImGui::SameLine(100);
    ImGui::SliderFloat("##SunIntensity", &sunIntensity, 0.0f, 2.0f, "%.2f");
    ImGui::End();

    // let the loosers render ui
    this->uiCallback();
    ImGui::Render();

    CGIMBGFX::ImGui_Implbgfx_RenderDrawData(ImGui::GetDrawData());

    bgfx::frame();
}
