#pragma once

#include "Physics.h"
#include "Utils.h"
#include "bgfx/bgfx.h"
#include "bx/math.h"
#include "reactphysics3d/mathematics/Transform.h"
#include <cmath>

class Renderable {
  protected:
    bgfx::VertexLayout layout;
    bgfx::VertexBufferHandle vertexBuffer;
    bgfx::IndexBufferHandle indexBuffer;
    bgfx::TextureHandle textureHandle;

    rp3d::RigidBody *body;
    bx::Vec3 scale;

    bool isLight = false;

  public:
    Renderable(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale,
               bool isLight = false)
        : scale(scale), isLight(isLight) {
        rp3d::Transform transform(
            rp3d::Vector3(position.x, position.y, position.z),
            rp3d::Quaternion::fromEulerAngles(rotation.x, rotation.y,
                                              rotation.z));

        body = Physics::getWorld().createRigidBody(transform);
        body->setType(rp3d::BodyType::DYNAMIC);
        body->setIsAllowedToSleep(false);

        // bgfx
        layout.begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float, true)
            .add(bgfx::Attrib::Normal, 3, bgfx::AttribType::Float)
            .end();
    }

    const bgfx::IndexBufferHandle &getIndexBuffer() const {
        return indexBuffer;
    }
    const bgfx::VertexBufferHandle &getVertexBuffer() const {
        return vertexBuffer;
    }
    const bgfx::TextureHandle &getTextureHandle() const {
        return textureHandle;
    }
    const bool &getLit() const { return isLight; }
    const bx::Vec3 &getScale() const { return scale; }

    rp3d::RigidBody *&getBody() { return body; }

    viewTransform asTransform() {
        const rp3d::Transform &transform = body->getTransform();

        const rp3d::Vector3 &position = transform.getPosition();
        const rp3d::Quaternion &q = transform.getOrientation();

        float x = q.x;
        float y = q.y;
        float z = q.z;
        float w = q.w;

        float sinr = 2.0f * (w * x + y * z);
        float cosr = 1.0f - 2.0f * (x * x + y * y);
        float roll = std::atan2(sinr, cosr);
        float sinp = 2.0f * (w * y - z * x);
        float pitch = std::abs(sinp) >= 1.0f
                          ? std::copysign(float(M_PI) / 2.0f, sinp)
                          : std::asin(sinp);
        float siny = 2.0f * (w * z + x * y);
        float cosy = 1.0f - 2.0f * (y * y + z * z);
        float yaw = std::atan2(siny, cosy);

        return viewTransform(bx::Vec3{position.x, position.y, position.z},
                             bx::Vec3{roll, pitch, yaw}, scale);
    }

    void asGizmoMatrix(float *model) const {
        const rp3d::Transform &transform = body->getTransform();
        const rp3d::Vector3 &position = transform.getPosition();
        gizmoMatrixFromTransform(transform.getOrientation(),
                                 bx::Vec3{position.x, position.y, position.z},
                                 scale, model);
    }

    void setFromGizmoMatrix(const float *model) {
        body->setTransform(
            rp3d::Transform(rp3d::Vector3(model[12], model[13], model[14]),
                            quaternionFromGizmoMatrix(model)));
        body->setLinearVelocity(rp3d::Vector3(0, 0, 0));
        body->setAngularVelocity(rp3d::Vector3(0, 0, 0));

        // scale
        float sx = std::sqrt(model[0] * model[0] + model[1] * model[1] +
                             model[2] * model[2]);

        float sy = std::sqrt(model[4] * model[4] + model[5] * model[5] +
                             model[6] * model[6]);

        float sz = std::sqrt(model[8] * model[8] + model[9] * model[9] +
                             model[10] * model[10]);

        if (!bx::isEqual(scale, bx::Vec3{sx, sy, sz}, 0.0001f)) {
            scale = bx::Vec3{sx, sy, sz};
            setupCollider();
        }
    }

    void translate(bx::Vec3 t) {
        body->setIsSleeping(false);

        rp3d::Transform current = body->getTransform();

        rp3d::Vector3 newPosition =
            current.getPosition() + rp3d::Vector3(t.x, t.y, t.z);

        body->setTransform(
            rp3d::Transform(newPosition, current.getOrientation()));
    }

    void applyForce(bx::Vec3 f) {
        body->applyWorldForceAtCenterOfMass(rp3d::Vector3{f.x, f.y, f.z});
    }

    void setRotation(bx::Vec3 r) {
        body->setIsSleeping(false);

        rp3d::Transform current = body->getTransform();

        body->setTransform(
            rp3d::Transform(current.getPosition(),
                            rp3d::Quaternion::fromEulerAngles(r.x, r.y, r.z)));
    }

    void setPosition(bx::Vec3 p) {
        body->setIsSleeping(false);
        rp3d::Transform current = body->getTransform();

        body->setTransform(rp3d::Transform(rp3d::Vector3{p.x, p.y, p.z},
                                           current.getOrientation()));
        body->setLinearVelocity(rp3d::Vector3(0, 0, 0));
        body->setAngularVelocity(rp3d::Vector3(0, 0, 0));
    }

    bx::Vec3 getPosition() const {
        rp3d::Transform current = body->getTransform();
        auto v = current.getPosition();
        return bx::Vec3{v.x, v.y, v.z};
    }

    bx::Quaternion getRotation() const {
        rp3d::Transform current = body->getTransform();
        auto v = current.getOrientation();
        return bx::Quaternion{v.x, v.y, v.z, v.w};
    }

    virtual void loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) = 0;
    virtual void uploadMesh() = 0;

    virtual void reuploadMesh() = 0;
    virtual void setupCollider() = 0;
};
