// Vector stroke font written for this film (technical sans). Capitals have height 1, baseline y=0.
#pragma once
#include <string>
#include <vector>
#include "math.h"
std::vector<std::vector<vec2>> textStrokes(const std::string& s, float spacing = 1.f);  // polylines, 1-point = dot
float textWidth(const std::string& s, float spacing = 1.f);
// UTF-8 "·" (middle dot), "→", "↑", "°", "±" are supported.
