#pragma once

#include "miniaudio.h"
#include <string>

class Audio {
  private:
    static ma_engine engine;

  public:
    static void init();

    static void playWav(std::string path);

    static void deInit();
};
