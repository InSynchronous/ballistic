#pragma once

#include "bx/math.h"
#include "reactphysics3d/mathematics/Quaternion.h"

// stupid ahh fix
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
//
#include <json.hpp>

using json = nlohmann::json;

struct Vertex {
    float x, y, z;
    float u, v;
    float nx, ny, nz;
};

// Column-major SRT matrix in the layout ImGuizmo expects (basis axes in the
// columns, translation in [12..14]). Built straight from the orientation
// quaternion: routing rotation through Euler angles loses/flips it (the gizmo
// decompose order doesn't match ours), which made the gizmo fight the body.
void gizmoMatrixFromTransform(const reactphysics3d::Quaternion &rotation,
                              const bx::Vec3 &position, const bx::Vec3 &scale,
                              float *model);

// Inverse of gizmoMatrixFromTransform(): strips scale from the basis columns
// and converts the rotation back to a quaternion (sign may flip, same
// rotation).
reactphysics3d::Quaternion quaternionFromGizmoMatrix(const float *model);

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

json vec3ToJson(const bx::Vec3 &v);
json quaternionToJson(const bx::Quaternion &v);

bx::Vec3 jsonToVec3(const json &obj);
bx::Quaternion jsonToQuaternion(const json &obj);
