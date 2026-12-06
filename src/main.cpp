#include "bgfx/defines.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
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

    inline std::vector<char> loadFile(const std::string &path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            throw std::runtime_error("Could not open: " + path);
        }
        return std::vector<char>(std::istreambuf_iterator<char>(file),
                                 std::istreambuf_iterator<char>());
    }

    inline bgfx::ShaderHandle loadShader(const std::string &path) {
        const std::vector<char> data = loadFile(path);
        return bgfx::createShader(
            bgfx::copy(data.data(), static_cast<uint32_t>(data.size())));
    }

  public:
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t reqWidth = 0;
    uint32_t reqHeight = 0;

    bgfx::ProgramHandle program;
    inline static bgfx::Init init;

    App(uint32_t width, uint32_t height) {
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
        init.type = bgfx::RendererType::OpenGL;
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

        bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x20232aff,
                           1.0f, 0);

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
    }

    void loadProgram(const std::string vs_src, std::string fs_src) {
        const bgfx::ShaderHandle vertexShader = loadShader(vs_src);
        const bgfx::ShaderHandle fragmentShader = loadShader(fs_src);

        if (!bgfx::isValid(vertexShader) || !bgfx::isValid(fragmentShader)) {
            if (bgfx::isValid(vertexShader))
                bgfx::destroy(vertexShader);
            if (bgfx::isValid(fragmentShader))
                bgfx::destroy(fragmentShader);
            throw std::runtime_error("Shader creation failed");
        }
        this->program = bgfx::createProgram(vertexShader, fragmentShader, true);
    }

    void setScreen() {
        glfwSetWindowSize(handle, (int)reqWidth, (int)reqHeight);
    }

    bool appShouldClose() { return glfwWindowShouldClose(handle) == GLFW_TRUE; }
};

struct PosColorVertex {
    float x;
    float y;
    float z;
    uint32_t abgr; // 8 bits (1 byte) per r/g/b/a
};

const PosColorVertex kVertices[] = {
    {-0.65f, -0.55f, 0.0f, 0xff0000ff},
    {0.65f, -0.55f, 0.0f, 0xff00ff00},
    {0.00f, 0.65f, 0.0f, 0xffff0000},
};

int main() {

    App app = App(1280, 720);
    printf("cwd: %s\n", std::filesystem::current_path().c_str());
    printf("exists: %d\n",
           (int)std::filesystem::exists("build/shaders/glsl/vs.sc.bin"));
    app.loadProgram("build/shaders/glsl/vs.sc.bin",
                    "build/shaders/glsl/fs.sc.bin");

    bgfx::VertexLayout layout;
    layout.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
        .end();

    const bgfx::VertexBufferHandle vertexBuffer = bgfx::createVertexBuffer(
        bgfx::copy(kVertices, sizeof(kVertices)), layout);

    while (!app.appShouldClose()) {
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

        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(app.width),
                          static_cast<uint16_t>(app.height));
        bgfx::touch(0);

        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
                       BGFX_STATE_MSAA);

        bgfx::setVertexBuffer(0, vertexBuffer);
        bgfx::submit(0, app.program);

        bgfx::frame();
    }

    return 0;
}
