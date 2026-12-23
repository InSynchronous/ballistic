#include "App.h"
#include "AppState.h"
#include "Audio.h"
#include "Cube.h"
#include "ImGuizmo.h"
#include "Physics.h"
#include "Platform.h"
#include "Renderer.h"
#include "Sphere.h"
#include "Utils.h"
#include "imgui.h"
#include "stb_image.h"
#include <GLFW/glfw3.h>
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <cmath>
#include <fstream>
#include <memory>
#include <stdexcept>

#include <json.hpp>
using json = nlohmann::json;

bx::Vec3 playerPos = {0, 0, 0};
bx::Vec3 lightPos = {0, 0, 0};
Camera camera{bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}, bx::Vec3{0, 0, 0}};
void asView(float *view) { bx::mtxLookAt(view, camera.cameraPos, playerPos); };

bx::Vec3 cameraOffset = bx::Vec3(2.2f * 1.5, 1.8f * 1.5, -5.8f * 1.5);

float yaw = 0.0f;
float pitch = 0.0f;
bool onTheGround = false;
bool saveSuccessful = false;

Renderer *rendererPtr = nullptr;

const uint8_t white[] = {255, 255, 255, 255};

int platform_index = 0;
static int mode = 0;

std::vector<std::shared_ptr<Platform>> platforms;

void createPlatform() {
    bx::Vec3 placeAt = bx::add(playerPos, bx::Vec3{0, 4, 0});
    std::shared_ptr<Platform> plat = std::make_shared<Platform>(
        placeAt, bx::Vec3(0, 0, 0), platforms[platform_index]->getScale());

    rendererPtr->addEntity(plat);
    plat->loadTexture(const_cast<uint8_t *>(white), 1, 1);

    platforms.push_back(plat);

    platform_index++;

    saveSuccessful = false;
}

void loadScene(std::string path) {
    std::ifstream file(path);

    if (!file.is_open())
        throw std::runtime_error("File not found! Import aborted");

    json data = json::parse(file);
    auto entities = data["entities"];

    for (auto &entity : entities) {
        bx::Vec3 position = jsonToVec3(entity["position"]);
        bx::Vec3 scale = jsonToVec3(entity["scale"]);
        bx::Vec3 rotation = jsonToVec3(entity["rotation"]);
        PlatformType type = (PlatformType)(uint8_t)entity["type"];

        std::shared_ptr<Platform> plat =
            std::make_shared<Platform>(position, rotation, scale, type);

        rendererPtr->addEntity(plat);
        plat->loadTexture(const_cast<uint8_t *>(white), 1, 1);
        platforms.push_back(plat);
    }
}

void uiCallback() {
    // imgui
    ImGui::Begin("Level Maker");
    ImGui::Text("Platform: ");
    ImGui::SameLine(100);
    ImGui::InputInt("##i", &platform_index);

    if (ImGui::RadioButton("Static", platforms[platform_index]->type ==
                                         PlatformType::STATIC)) {
        platforms[platform_index]->type = PlatformType::STATIC;
        platforms[platform_index]->getBody()->setType(rp3d::BodyType::STATIC);
        platforms[platform_index]->setRotation(
            platforms[platform_index]->og_rotation);
        platforms[platform_index]->setPosition(
            platforms[platform_index]->og_position);
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Rotating", platforms[platform_index]->type ==
                                           PlatformType::ROTATING)) {
        platforms[platform_index]->type = PlatformType::ROTATING;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Moving", platforms[platform_index]->type ==
                                         PlatformType::MOVING)) {
        platforms[platform_index]->getBody()->setType(
            rp3d::BodyType::KINEMATIC);
        platforms[platform_index]->type = PlatformType::MOVING;
    }

    if (ImGui::Button("Create Platform")) {
        createPlatform();
    }

    ImGui::End();

    ImGui::Begin("Export");
    if (ImGui::Button("Export to .json")) {
        json output;
        output["entities"] = json::array();
        for (auto &plat : platforms) {
            output["entities"].push_back(
                {{"position", vec3ToJson(plat->og_position)},
                 {"rotation", vec3ToJson(plat->og_rotation)},
                 {"scale", vec3ToJson(plat->getScale())},
                 {"type", (uint8_t)plat->type}});
        }

        std::ofstream file("assets/scene.json");

        if (!file.is_open()) {
            std::cerr << "Failed to open scene.json for writing\n";
            return;
        }

        // 4 space is the goat
        file << output.dump(4) << '\n';
        file.close();
        saveSuccessful = true;
    }
    if (saveSuccessful)
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f),
                           "Scene saved to assets/scene.json!");

    ImGui::End();

    // gizmo
    static bool wasUsingGizmo = false;
    static rp3d::BodyType originalType = rp3d::BodyType::DYNAMIC;

    rendererPtr->placeGizmo(platforms[platform_index]);

    bool usingGizmo = ImGuizmo::IsUsing();
    auto *body = platforms[platform_index]->getBody();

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

        platforms[platform_index]->og_rotation =
            bx::toEuler(platforms[platform_index]->getRotation());
        platforms[platform_index]->og_position =
            platforms[platform_index]->getPosition();
        saveSuccessful = false;
    }

    wasUsingGizmo = usingGizmo;
}

