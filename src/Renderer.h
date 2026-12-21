#pragma once

#include "App.h"
#include "Renderable.h"
#include "Utils.h"
#include <bgfx/bgfx.h>

class Renderer {
  private:
    const Camera &cameraRef;
    App app;

    std::vector<std::shared_ptr<Renderable>> entities;
    static void key_callback(GLFWwindow *window, int key, int scancode,
                             int action, int mods);

    double lastTime = glfwGetTime();
    double deltaTime = 0.0f;

    float model[16];
    float view[16];
    float projection[16];
    // persistent gizmo matrix: seeded from the body only while idle, then
    // owned by ImGuizmo for the whole drag (see placeGizmo)
    float gizmoModel[16];

    float sx = 0;
    float sy = 20;
    float sz = 0;
    bx::Vec3 sunPosition = bx::Vec3(sx, sy, sz);
    bx::Vec3 lightPosition = bx::Vec3(0, 0, 0);

    bgfx::UniformHandle u_texColor;
    bgfx::UniformHandle u_sunDir;
    bgfx::UniformHandle u_lightPos;
    bgfx::UniformHandle u_cameraPos;
    bgfx::UniformHandle u_isLight;

    bgfx::UniformHandle u_shadow;
    bgfx::UniformHandle u_lightViewProj;
    bgfx::UniformHandle u_shadowParams;

    float sunIntensity = 0.25;
    bgfx::UniformHandle u_sunIntensity;

    bgfx::TextureHandle shadowTex;
    bgfx::FrameBufferHandle shadowMap;

    bool drawGizmo(const float *view, const float *projection, float *model);

    void (*uiCallback)();

  public:
    Renderer(const Camera &ref);
    void addEntity(std::shared_ptr<Renderable>);
    void moveLight(bx::Vec3 p);

    void setUICallback(void (*uiCallback)()) { this->uiCallback = uiCallback; };
    // Seeds gizmoModel from obj while the gizmo is idle, runs Manipulate on
    // it, and writes it back to obj when ImGuizmo modified it. While dragging
    // the matrix is never rebuilt from the physics body.
    void placeGizmo(std::shared_ptr<Renderable> obj);

    void render();

    bool stopping() const;
    double getDeltaTime() const;
};
