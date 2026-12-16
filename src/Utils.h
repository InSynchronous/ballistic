#pragma once

#include "bx/math.h"

struct Vertex {
    float x, y, z;
    float u, v;
};

struct Transform {
    bx::Vec3 position;
    bx::Vec3 rotation;
    bx::Vec3 scale;

    void toMatrix(float *model) const;
};
