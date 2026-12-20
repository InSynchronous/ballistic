#include "Renderer.h"
#include "AppState.h"
#include "imgui_impl_glfw.h"
#include <bgfx/bgfx.h>
#include <imgui.h>

#include <imgui_impl_bgfx.hpp>

Renderer::Renderer(const Camera &ref) : cameraRef(ref), app{2560, 1440} {
    bgfx::RendererType::Enum type = bgfx::getRendererType();

    switch (type) {
    case bgfx::RendererType::OpenGL:
        app.loadProgram("build/shaders/glsl/vs.sc.bin",
                        "build/shaders/glsl/fs.sc.bin");
        break;
    case bgfx::RendererType::Vulkan:
        app.loadProgram("build/shaders/spirv/vs.sc.bin",
                        "build/shaders/spirv/fs.sc.bin");
        break;
    default:
        throw std::runtime_error("Unsupported graphics type");
    }

    u_sampler = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);
    u_lightPos = bgfx::createUniform("u_lightPos", bgfx::UniformType::Vec4);
    u_cameraPos = bgfx::createUniform("u_cameraPos", bgfx::UniformType::Vec4);
    u_isLight = bgfx::createUniform("u_isLight", bgfx::UniformType::Vec4);
}

void Renderer::addEntity(std::shared_ptr<Renderable> entity) {
    entities.push_back(entity);
}

void Renderer::moveLight(bx::Vec3 p) {
    float lightPos[4] = {p.x, p.y, p.z, 0.0f};
    bgfx::setUniform(u_lightPos, lightPos);
}

void Renderer::key_callback(GLFWwindow *window, int key, int scancode,
                            int action, int mods) {
    if (action == GLFW_PRESS) {
        state.keys[key] = true;
    } else if (action == GLFW_RELEASE) {
        state.keys[key] = false;
    }
}

bool Renderer::stopping() const { return app.appShouldClose(); }
double Renderer::getDeltaTime() const { return deltaTime; }

void Renderer::render() {
    float model[16];
    float view[16];
    float projection[16];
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

    // model, view projection
    for (auto &entity : entities) {
        auto transform = entity->asTransform();
        transform.toMatrix(model);

        cameraRef.asView(view);
        float cameraPos[4] = {cameraRef.cameraPos.x, cameraRef.cameraPos.y,
                              cameraRef.cameraPos.z, 0.0f};
        bgfx::setUniform(u_cameraPos, cameraPos);

        bx::mtxProj(projection, 50.0f, aspect, 0.1f, 100.0f,
                    bgfx::getCaps()->homogeneousDepth);

        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(app.width),
                          static_cast<uint16_t>(app.height));
        bgfx::setViewTransform(0, view, projection);
        bgfx::setTransform(model);

        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
                       BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS |
                       BGFX_STATE_CULL_CW);
        bgfx::setVertexBuffer(0, entity->getVertexBuffer());
        bgfx::setIndexBuffer(entity->getIndexBuffer());

        bgfx::setTexture(0, u_sampler, entity->getTextureHandle());

        float isLight[4] = {0, 0, 0, 0};
        if (entity->getLit())
            isLight[0] = 1;
        bgfx::setUniform(u_isLight, isLight);

        bgfx::submit(0, app.program);
    }

    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Ballistic Debug");

    ImGui::Text("Hello from bgfx!");
    ImGui::Text("Engine Stats: %.3f FPS", 1.0f / deltaTime);

    ImGui::End();

    ImGui::Render();

    CGIMBGFX::ImGui_Implbgfx_RenderDrawData(ImGui::GetDrawData());

    bgfx::frame();
}
