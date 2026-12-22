#include "Sphere.h"

void Sphere::loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) {
    const bgfx::Memory *memory = bgfx::copy(pixels, w * h * 4);
    textureHandle =
        bgfx::createTexture2D(w, h, false, 1, bgfx::TextureFormat::RGBA8,
                              BGFX_SAMPLER_V_CLAMP, memory);
}

void Sphere::uploadMesh() {
    vertexBuffer = bgfx::createVertexBuffer(
        bgfx::copy(kVertices, sizeof(kVertices)), layout);
    indexBuffer =
        bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
}

void Sphere::reuploadMesh() {
    bgfx::destroy(vertexBuffer);
    bgfx::destroy(indexBuffer);
    vertexBuffer = bgfx::createVertexBuffer(
        bgfx::copy(kVertices, sizeof(kVertices)), layout);
    indexBuffer =
        bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
}

void Sphere::setupCollider() {
    if (body->getNbColliders() > 0) {
        rp3d::Collider *collider = body->getCollider(0);
        auto *sphereShape =
            static_cast<rp3d::SphereShape *>(collider->getCollisionShape());
        sphereShape->setRadius(scale.z);
        body->updateMassPropertiesFromColliders();
        return;
    }

    auto *shape = Physics::getCommon().createSphereShape(scale.z);
    rp3d::Collider *collider =
        body->addCollider(shape, rp3d::Transform::identity());
    collider->getMaterial().setBounciness(0.0f);
}
