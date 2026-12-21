#pragma once

#include "Renderable.h"
#include "Utils.h"
#include "bx/math.h"
#include "reactphysics3d/engine/PhysicsWorld.h"

#include <reactphysics3d/reactphysics3d.h>

class Cube : public Renderable {
  private:
    static inline const Vertex kVertices[] = {
        // -Z face
        {-1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f},
        {-1.0f, -1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f},
        {1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f},

        // +Z face
        {1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
        {-1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f},

        // -X face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 0.0f, 0.0f},

        // +X face
        {1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f},

        // +Y face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f},

        // -Y face
        {1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 0.0f, -1.0f, 0.0f},
    };

    static inline const uint16_t kIndices[] = {
        0,  2,  1,  1,  2,  3,  4,  6,  5,  5,  6,  7,  8,  10, 9,
        9,  10, 11, 12, 14, 13, 13, 14, 15, 16, 18, 17, 17, 18, 19, // +Y
        20, 22, 21, 21, 22, 23,
    };

  public:
    Cube(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale,
         bool dynamic = false, bool isLight = false)
        : Renderable(position, rotation, scale, isLight) {
        auto *shape = Physics::getCommon().createBoxShape(
            reactphysics3d::Vector3(scale.x, scale.y, scale.z));

        body->addCollider(shape, rp3d::Transform::identity());
        rp3d::Collider *collider = body->getCollider(0);
        collider->getMaterial().setBounciness(0.0f);
        body->setType(dynamic ? rp3d::BodyType::DYNAMIC
                              : rp3d::BodyType::STATIC);
    }

    void loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) override;
    void uploadMesh() override;
};
