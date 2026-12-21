#include "App.h"
#include "AppState.h"
#include "Audio.h"
#include "Cube.h"
#include "ImGuizmo.h"
#include "Physics.h"
#include "Renderer.h"
#include "Sphere.h"
#include "Utils.h"
#include "imgui.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <memory>
#include <stdexcept>

bx::Vec3 playerPos = {0, 0, 0};
bx::Vec3 lightPos = {0, 0, 0};
Camera camera{bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}};
void asView(float *view) { bx::mtxLookAt(view, camera.cameraPos, playerPos); };

bx::Vec3 cameraOffset = bx::Vec3(2.2f, 1.8f, -5.8f);

float yaw = 0.0f;
float pitch = 0.0f;
bool onTheGround = false;

std::shared_ptr<Renderable> light;
Renderer *rendererPtr = nullptr;

int main() {
    Physics::init();
    Audio::init();

    Renderer renderer(camera);
    rendererPtr = &renderer;

    std::shared_ptr<Renderable> ground = std::make_shared<Cube>(
        bx::Vec3(0, -0.5f, 0), bx::Vec3(0, 0, 0), bx::Vec3(20, 0.5f, 20));

    std::shared_ptr<Renderable> player = std::make_shared<Sphere>(
        bx::Vec3(0, 3, 0), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1), true);

    light = std::make_shared<Cube>(bx::Vec3(3, 3, 0), bx::Vec3(0, 0, 0),
                                   bx::Vec3(1, 1, 1), true, true);

    camera.asView = asView;

    static bool wasUsingGizmo = false;
    renderer.setUICallback([]() {
        static bool wasUsingGizmo = false;
        static rp3d::BodyType originalType = rp3d::BodyType::DYNAMIC;

        // placeGizmo syncs gizmoModel -> body itself while dragging; it must
        // not be reseeded from the body mid-drag or rotation fights back.
        rendererPtr->placeGizmo(light);

        bool usingGizmo = ImGuizmo::IsUsing();
        auto *body = light->getBody();

        if (usingGizmo && !wasUsingGizmo) {
            originalType = body->getType();

            // reset
            body->setType(rp3d::BodyType::KINEMATIC);
            body->setLinearVelocity(rp3d::Vector3(0, 0, 0));
            body->setAngularVelocity(rp3d::Vector3(0, 0, 0));
        }

        if (!usingGizmo && wasUsingGizmo) {
            body->setLinearVelocity(rp3d::Vector3(0, 0, 0));
            body->setAngularVelocity(rp3d::Vector3(0, 0, 0));

            body->setType(originalType);
            body->setIsSleeping(false);
        }

        wasUsingGizmo = usingGizmo;
    });

    renderer.addEntity(ground);
    renderer.addEntity(player);
    renderer.addEntity(light);

    // Rest of main...
    int w, h, channels;

    stbi_uc *img = stbi_load("assets/white.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load white.png");
    }

    ground->loadTexture(img, w, h);
    light->loadTexture(img, w, h);
    ground->uploadMesh();
    light->uploadMesh();

    stbi_image_free(img);

    img = stbi_load("assets/magenta.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load magenta.png");
    }

    player->loadTexture(img, w, h);
    player->uploadMesh();
    stbi_image_free(img);

    while (!renderer.stopping()) {
        float deltaTime = renderer.getDeltaTime();
        float acceleration = 1.0f;
        float rotSpeed = 90.0f * deltaTime;

        static int jdb = 0;
        if (Physics::getWorld().testOverlap(player->getBody(),
                                            ground->getBody())) {
            onTheGround = true;
            jdb = 0;
        } else {
            if (jdb++ > 5) {
                onTheGround = false;
            }
        }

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

        camera.cameraFront = bx::normalize(
            bx::Vec3(bx::sin(radYaw) * bx::cos(radPitch), bx::sin(radPitch),
                     bx::cos(radYaw) * bx::cos(radPitch)));

        bx::Vec3 worldUp = {0.0f, 1.0f, 0.0f};

        bx::Vec3 right = bx::normalize(bx::cross(worldUp, camera.cameraFront));
        bx::Vec3 forward = bx::normalize(
            bx::Vec3(camera.cameraFront.x, 0.0f, camera.cameraFront.z));

        right = bx::normalize(bx::cross(worldUp, forward));

        bx::Vec3 force = {0, 0, 0};
        if (state.keys[GLFW_KEY_W]) {
            force = bx::add(force, bx::mul(forward, acceleration));
        }

        if (state.keys[GLFW_KEY_S]) {
            force = bx::add(force, bx::mul(forward, -acceleration));
        }

        if (state.keys[GLFW_KEY_D]) {
            force = bx::add(force, bx::mul(right, acceleration));
        }

        if (state.keys[GLFW_KEY_A]) {
            force = bx::add(force, bx::mul(right, -acceleration));
        }

        if (state.keys[GLFW_KEY_SPACE] && onTheGround) {
            force = bx::add(force, bx::Vec3{0, 25, 0});
        }

        player->applyForce(bx::mul(force, 1.0f));
        static constexpr float FIXED_DT = 1.0f / 60.0f;

        static float accumulator = 0.0f;

        accumulator += deltaTime;

        while (accumulator >= FIXED_DT) {
            Physics::update(FIXED_DT);
            accumulator -= FIXED_DT;
        }

        playerPos = player->getPosition();
        lightPos = light->getPosition();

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

        if (player->getPosition().y < -10) {
            player->setPosition(bx::Vec3{0, 3, 0});
            Audio::play("assets/roblox-death-sound_1.mp3");
        }

        renderer.moveLight(lightPos);
        renderer.render();
    }
    return 0;
}
