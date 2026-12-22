#include "Cube.h"
#include "bgfx/bgfx.h"
#include <iostream>

void Cube::loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) {
    const bgfx::Memory *memory = bgfx::copy(pixels, w * h * 4);
    textureHandle =
        bgfx::createTexture2D(w, h, false, 1, bgfx::TextureFormat::RGBA8,
                              BGFX_SAMPLER_V_CLAMP, memory);
}

void Cube::uploadMesh() {
    vertexBuffer = bgfx::createVertexBuffer(
        bgfx::copy(kVertices, sizeof(kVertices)), layout);
    indexBuffer =
        bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
}

void Cube::reuploadMesh() {
    bgfx::destroy(vertexBuffer);
    bgfx::destroy(indexBuffer);
    vertexBuffer = bgfx::createVertexBuffer(
        bgfx::copy(kVertices, sizeof(kVertices)), layout);
    indexBuffer =
        bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
}

void Cube::setupCollider() {
    rp3d::Vector3 halfExtents(scale.x, scale.y, scale.z);

    if (body->getNbColliders() > 0) {
        rp3d::Collider *collider = body->getCollider(0);
        auto *boxShape =
            static_cast<rp3d::BoxShape *>(collider->getCollisionShape());
        boxShape->setHalfExtents(halfExtents);
        body->updateMassPropertiesFromColliders();
        return;
    }

    rp3d::BoxShape *shape = Physics::getCommon().createBoxShape(halfExtents);
    rp3d::Collider *collider =
        body->addCollider(shape, rp3d::Transform::identity());
    collider->getMaterial().setBounciness(0.0f);
}
