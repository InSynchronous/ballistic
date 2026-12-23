#include "Utils.h"

#include <cmath>
#include <json.hpp>

using json = nlohmann::json;

void viewTransform::toMatrix(float *model) const {
    bx::mtxSRT(model, scale.x, scale.y, scale.z, rotation.x, rotation.y,
               rotation.z, position.x, position.y, position.z);
}

void gizmoMatrixFromTransform(const reactphysics3d::Quaternion &q,
                              const bx::Vec3 &position, const bx::Vec3 &scale,
                              float *model) {
    const float x = q.x;
    const float y = q.y;
    const float z = q.z;
    const float w = q.w;

    // rotation matrix rows, column-vector convention
    const float r00 = 1.0f - 2.0f * (y * y + z * z);
    const float r01 = 2.0f * (x * y - z * w);
    const float r02 = 2.0f * (x * z + y * w);
    const float r10 = 2.0f * (x * y + z * w);
    const float r11 = 1.0f - 2.0f * (x * x + z * z);
    const float r12 = 2.0f * (y * z - x * w);
    const float r20 = 2.0f * (x * z - y * w);
    const float r21 = 2.0f * (y * z + x * w);
    const float r22 = 1.0f - 2.0f * (x * x + y * y);

    // column-major: each column is a scaled basis axis
    model[0] = r00 * scale.x;
    model[1] = r10 * scale.x;
    model[2] = r20 * scale.x;
    model[3] = 0.0f;
    model[4] = r01 * scale.y;
    model[5] = r11 * scale.y;
    model[6] = r21 * scale.y;
    model[7] = 0.0f;
    model[8] = r02 * scale.z;
    model[9] = r12 * scale.z;
    model[10] = r22 * scale.z;
    model[11] = 0.0f;
    model[12] = position.x;
    model[13] = position.y;
    model[14] = position.z;
    model[15] = 1.0f;
}

reactphysics3d::Quaternion quaternionFromGizmoMatrix(const float *model) {
    // column-major basis vectors; normalize to strip scale
    float c[3][3];
    for (int col = 0; col < 3; col++) {
        const float len = std::sqrt(model[col * 4 + 0] * model[col * 4 + 0] +
                                    model[col * 4 + 1] * model[col * 4 + 1] +
                                    model[col * 4 + 2] * model[col * 4 + 2]);
        const float inv = len > 0.0f ? 1.0f / len : 0.0f;
        for (int row = 0; row < 3; row++) {
            c[col][row] = model[col * 4 + row] * inv;
        }
    }

    const float r00 = c[0][0];
    const float r10 = c[0][1];
    const float r20 = c[0][2];
    const float r01 = c[1][0];
    const float r11 = c[1][1];
    const float r21 = c[1][2];
    const float r02 = c[2][0];
    const float r12 = c[2][1];
    const float r22 = c[2][2];

    float x, y, z, w;
    const float trace = r00 + r11 + r22;
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        w = 0.25f * s;
        x = (r21 - r12) / s;
        y = (r02 - r20) / s;
        z = (r10 - r01) / s;
    } else if (r00 > r11 && r00 > r22) {
        const float s = std::sqrt(1.0f + r00 - r11 - r22) * 2.0f;
        w = (r21 - r12) / s;
        x = 0.25f * s;
        y = (r01 + r10) / s;
        z = (r02 + r20) / s;
    } else if (r11 > r22) {
        const float s = std::sqrt(1.0f + r11 - r00 - r22) * 2.0f;
        w = (r02 - r20) / s;
        x = (r01 + r10) / s;
        y = 0.25f * s;
        z = (r12 + r21) / s;
    } else {
        const float s = std::sqrt(1.0f + r22 - r00 - r11) * 2.0f;
        w = (r10 - r01) / s;
        x = (r02 + r20) / s;
        y = (r12 + r21) / s;
        z = 0.25f * s;
    }

    const float len = std::sqrt(x * x + y * y + z * z + w * w);
    const float inv = len > 0.0f ? 1.0f / len : 0.0f;
    return reactphysics3d::Quaternion(x * inv, y * inv, z * inv, w * inv);
}

json vec3ToJson(const bx::Vec3 &v) { return json::array({v.x, v.y, v.z}); }
json quaternionToJson(const bx::Quaternion &v) {
    return json::array({v.x, v.y, v.z, v.w});
}

bx::Vec3 jsonToVec3(const json &obj) {
    return bx::Vec3{obj[0], obj[1], obj[2]};
}

bx::Quaternion jsonToQuaternion(const json &obj) {
    return bx::Quaternion{obj[0], obj[1], obj[2], obj[3]};
}
