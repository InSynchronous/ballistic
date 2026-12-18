#pragma once

#include <reactphysics3d/reactphysics3d.h>

class Physics {
  private:
    static rp3d::PhysicsCommon common;
    static rp3d::PhysicsWorld *world;

  public:
    static void init();
    static void shutdown();
    static void update(float deltaTime);

    static rp3d::PhysicsCommon &getCommon();
    static rp3d::PhysicsWorld &getWorld();
};
