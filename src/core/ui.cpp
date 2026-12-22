#include "ui.h"
#include <algorithm>
#include "font.h"
static void blend(Image& im, int x, int y, vec3 c, float a) { uint8_t* q = &im.px[4 * ((size_t)y * im.w + x)]; for (int i = 0; i < 3; i++) q[i] = (uint8_t)(q[i] + (c[i] * 255.f - q[i]) * a + .5f); q[3] = 255; }
template <class F> static void area(Canvas& c, float x0, float y0, float x1, float y1, F cov) {
    int a = std::max(0, (int)floorf(x0)), b = std::min(c.im.w, (int)ceilf(x1)), d = std::max(0, (int)floorf(y0)), e = std::min(c.im.h, (int)ceilf(y1));
    for (int y = d; y < e; y++) for (int x = a; x < b; x++) { float v = saturate(cov(v2(x + .5f, y + .5f))) * c.alpha; if (v > 0) blend(c.im, x, y, c.col, v); }
    c.im.dirty = true;
}
void Canvas::clear(vec3 c) { for (size_t i = 0; i < im.px.size(); i += 4) { im.px[i] = (uint8_t)(c.x * 255); im.px[i + 1] = (uint8_t)(c.y * 255); im.px[i + 2] = (uint8_t)(c.z * 255); im.px[i + 3] = 255; } im.dirty = true; }
void Canvas::fill(float x, float y, float w, float h) { area(*this, x - 1, y - 1, x + w + 1, y + h + 1, [=](vec2 p) { return std::min(std::min(p.x - x, x + w - p.x), std::min(p.y - y, y + h - p.y)) + .5f; }); }
void Canvas::rrect(float x, float y, float w, float h, float r, float ln) {
    area(*this, x - ln - 1, y - ln - 1, x + w + ln + 1, y + h + ln + 1, [=](vec2 p) { vec2 q = v2(fabsf(p.x - x - w * .5f) - w * .5f + r, fabsf(p.y - y - h * .5f) - h * .5f + r); float d = length(v2(fmaxf2(q.x, 0), fmaxf2(q.y, 0))) + fminf2(fmaxf2(q.x, q.y), 0) - r; return ln > 0 ? ln * .5f - fabsf(d) + .5f : .5f - d; });
}
void Canvas::line(vec2 a, vec2 b, float w) {
    float r = w * .5f + 1; vec2 ba = b - a; float l = dot(ba, ba);
    area(*this, std::min(a.x, b.x) - r, std::min(a.y, b.y) - r, std::max(a.x, b.x) + r, std::max(a.y, b.y) + r, [=](vec2 p) { vec2 pa = p - a; float t = l > 0 ? saturate(dot(pa, ba) / l) : 0; return w * .5f - length(pa - ba * t) + .5f; });
}
void Canvas::poly(const std::vector<vec2>& p, float w, bool cl) {
    if (p.empty()) return; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto q : p) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
    float r = w * .5f + 1; size_t n = p.size();
    area(*this, x0 - r, y0 - r, x1 + r, y1 + r, [&](vec2 q) { float d = 1e9f; if (n == 1) d = length(q - p[0]); for (size_t i = 0; i + (cl ? 0 : 1) < n; i++) { vec2 a = p[i], ba = p[(i + 1) % n] - a, pa = q - a; float l = dot(ba, ba), t = l > 0 ? saturate(dot(pa, ba) / l) : 0; d = std::min(d, length(pa - ba * t)); } return w * .5f - d + .5f; });
}
void Canvas::circle(vec2 c, float r, float ln, float a0, float a1) {
    if (a1 - a0 >= 359.9f || ln <= 0) { area(*this, c.x - r - ln - 1, c.y - r - ln - 1, c.x + r + ln + 1, c.y + r + ln + 1, [=](vec2 p) { float d = length(p - c) - r; return ln > 0 ? ln * .5f - fabsf(d) + .5f : .5f - d; }); return; }
    std::vector<vec2> p; int n = std::max(4, (int)((a1 - a0) / 4)); for (int i = 0; i <= n; i++) { float a = lerp(a0, a1, (float)i / n) * DEG; p.push_back({c.x + r * cosf(a), c.y - r * sinf(a)}); } poly(p, ln);
}
float Canvas::text(const std::string& s, float x, float y, float cap, int al, float wt, float sp) {
    float W = textWidth(s, sp) * cap, x0 = al < 0 ? x : (al == 0 ? x - W * .5f : x - W);
    for (auto& st : textStrokes(s, sp)) { std::vector<vec2> p; for (auto q : st) p.push_back({x0 + q.x * cap, y - q.y * cap}); poly(p, wt * cap); }
    return W;
}
void Canvas::glow(float rad, float amt) {
    int w = im.w, h = im.h, r = std::max(1, (int)rad); std::vector<float> a((size_t)w * h * 3), b(a.size());
    for (size_t i = 0; i < (size_t)w * h; i++) for (int k = 0; k < 3; k++) a[3 * i + k] = im.px[4 * i + k];
    for (int it = 0; it < 2; it++) {
        parallelFor(h, [&](int y) { for (int k = 0; k < 3; k++) { float s = 0; for (int x = -r; x <= r; x++) s += a[3 * ((size_t)y * w + std::clamp(x, 0, w - 1)) + k]; for (int x = 0; x < w; x++) { b[3 * ((size_t)y * w + x) + k] = s / (2 * r + 1); s += a[3 * ((size_t)y * w + std::min(w - 1, x + r + 1)) + k] - a[3 * ((size_t)y * w + std::max(0, x - r)) + k]; } } });
        parallelFor(w, [&](int x) { for (int k = 0; k < 3; k++) { float s = 0; for (int y = -r; y <= r; y++) s += b[3 * ((size_t)std::clamp(y, 0, h - 1) * w + x) + k]; for (int y = 0; y < h; y++) { a[3 * ((size_t)y * w + x) + k] = s / (2 * r + 1); s += b[3 * ((size_t)std::min(h - 1, y + r + 1) * w + x) + k] - b[3 * ((size_t)std::max(0, y - r) * w + x) + k]; } } });
    }
    for (size_t i = 0; i < (size_t)w * h; i++) for (int k = 0; k < 3; k++) im.px[4 * i + k] = (uint8_t)std::min(255.f, im.px[4 * i + k] + a[3 * i + k] * amt);
    im.dirty = true;
}
