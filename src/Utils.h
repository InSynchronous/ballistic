#pragma once

#include "bx/math.h"

struct Vertex {
    float x, y, z;
    float u, v;
    float nx, ny, nz;
};

struct Camera {
    bx::Vec3 cameraPos;
    bx::Vec3 cameraUp = {0.0f, 1.0f, 0.0f};
    bx::Vec3 cameraFront;
    void (*asView)(float *) = nullptr;
};

struct viewTransform {
    bx::Vec3 position;
    bx::Vec3 rotation;
    bx::Vec3 scale;

    void toMatrix(float *model) const;
};
