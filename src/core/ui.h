// Anti-aliased vector drawing into an RGBA8 image: all in-world screens (CRT, tablet, status panels) are drawn with this.
#pragma once
#include <string>
#include "scene.h"
struct Canvas {
    Image& im; vec3 col{1, 1, 1}; float alpha = 1;   // coordinates in pixels, y down
    explicit Canvas(Image& i) : im(i) {}
    void clear(vec3 c);
    void fill(float x, float y, float w, float h);                    // axis-aligned rect
    void rrect(float x, float y, float w, float h, float r, float line = 0);   // line=0 filled, else stroke width
    void line(vec2 a, vec2 b, float w);
    void poly(const std::vector<vec2>& p, float w, bool closed = false);
    void circle(vec2 c, float r, float line = 0, float a0 = 0, float a1 = 360);
    float text(const std::string& s, float x, float y, float cap, int align = -1, float weight = .15f, float spacing = 1.f);  // y = baseline
    void glow(float radius, float amount);                            // phosphor bloom: adds a blurred copy
};
