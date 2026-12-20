#pragma once

#include "Renderer.h"
struct AppState {
    bool keys[GLFW_KEY_LAST + 1] = {false};
};

extern AppState state;
