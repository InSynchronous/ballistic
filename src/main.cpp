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

    void setScreen() const {
        glfwSetWindowSize(handle, (int)reqWidth, (int)reqHeight);
    }

    bool appShouldClose() const {
        return glfwWindowShouldClose(handle) == GLFW_TRUE;
    }
};

struct Vertex {
    float x, y, z;
    float u, v;
};

struct Transform {
    bx::Vec3 position;
    bx::Vec3 rotation;
    bx::Vec3 scale;

    void toMatrix(float *model) const {
        bx::mtxSRT(model, scale.x, scale.y, scale.z, rotation.x, rotation.y,
                   rotation.z, position.x, position.y, position.z);
    }
};

class Cube {
  private:
    static inline const Vertex kVertices[] = {
        // -Z face
        {-1.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 0.0f},
        {-1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
        // +Z face
        {1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, 1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 1.0f},
        // -X face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 1.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
        // +X face
        {1.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, 1.0f, 1.0f, 1.0f},
        // +Y face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 1.0f},
        // -Y face
        {1.0f, -1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
    };

    static inline const uint16_t kIndices[] = {
        0,  2,  1,  1,  2,  3,  4,  6,  5,  5,  6,  7,  8,  10, 9,
        9,  10, 11, 12, 14, 13, 13, 14, 15, 16, 18, 17, 17, 18, 19, // +Y
        20, 22, 21, 21, 22, 23,
    };

    bgfx::VertexLayout layout;

  public:
    bgfx::VertexBufferHandle vertexBuffer;
    bgfx::IndexBufferHandle indexBuffer;
    bgfx::TextureHandle textureHandle;
    Transform transform;

    Cube(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale)
        : transform(position, rotation, scale) {
        layout.begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float, true)
            .end();

        vertexBuffer = bgfx::createVertexBuffer(
            bgfx::copy(kVertices, sizeof(kVertices)), layout);
        indexBuffer =
            bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
    }

    void loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) {
        const bgfx::Memory *memory = bgfx::copy(pixels, w * h * 4);
        textureHandle =
            bgfx::createTexture2D(w, h, false, 1, bgfx::TextureFormat::RGBA8,
                                  BGFX_SAMPLER_V_CLAMP, memory);
    }
};

int main() {

    App app = App(1280, 720);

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

    Cube c1(bx::Vec3(0, 0, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1));
    Cube c2(bx::Vec3(2, 0, 1), bx::Vec3(20, 35, 0), bx::Vec3(0.5f, 0.5f, 0.5f));
    Cube c3(bx::Vec3(-2, 1, 2), bx::Vec3(45, 0, 20),
            bx::Vec3(1.5f, 1.0f, 0.8f));
    Cube c4(bx::Vec3(3, -1, -2), bx::Vec3(0, 60, 30),
            bx::Vec3(0.7f, 1.2f, 0.7f));
    Cube c5(bx::Vec3(-3, 2, -1), bx::Vec3(90, 20, 45),
            bx::Vec3(1.0f, 1.5f, 1.0f));
    Cube c6(bx::Vec3(1, 3, 2), bx::Vec3(15, 90, 0), bx::Vec3(0.4f, 0.4f, 0.4f));
    Cube c7(bx::Vec3(-1, -2, 3), bx::Vec3(30, 45, 60),
            bx::Vec3(1.2f, 0.6f, 1.2f));
    Cube c8(bx::Vec3(4, 1, 1), bx::Vec3(0, 25, 75), bx::Vec3(0.8f, 0.8f, 1.4f));
    Cube c9(bx::Vec3(-4, 0, 0), bx::Vec3(55, 10, 15),
            bx::Vec3(1.3f, 0.7f, 0.7f));
    Cube c10(bx::Vec3(0, -3, -2), bx::Vec3(10, 80, 40),
             bx::Vec3(0.6f, 1.0f, 1.5f));
    Cube c11(bx::Vec3(2, 2, -3), bx::Vec3(35, 15, 90),
             bx::Vec3(1.0f, 1.0f, 1.0f));
    Cube c12(bx::Vec3(-2, -1, -3), bx::Vec3(70, 40, 10),
             bx::Vec3(0.5f, 1.3f, 0.9f));
    Cube c13(bx::Vec3(3, 3, 3), bx::Vec3(25, 65, 35),
             bx::Vec3(1.4f, 0.5f, 0.5f));
    Cube c14(bx::Vec3(-3, -2, 2), bx::Vec3(45, 45, 45),
             bx::Vec3(0.9f, 0.9f, 0.9f));
    Cube c15(bx::Vec3(1, -2, -4), bx::Vec3(80, 20, 55),
             bx::Vec3(1.1f, 0.8f, 1.3f));
    std::vector<Cube> cubes = {c1, c2,  c3,  c4,  c5,  c6,  c7, c8,
                               c9, c10, c11, c12, c13, c14, c15};

    // load texture
    int w, h, channels;
    stbi_uc *img = stbi_load("assets/image.png", &w, &h, &channels, 4);
    if (img) {
        for (auto &c : cubes)
            c.loadTexture(img, w, h);
    }

    // projections
    float model[16];
    float view[16];
    float projection[16];
    const float aspect =
        static_cast<float>(app.width) / static_cast<float>(app.height);

    bgfx::UniformHandle sampler =
        bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);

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

        // model, view projection
        for (auto &cube : cubes) {
            cube.transform.toMatrix(model);
            bx::mtxLookAt(view, bx::Vec3(2.2f, 1.8f, -5.8f),
                          bx::Vec3(0.0f, 0.0f, 0.0f));
            bx::mtxProj(projection, 50.0f, aspect, 0.1f, 100.0f,
                        bgfx::getCaps()->homogeneousDepth);
            bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(app.width),
                              static_cast<uint16_t>(app.height));
            bgfx::setViewTransform(0, view, projection);
            bgfx::setTransform(model);

            bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
                           BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS |
                           BGFX_STATE_CULL_CW);
            bgfx::setVertexBuffer(0, cube.vertexBuffer);
            bgfx::setIndexBuffer(cube.indexBuffer);

            bgfx::setTexture(0, sampler, cube.textureHandle);

            bgfx::submit(0, app.program);
        }

        bgfx::frame();
    }

    return 0;
}
