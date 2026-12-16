#include "Cube.h"
#include "bgfx/bgfx.h"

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
