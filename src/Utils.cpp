#include "Utils.h"

void Transform::toMatrix(float *model) const {
    bx::mtxSRT(model, scale.x, scale.y, scale.z, rotation.x, rotation.y,
               rotation.z, position.x, position.y, position.z);
}
