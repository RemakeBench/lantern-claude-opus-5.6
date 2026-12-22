#pragma once
#include "../core/scene.h"
constexpr int FPS = 30, FRAMES = 2250;
// Builds the set needed for frame `f` into sc if it is not already there (returns true when rebuilt),
// then poses everything for time t (seconds, continuous).
void validateScene(Scene& sc);
struct Film {
    std::unique_ptr<Scene> sc; int set = -1;
    Scene& at(double frame);            // builds the set when needed and poses it at a (fractional) frame
    static int shotOf(int frame);
    static const char* shotName(int shot);
};
bool synthSoundtrack(const std::string& wavPath);
