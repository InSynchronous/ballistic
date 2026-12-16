#pragma once

#include "Utils.h"
#include "bgfx/bgfx.h"

class Renderable {
  protected:
    bgfx::VertexLayout layout;

  public:
    Renderable(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale)
        : transform(position, rotation, scale) {}

    bgfx::VertexBufferHandle vertexBuffer;
    bgfx::IndexBufferHandle indexBuffer;
    bgfx::TextureHandle textureHandle;
    Transform transform;

    virtual void loadTexture(uint8_t *pixels, uint16_t w, uint16_t h) = 0;
    virtual void uploadMesh() = 0;
};
