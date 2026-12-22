#include "Physics.h"

rp3d::PhysicsCommon Physics::common;
rp3d::PhysicsWorld *Physics::world = nullptr;

void Physics::init() {
    rp3d::PhysicsWorld::WorldSettings settings;
    settings.gravity = rp3d::Vector3(0.0f, -9.81f, 0.0f);

    world = common.createPhysicsWorld(settings);
}

void Physics::shutdown() {
    if (world) {
        common.destroyPhysicsWorld(world);
        world = nullptr;
    }
}

void Physics::update(float deltaTime) { world->update(deltaTime); }

rp3d::PhysicsCommon &Physics::getCommon() { return common; }

rp3d::PhysicsWorld &Physics::getWorld() { return *world; }
