#pragma once

#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(__linux__)
#define GLFW_EXPOSE_NATIVE_X11
#define GLFW_EXPOSE_NATIVE_WAYLAND
#include <GLFW/glfw3native.h>
#endif

inline bool usingWayland() {
#if defined(__linux__)
    return glfwGetPlatform() == GLFW_PLATFORM_WAYLAND;
#else
    return false;
#endif
}

inline void *nativeWindowHandle(GLFWwindow *window) {
#if defined(__linux__)
    if (usingWayland()) {
        return glfwGetWaylandWindow(window);
    }
    return reinterpret_cast<void *>(
        static_cast<uintptr_t>(glfwGetX11Window(window)));
#endif
}

inline void *nativeDisplayHandle(GLFWwindow *window) {
#if defined(__linux__)
    (void)window;
    if (usingWayland()) {
        return glfwGetWaylandDisplay();
    }
    return glfwGetX11Display();
#else
    (void)window;
    return nullptr;
#endif
}

class App {
  private:
    GLFWwindow *handle = 0;

    inline std::vector<char> loadFile(const std::string &path);

    inline bgfx::ShaderHandle loadShader(const std::string &path);
    inline bgfx::ProgramHandle loadProgram(const std::string vs_src,
                                           std::string fs_src);

  public:
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t reqWidth = 0;
    uint32_t reqHeight = 0;

    bgfx::ProgramHandle shadow_program;
    bgfx::ProgramHandle scene_program;
    inline static bgfx::Init init;

    void loadShadowProgram(const std::string vs_src, std::string fs_src);
    void loadSceneProgram(const std::string vs_src, std::string fs_src);

    App(uint32_t width, uint32_t height);

    void setCallback(void (*callback)(GLFWwindow *window, int key, int scancode,
                                      int action, int mods));

    void setScreen() const;

    bool appShouldClose() const;
};
