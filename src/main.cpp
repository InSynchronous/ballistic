#include "App.h"
#include "Physics.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <stdexcept>
#include <string>
#include <vector>

#include "Cube.h"

int main() {

    Physics::init();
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

    Cube groundPlane(bx::Vec3(0, -0.5f, 0), bx::Vec3(0, 0, 0),
                     bx::Vec3(20, 0.5f, 20));
    Cube player(bx::Vec3(0, 3, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1), true);

    std::vector<Cube> cubes;

    cubes.emplace_back(bx::Vec3(0, -0.5f, 0), bx::Vec3(0, 0, 0),
                       bx::Vec3(20, 0.5f, 20));

    cubes.emplace_back(bx::Vec3(0, 3, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1),
                       true);

    int w, h, channels;

    stbi_uc *img = stbi_load("assets/white.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load white.png");
    }

    cubes[0].loadTexture(img, w, h);
    cubes[0].uploadMesh();
    stbi_image_free(img);

    img = stbi_load("assets/magenta.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load magenta.png");
    }

    cubes[1].loadTexture(img, w, h);
    cubes[1].uploadMesh();
    stbi_image_free(img);

    // projections
    float model[16];
    float view[16];
    float projection[16];
    const float aspect =
        static_cast<float>(app.width) / static_cast<float>(app.height);

    bgfx::UniformHandle sampler =
        bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);

    double lastTime = glfwGetTime();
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

        // physics engine
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);
        lastTime = currentTime;

        Physics::update(deltaTime);

        // model, view projection
        for (auto &cube : cubes) {
            cube.asTransform().toMatrix(model);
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
            bgfx::setVertexBuffer(0, cube.getVertexBuffer());
            bgfx::setIndexBuffer(cube.getIndexBuffer());

            bgfx::setTexture(0, sampler, cube.getTextureHandle());

            bgfx::submit(0, app.program);
        }

        bgfx::frame();
    }

    return 0;
}