class GroundRaycast : public rp3d::RaycastCallback {
  public:
    bool hitGround = false;
    rp3d::Body *groundBody = nullptr;
    rp3d::Vector3 hitPoint;
    rp3d::Vector3 hitNormal;
    rp3d::decimal notifyRaycastHit(const rp3d::RaycastInfo &info) override {

        // only count surfaces facing upward
        if (info.worldNormal.y > 0.5f) {
            hitGround = true;
            groundBody = info.body;
            hitPoint = info.worldPoint;
            hitNormal = info.worldNormal;

            return info.hitFraction;
        }

        return rp3d::decimal(-1.0);
    }
};

int main() {
    Physics::init();
    Audio::init();

    Renderer renderer(camera);
    rendererPtr = &renderer;

    auto player = std::make_shared<Sphere>(
        bx::Vec3(-2.5, 3, -5), bx::Vec3(0, 0, 0), bx::Vec3(1, 1, 1), true);
    player->getBody()->setMass(100);
    player->getBody()->setLinearDamping(1.5f);
    player->getBody()->setAngularDamping(1.5f);
    player->getBody()->getCollider(0)->getMaterial().setFrictionCoefficient(
        0.8f);

    for (auto &plat : platforms) {
        plat->getBody()->getCollider(0)->getMaterial().setFrictionCoefficient(
            0.8f);
    }

    auto light = std::make_shared<Cube>(bx::Vec3(5, 5, 0), bx::Vec3(0, 0, 0),
                                        bx::Vec3(1, 1, 1), true, true);

    light->getBody()->setMass(10);

    camera.asView = asView;

    static bool wasUsingGizmo = false;
    renderer.setUICallback(uiCallback);

    renderer.addEntity(player);
    renderer.addEntity(light);

    loadScene("assets/scene.json");

    for (auto &platform : platforms) {
        renderer.addEntity(platform);
    }

    for (auto &plat : platforms)
        plat->loadTexture(const_cast<uint8_t *>(white), 1, 1);

    int w, h, channels;

    stbi_uc *img = stbi_load("assets/white.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load white.png");
    }

    light->loadTexture(img, w, h);

    stbi_image_free(img);

    img = stbi_load("assets/magenta.png", &w, &h, &channels, 4);

    if (!img) {
        throw std::runtime_error("Failed to load magenta.png");
    }

    player->loadTexture(img, w, h);
    stbi_image_free(img);

    while (!renderer.stopping()) {
        float deltaTime = renderer.getDeltaTime();
        float acceleration = 5.0f * 100.0f; // cuz f = ma
        float rotSpeed = 90.0f * deltaTime;

        // controls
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

        static constexpr float FIXED_DT = 1.0f / 60.0f;
        static float accumulator = 0.0f;
        accumulator += std::min(deltaTime, 0.25f);

        while (accumulator >= FIXED_DT) {
            onTheGround = false;

            bx::Vec3 pos = player->getPosition();

            rp3d::Ray ray(rp3d::Vector3(pos.x, pos.y, pos.z),
                          rp3d::Vector3(pos.x, pos.y - 1.01f, pos.z));

            GroundRaycast callback;

            Physics::getWorld().raycast(ray, &callback);

            onTheGround = callback.hitGround;

            for (auto &plat : platforms) {
                auto *body = plat->getBody();

                if (plat->type == PlatformType::ROTATING) {
                    body->setType(rp3d::BodyType::KINEMATIC);
                    body->setAngularVelocity(rp3d::Vector3(0.0f, 0.5f, 0.0f));
                } else if (plat->type == PlatformType::MOVING) {
                    body->setType(rp3d::BodyType::KINEMATIC);

                    float t = static_cast<float>(glfwGetTime());

                    bx::Vec3 oldPosition = plat->getPosition();

                    bx::Vec3 newPosition =
                        bx::add(plat->og_position,
                                bx::Vec3{std::sin(t) * 10.0f, 0.0f, 0.0f});

                    bx::Vec3 platformDelta = bx::sub(newPosition, oldPosition);

                    bool overlapping = Physics::getWorld().testOverlap(
                        player->getBody(), body);

                    float platformTop = oldPosition.y + plat->getScale().y;
                    float playerBottom = player->getPosition().y - 1.0f;

                    bool standingOnPlatform =
                        overlapping &&
                        std::abs(playerBottom - platformTop) < 0.2f;

                    if (standingOnPlatform) {
                        player->setPosition(
                            bx::add(player->getPosition(), platformDelta));
                    }

                    plat->setPosition(newPosition);
                }
            }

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
                force = bx::add(force, bx::Vec3{0, 500 * 100, 0});
            }

            player->applyForce(force);
            Physics::getWorld().update(FIXED_DT);

            if (state.keys[GLFW_KEY_W] || state.keys[GLFW_KEY_S]) {
                float playerRotationY = bx::atan2(-forward.x, forward.z);
                player->setRotation(bx::Vec3(0.0f, playerRotationY, 0.0f));
            }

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

        if (player->getPosition().y < -10) {
            player->setPosition(bx::Vec3{-2.5, 3, -5});
            Audio::play("assets/roblox-death-sound_1.mp3");
        }

        renderer.moveLight(lightPos);
        renderer.render();
    }
    return 0;
}
