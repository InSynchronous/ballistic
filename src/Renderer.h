#pragma once

#include "App.h"
#include "Cube.h"
#include "Utils.h"
#include <bgfx/bgfx.h>
#include <memory>
#include <vector>

class Renderer {
  private:
    const Camera &cameraRef;
    App app;

    std::vector<std::shared_ptr<Renderable>> entities;
    static void key_callback(GLFWwindow *window, int key, int scancode,
                             int action, int mods);

    double lastTime = glfwGetTime();
    double deltaTime = 0.0f;

  public:
    Renderer(const Camera &ref);
    void addEntity(std::shared_ptr<Renderable>);
    void render();
    bool stopping() const;
    double getDeltaTime() const;
};
