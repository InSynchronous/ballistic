#pragma once

#include "GLFW/glfw3.h"
struct AppState {
    bool keys[GLFW_KEY_LAST + 1] = {false};
};

extern AppState state;
