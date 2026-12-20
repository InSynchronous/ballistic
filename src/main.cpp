#include "App.h"
#include "AppState.h"
#include "Cube.h"
#include "Physics.h"
#include "Renderer.h"
#include "Utils.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <memory>
#include <stdexcept>

bx::Vec3 playerPos = {0, 0, 0};
Camera camera{bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}};
void asView(float *view) { bx::mtxLookAt(view, camera.cameraPos, playerPos); };

bx::Vec3 cameraOffset = bx::Vec3(2.2f, 1.8f, -5.8f);

float yaw = 0.0f;
float pitch = 0.0f;

int main() {
    Physics::init();
    Renderer renderer(camera);
    camera.asView = asView;

    std::shared_ptr<Cube> ground = std::make_shared<Cube>(
        bx::Vec3(0, -0.5f, 0), bx::Vec3(0, 0, 0), bx::Vec3(20, 0.5f, 20));
    std::shared_ptr<Cube> player = std::make_shared<Cube>(
        bx::Vec3(0, 3, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1), true);

    renderer.addCube(ground);
    renderer.addCube(player);

    int w, h, channels;

    stbi_uc *img = stbi_load("assets/white.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load white.png");
    }

    ground->loadTexture(img, w, h);
    ground->uploadMesh();
    stbi_image_free(img);

    img = stbi_load("assets/magenta.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load magenta.png");
    }

    player->loadTexture(img, w, h);
    player->uploadMesh();
    stbi_image_free(img);

    // projections
    while (!renderer.stopping()) {

        // physics engine
        float deltaTime = renderer.getDeltaTime();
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
            player->translate(bx::mul(forward, speed));
        }

        if (state.keys[GLFW_KEY_S]) {
            player->translate(bx::mul(forward, -speed));
        }

        if (state.keys[GLFW_KEY_D]) {
            player->translate(bx::mul(right, speed));
        }

        if (state.keys[GLFW_KEY_A]) {
            player->translate(bx::mul(right, -speed));
        }

        if (state.keys[GLFW_KEY_SPACE] || state.keys[GLFW_KEY_LEFT_SHIFT]) {
            player->translate(bx::Vec3(0.0f, 2.0f * speed, 0.0f));
        }

        if (state.keys[GLFW_KEY_LEFT_CONTROL]) {
            player->translate(bx::Vec3(0.0f, -2.0f * speed, 0.0f));
        }
        if (state.keys[GLFW_KEY_LEFT_SHIFT] || state.keys[GLFW_KEY_SPACE]) {
            player->translate(bx::mul(bx::Vec3{0, 1, 0}, 2 * speed));
        }
        if (state.keys[GLFW_KEY_LEFT_CONTROL]) {
            player->translate(bx::mul(bx::Vec3{0, 1, 0}, -2 * speed));
        }

        playerPos = player->getPosition();

        float orbitDistance = bx::length(cameraOffset);

        bx::Vec3 orbitOffset(-bx::sin(radYaw) * bx::cos(radPitch),
                             bx::sin(radPitch),
                             -bx::cos(radYaw) * bx::cos(radPitch));

        camera.cameraPos =
            bx::add(playerPos, bx::mul(orbitOffset, orbitDistance));

        if (state.keys[GLFW_KEY_W] || state.keys[GLFW_KEY_S]) {
            float playerRotationY = bx::atan2(-forward.x, forward.z);

            player->setRotation(bx::Vec3(0.0f, playerRotationY, 0.0f));
        }

        renderer.render();
    }
    return 0;
}
