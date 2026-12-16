#pragma once

#include "Utils.h"
#include "bgfx/bgfx.h"
#include "bx/math.h"

class Cube {
  private:
    static inline const Vertex kVertices[] = {
        // -Z face
        {-1.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 0.0f},
        {-1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
        // +Z face
        {1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, 1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 1.0f},
        // -X face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 1.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
        // +X face
        {1.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, 1.0f, 1.0f, 1.0f},
        // +Y face
        {-1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f},
        {-1.0f, 1.0f, -1.0f, 0.0f, 1.0f},
        {1.0f, 1.0f, -1.0f, 1.0f, 1.0f},
        // -Y face
        {1.0f, -1.0f, 1.0f, 0.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, -1.0f, 0.0f, 1.0f},
        {-1.0f, -1.0f, -1.0f, 1.0f, 1.0f},
    };

    static inline const uint16_t kIndices[] = {
        0,  2,  1,  1,  2,  3,  4,  6,  5,  5,  6,  7,  8,  10, 9,
        9,  10, 11, 12, 14, 13, 13, 14, 15, 16, 18, 17, 17, 18, 19, // +Y
        20, 22, 21, 21, 22, 23,
    };

    bgfx::VertexLayout layout;

  public:
    bgfx::VertexBufferHandle vertexBuffer;
    bgfx::IndexBufferHandle indexBuffer;
    bgfx::TextureHandle textureHandle;
    Transform transform;

    Cube(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale)
        : transform(position, rotation, scale) {
        layout.begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float, true)
            .end();

        vertexBuffer = bgfx::createVertexBuffer(
            bgfx::copy(kVertices, sizeof(kVertices)), layout);
        indexBuffer =
            bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)));
    }

    void loadTexture(uint8_t *pixels, uint16_t w, uint16_t h);
};
