#include "App.h"
#include "Physics.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include "Cube.h"

bx::Vec3 cameraPos = {2.2f, 1.8f, -5.8f};
bx::Vec3 cameraUp = {0.0f, 1.0f, 0.0f};
bx::Vec3 cameraOffset = bx::Vec3(2.2f, 1.8f, -5.8f);

float yaw = 0.0f;
float pitch = 0.0f;

struct AppState {
    bool keys[GLFW_KEY_LAST + 1] = {false};
};

AppState state;

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods) {
    if (action == GLFW_PRESS) {
        state.keys[key] = true;
    } else if (action == GLFW_RELEASE) {
        state.keys[key] = false;
    }
}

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

    app.setCallback(key_callback);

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

        // camera
        float speed = 5.0f * deltaTime;
        float rotSpeed = 90.0f * deltaTime;

        if (state.keys[GLFW_KEY_UP]) {
            pitch += rotSpeed;
        }
        if (state.keys[GLFW_KEY_DOWN]) {
            pitch -= rotSpeed;
        }

        if (state.keys[GLFW_KEY_RIGHT]) {
            yaw += rotSpeed;
        }
        if (state.keys[GLFW_KEY_LEFT]) {
            yaw -= rotSpeed;
        }
        pitch = bx::clamp(pitch, -89.0f, 89.0f);

        float radYaw = bx::toRad(yaw);
        float radPitch = bx::toRad(pitch);

        bx::Vec3 cameraFront = bx::normalize(
            bx::Vec3(bx::sin(radYaw) * bx::cos(radPitch), bx::sin(radPitch),
                     bx::cos(radYaw) * bx::cos(radPitch)));

        bx::Vec3 worldUp = {0.0f, 1.0f, 0.0f};

        bx::Vec3 right = bx::normalize(bx::cross(worldUp, cameraFront));
        bx::Vec3 forward =
            bx::normalize(bx::Vec3(cameraFront.x, 0.0f, cameraFront.z));

        right = bx::normalize(bx::cross(worldUp, forward));

        if (state.keys[GLFW_KEY_W]) {
            cubes[1].translate(bx::mul(forward, speed));
        }

        if (state.keys[GLFW_KEY_S]) {
            cubes[1].translate(bx::mul(forward, -speed));
        }

        if (state.keys[GLFW_KEY_D]) {
            cubes[1].translate(bx::mul(right, speed));
        }

        if (state.keys[GLFW_KEY_A]) {
            cubes[1].translate(bx::mul(right, -speed));
        }

        if (state.keys[GLFW_KEY_SPACE] || state.keys[GLFW_KEY_LEFT_SHIFT]) {
            cubes[1].translate(bx::Vec3(0.0f, 2.0f * speed, 0.0f));
        }

        if (state.keys[GLFW_KEY_LEFT_CONTROL]) {
            cubes[1].translate(bx::Vec3(0.0f, -2.0f * speed, 0.0f));
        }
        if (state.keys[GLFW_KEY_LEFT_SHIFT] || state.keys[GLFW_KEY_SPACE]) {
            cubes[1].translate(bx::mul(bx::Vec3{0, 1, 0}, 2 * speed));
        }
        if (state.keys[GLFW_KEY_LEFT_CONTROL]) {
            cubes[1].translate(bx::mul(bx::Vec3{0, 1, 0}, -2 * speed));
        }

        bx::Vec3 playerPosition = cubes[1].getPosition();

        float orbitDistance = bx::length(cameraOffset);

        bx::Vec3 orbitOffset(-bx::sin(radYaw) * bx::cos(radPitch),
                             bx::sin(radPitch),
                             -bx::cos(radYaw) * bx::cos(radPitch));

        cameraPos =
            bx::add(playerPosition, bx::mul(orbitOffset, orbitDistance));

        if (state.keys[GLFW_KEY_W] || state.keys[GLFW_KEY_S]) {
            float playerRotationY = bx::atan2(-forward.x, forward.z);

            cubes[1].setRotation(bx::Vec3(0.0f, playerRotationY, 0.0f));
        }

        // model, view projection
        for (auto &cube : cubes) {
            auto transform = cube.asTransform();
            transform.toMatrix(model);
            bx::Vec3 target = playerPosition;
            bx::mtxLookAt(view, cameraPos, target, cameraUp);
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
