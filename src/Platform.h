#pragma once

#include "Cube.h"

enum class PlatformType { STATIC, ROTATING };

class Platform : public Cube {
  public:
    PlatformType type;
    bx::Vec3 og_rotation;

    Platform(bx::Vec3 position, bx::Vec3 rotation, bx::Vec3 scale,
             PlatformType type = PlatformType::STATIC)
        : og_rotation(rotation), type(type),
          Cube(position, rotation, scale, false, false) {}
};
