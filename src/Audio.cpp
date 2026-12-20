#include "Audio.h"
#include <stdexcept>

ma_engine Audio::engine;

void Audio::init() {
    if (ma_engine_init(NULL, &Audio::engine) != MA_SUCCESS) {
        throw std::runtime_error("Failed to initialize audio engine.\n");
    }
}

void Audio::playWav(std::string s) {
    ma_engine_play_sound(&Audio::engine, s.c_str(), nullptr);
}

void Audio::deInit() { ma_engine_uninit(&Audio::engine); }
