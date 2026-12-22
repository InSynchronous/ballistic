#include "App.h"
#include "GLFW/glfw3.h"
#include "imgui_impl_glfw.h"
#include <fstream>
#include <imgui.h>
#include <imgui_impl_bgfx.hpp>

inline std::vector<char> App::loadFile(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not open: " + path);
    }
    return std::vector<char>(std::istreambuf_iterator<char>(file),
                             std::istreambuf_iterator<char>());
}

inline bgfx::ShaderHandle App::loadShader(const std::string &path) {
    const std::vector<char> data = loadFile(path);
    return bgfx::createShader(
        bgfx::copy(data.data(), static_cast<uint32_t>(data.size())));
}

App::App(uint32_t width, uint32_t height) {
    this->reqWidth = width;
    this->reqHeight = height;

    // glfw initialization
    if (glfwInit() == false) {
        throw std::runtime_error("glfwInit failed");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // map it after setup

    this->handle =
        glfwCreateWindow(static_cast<int>(width), static_cast<int>(height),
                         "Ballistic", nullptr, nullptr);
    if (this->handle == nullptr) {
        throw std::runtime_error("glfwCreateWindow failed");
    }

    // map the window and let the compositor's first configure arrive
    glfwShowWindow(this->handle);
    for (int i = 0; i < 20; ++i) {
        glfwWaitEventsTimeout(0.05);
    }

    // if the compositor picked a different size, ask for ours again
    int cw = 0, ch = 0;
    glfwGetWindowSize(this->handle, &cw, &ch);
    std::printf("after show: %dx%d\n", cw, ch);

    if (cw != static_cast<int>(width) || ch != static_cast<int>(height)) {
        // allow resizing temporarily so the request isn't clamped
        glfwSetWindowAttrib(this->handle, GLFW_RESIZABLE, GLFW_TRUE);
        glfwSetWindowSize(this->handle, static_cast<int>(width),
                          static_cast<int>(height));
        for (int i = 0; i < 10; ++i) {
            glfwWaitEventsTimeout(0.05);
        }
        glfwSetWindowAttrib(this->handle, GLFW_RESIZABLE, GLFW_FALSE);
    }

    // use the size the window really has, not the size we asked for
    int fbw = 0, fbh = 0;
    glfwGetFramebufferSize(this->handle, &fbw, &fbh);
    std::printf("framebuffer: %dx%d\n", fbw, fbh);

    this->width = static_cast<uint32_t>(fbw);
    this->height = static_cast<uint32_t>(fbh);

    // bgfx initialization
    init.type = bgfx::RendererType::Vulkan;
    init.platformData.type = usingWayland()
                                 ? bgfx::NativeWindowHandleType::Wayland
                                 : bgfx::NativeWindowHandleType::Default;
    init.swapChain.nwh = nativeWindowHandle(this->handle);
    init.swapChain.ndt = nativeDisplayHandle(this->handle);
    init.swapChain.width = this->width;
    init.swapChain.height = this->height;
    init.reset = BGFX_RESET_VSYNC;

    if (!bgfx::init(init)) {
        throw std::runtime_error("bgfx initialization failed");
    }

    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x20232aff, 1.0f,
                       0);

    bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(this->width),
                      static_cast<uint16_t>(this->height));

    // resize callback
    glfwSetWindowUserPointer(handle, this);
    glfwSetFramebufferSizeCallback(
        handle, [](GLFWwindow *w, int width, int height) {
            if (width <= 0 || height <= 0)
                return; // minimized

            auto *app = static_cast<App *>(glfwGetWindowUserPointer(w));
            app->width = static_cast<uint32_t>(width);
            app->height = static_cast<uint32_t>(height);

            init.swapChain.width = app->width;
            init.swapChain.height = app->height;
            init.swapChain.flags = BGFX_RESET_VSYNC;
            bgfx::reset(BGFX_RESET_NONE, &init.swapChain);
        });

    // ImGUI
    ImGui::CreateContext();

    ImGui_ImplGlfw_InitForOther(handle, true);

    CGIMBGFX::InitConfig config{};
    config.autoShaderSampler = true;
    config.enableMultiViewport = false;
    config.startingViewId = 3;

    if (!CGIMBGFX::ImGui_Implbgfx_Init(config)) {
        throw std::runtime_error("Failed to initialize ImGui bgfx backend");
    }
}

App::~App() {
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    CGIMBGFX::ImGui_Implbgfx_Shutdown();
    bgfx::shutdown();
    glfwDestroyWindow(handle);
    glfwTerminate();
}

bgfx::ProgramHandle App::loadProgram(const std::string vs_src,
                                     std::string fs_src) {
    const bgfx::ShaderHandle vertexShader = loadShader(vs_src);
    const bgfx::ShaderHandle fragmentShader = loadShader(fs_src);

    if (!bgfx::isValid(vertexShader) || !bgfx::isValid(fragmentShader)) {
        if (bgfx::isValid(vertexShader))
            bgfx::destroy(vertexShader);
        if (bgfx::isValid(fragmentShader))
            bgfx::destroy(fragmentShader);
        throw std::runtime_error("Shader creation failed");
    }

    return bgfx::createProgram(vertexShader, fragmentShader, true);
}

void App::loadSceneProgram(const std::string vs_src, std::string fs_src) {
    this->scene_program = this->loadProgram(vs_src, fs_src);
}

void App::loadShadowProgram(const std::string vs_src, std::string fs_src) {
    this->shadow_program = this->loadProgram(vs_src, fs_src);
}

void App::setCallback(void (*callback)(GLFWwindow *window, int key,
                                       int scancode, int action, int mods)) {

    glfwSetKeyCallback(handle, callback);
}

void App::setScreen() const {
    glfwSetWindowSize(handle, (int)reqWidth, (int)reqHeight);
}

bool App::appShouldClose() const {
    return glfwWindowShouldClose(handle) == GLFW_TRUE;
}
