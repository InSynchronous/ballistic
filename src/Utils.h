#pragma once

#include "bx/math.h"

// stupid ahh fix
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on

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
    bx::Vec3 position = {0, 0, 0};
    bx::Vec3 rotation = {0, 0, 0};
    bx::Vec3 scale = {0, 0, 0};

    void toMatrix(float *model) const;

    static viewTransform fromMatrix(const float *model) {
        float translation[3];
        float rotationDegrees[3];
        float scaling[3];

        ImGuizmo::DecomposeMatrixToComponents(model, translation,
                                              rotationDegrees, scaling);

        return viewTransform{
            .position = {translation[0], translation[1], translation[2]},
            .rotation = {bx::toRad(rotationDegrees[0]),
                         bx::toRad(rotationDegrees[1]),
                         bx::toRad(rotationDegrees[2])},
            .scale = {scaling[0], scaling[1], scaling[2]}};
    }
};
