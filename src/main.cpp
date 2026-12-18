#include "App.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <stdexcept>
#include <string>
#include <vector>

#include "Cube.h"
#include "Utils.h"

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
    Cube groundPlane(bx::Vec3(0, -0.5f, 0), bx::Vec3(0, 0, 0),
                     bx::Vec3(20, 0.5f, 20));

    Cube player(bx::Vec3(0, 3, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1));
    // std::vector<Cube> cubes = {c1, c2,  c3,  c4,  c5,  c6,  c7, c8,
    //                           c9, c10, c11, c12, c13, c14, c15};
    std::vector<Cube> cubes = {groundPlane, player};

    // load texture
    int w, h, channels;
    stbi_uc *img = stbi_load("assets/image.png", &w, &h, &channels, 4);
    if (img) {
        for (auto &c : cubes) {
            c.loadTexture(img, w, h);
            c.uploadMesh();
        }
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
