// Synthesis functions copied from the film: src/film/audio.cpp, plus the few helpers they need from src/core/math.h.
// The bodies are unchanged. Only Bus differs: it takes its length as an argument instead of the film's 75 s.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#define HD inline
#define lerp mixf   // C++20 has std::lerp in the global namespace on some toolchains
constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717959f;
struct vec3 { float x, y, z; };
HD vec3 v3(float x, float y, float z) { return {x, y, z}; }
HD float fmaxf2(float a, float b) { return a > b ? a : b; }
HD float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
HD float saturate(float x) { return clampf(x, 0.f, 1.f); }
HD float lerp(float a, float b, float t) { return a + (b - a) * t; }
HD float smoothstep(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3.f - 2.f * t); }
HD uint32_t hash1(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
HD uint32_t hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 0x8da6b343U ^ (uint32_t)y * 0xd8163841U ^ (uint32_t)z * 0xcb1ab31fU;
    return hash1(h);
}
HD float gnoise(vec3 p) {
    float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z);
    int ix = (int)fx, iy = (int)fy, iz = (int)fz;
    float x = p.x - fx, y = p.y - fy, z = p.z - fz;
    float u = x * x * x * (x * (x * 6 - 15) + 10), v = y * y * y * (y * (y * 6 - 15) + 10), w = z * z * z * (z * (z * 6 - 15) + 10);
    auto g = [&](int i, int j, int k) {
        uint32_t h = hash3(ix + i, iy + j, iz + k);
        float gx = (float)(h & 1023) * (2.f / 1023.f) - 1.f, gy = (float)((h >> 10) & 1023) * (2.f / 1023.f) - 1.f,
              gz = (float)((h >> 20) & 1023) * (2.f / 1023.f) - 1.f;
        return gx * (x - i) + gy * (y - j) + gz * (z - k);
    };
    float a = lerp(lerp(g(0, 0, 0), g(1, 0, 0), u), lerp(g(0, 1, 0), g(1, 1, 0), u), v);
    float b = lerp(lerp(g(0, 0, 1), g(1, 0, 1), u), lerp(g(0, 1, 1), g(1, 1, 1), u), v);
    return lerp(a, b, w) * 1.35f;
}

// ---------------------------------------------------------------- from src/film/audio.cpp
constexpr int SR = 48000; using V = std::vector<float>;
struct Rnd { uint32_t s; explicit Rnd(uint32_t x) : s(hash1(x + 77)) {} float f() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; } float n() { return f() * 2 - 1; } float r(float a, float b) { return a + (b - a) * f(); } };
int N(float sec) { return std::max(1, (int)(sec * SR)); }
struct Bq { float b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0; float operator()(float x) { float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
Bq filt(int type, float f, float q) { f = clampf(f, 15.f, SR * .45f); float w = TAU * f / SR, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al; Bq b{}; if (type == 0) { b.b0 = (1 - c) / 2; b.b1 = 1 - c; b.b2 = b.b0; } else if (type == 1) { b.b0 = (1 + c) / 2; b.b1 = -(1 + c); b.b2 = b.b0; } else { b.b0 = al; b.b1 = 0; b.b2 = -al; } b.a1 = -2 * c; b.a2 = 1 - al; b.b0 /= a0; b.b1 /= a0; b.b2 /= a0; b.a1 /= a0; b.a2 /= a0; return b; }
Bq LP(float f, float q = .707f) { return filt(0, f, q); } Bq HP(float f, float q = .707f) { return filt(1, f, q); } Bq BP(float f, float q) { return filt(2, f, q); }
void run(V& v, Bq b) { for (auto& x : v) x = b(x); }
V noise(float d, uint32_t s) { Rnd r(s); V v(N(d)); for (auto& x : v) x = r.n(); return v; }
template <class F> V make(float d, F f) { V v(N(d)); for (size_t i = 0; i < v.size(); i++) v[i] = f((float)i / SR, (float)i / v.size()); return v; }
template <class F> void env(V& v, F f) { for (size_t i = 0; i < v.size(); i++) v[i] *= f((float)i / SR, (float)i / v.size()); }
float ad(float t, float a, float d) { return t < a ? t / a : expf(-(t - a) / d); }
float win(float u, float a = .1f, float b = .1f) { return smoothstep(0, a, u) * (1 - smoothstep(1 - b, 1, u)); }
// struck metal: a bank of decaying inharmonic modes excited by a short noise burst
V clunk(float f0, float bright, float decay, uint32_t s, float d = .9f) {
    Rnd r(s); V ex = noise(d, s + 1); env(ex, [&](float t, float) { return expf(-t * 900.f) + .10f * expf(-t * 90.f); }); V o(ex.size(), 0); const float ra[9] = {1, 1.47f, 2.09f, 2.56f, 3.39f, 4.08f, 5.2f, 6.63f, 8.1f};
    for (int k = 0; k < 9; k++) { float f = f0 * ra[k] * r.r(.97f, 1.03f), a = powf(bright, (float)k), dc = decay / (1 + k * .45f); float ph = r.r(0, TAU); float w = 0; for (size_t i = 0; i < o.size(); i++) { float t = (float)i / SR; w = sinf(TAU * f * t + ph) * expf(-t / dc) * (1 - expf(-t * 2500.f)); o[i] += w * a * .5f; } }
    Bq b = BP(f0 * 3, .8f); for (size_t i = 0; i < o.size(); i++) o[i] += b(ex[i]) * 1.6f * bright; return o;
}
V thud(float f0, float d, uint32_t s) { V v = make(d * 4, [&](float t, float) { return sinf(TAU * f0 * (t + .012f * (1 - expf(-t * 60)))) * expf(-t / d); }); V n = noise(d * 4, s); run(n, LP(f0 * 6)); env(n, [&](float t, float) { return expf(-t / (d * .25f)); }); for (size_t i = 0; i < v.size(); i++) v[i] += n[i] * 1.4f; return v; }
V click(uint32_t s, float f = 2600, float g = 1) { V a = clunk(f, .6f, .010f, s, .08f); V b = clunk(f * .62f, .5f, .014f, s + 5, .10f); V o(N(.13f), 0); for (size_t i = 0; i < a.size(); i++) o[i] += a[i] * g; int k = N(.022f); for (size_t i = 0; i < b.size() && i + k < o.size(); i++) o[i + k] += b[i] * .6f * g; return o; }
V beep(float f, float d, float soft = .006f) { return make(d, [&](float t, float u) { return (sinf(TAU * f * t) + .22f * sinf(TAU * 2 * f * t) + .08f * sinf(TAU * 3 * f * t)) * smoothstep(0, soft, t) * smoothstep(0, soft * 2, d - t); }); }
V hiss(float d, float f0, float f1, uint32_t s, float q = .8f) { V v = noise(d, s); Bq b = BP(f0, q); for (size_t i = 0; i < v.size(); i++) { if (i % 64 == 0) { float u = (float)i / v.size(); Bq n = BP(f0 * powf(f1 / f0, u), q); n.x1 = b.x1; n.x2 = b.x2; n.y1 = b.y1; n.y2 = b.y2; b = n; } v[i] = b(v[i]) * 2.2f; } return v; }
// small geared motor: whine with load jitter, gear mesh sidebands and a bearing hiss
V servo(float d, float f0, float f1, uint32_t s) { V n = noise(d, s); Bq b = BP(3800, 1.2f); float ph = 0, ph2 = 0; V v(N(d)); for (size_t i = 0; i < v.size(); i++) { float t = (float)i / SR, u = (float)i / v.size(); float sp = smoothstep(0, .12f, u) * (1 - smoothstep(.86f, 1.f, u)); float f = lerp(f0 * .45f, lerp(f0, f1, u), sp) * (1 + .012f * gnoise(v3(t * 13, (float)s, 0)) + .004f * sinf(TAU * 31 * t)); ph += f / SR; ph2 += f * .137f / SR; float w = sinf(TAU * ph) * .5f + .28f * sinf(TAU * 2 * ph + .4f) + .16f * sinf(TAU * 3.02f * ph) + .10f * sinf(TAU * 5.01f * ph); w *= 1 + .35f * sinf(TAU * ph2); v[i] = (w * .55f + b(n[i]) * .9f) * powf(sp, .7f); } return v; }
// stick-slip creak: irregular pulses ringing a few metal modes
V creak(float d, float f, float rate, uint32_t s) { Rnd r(s); V ex(N(d), 0); float t = 0; while (t < d) { float u = t / d; float rr = rate * (1 + .8f * gnoise(v3(u * 5, (float)s, 2))) ; ex[std::min(ex.size() - 1, (size_t)(t * SR))] += r.r(.4f, 1.f) * win(u, .15f, .25f); t += 1.f / fmaxf2(6.f, rr) * r.r(.75f, 1.3f); } V o(ex.size(), 0); float fm[6] = {1, 1.62f, 2.41f, 3.3f, 4.7f, 6.3f}; for (int k = 0; k < 6; k++) { Bq b = BP(f * fm[k] * r.r(.95f, 1.05f), 26); for (size_t i = 0; i < ex.size(); i++) o[i] += b(ex[i]) * 14.f / (1 + k * .55f); } return o; }
V drip(float f, uint32_t s) { Rnd r(s); float up = r.r(.6f, 1.8f); return make(.16f, [&](float t, float) { return sinf(TAU * f * (t + up * t * t * 3)) * expf(-t * 38) * (1 - expf(-t * 1500)); }); }
V breath(float d, bool in, uint32_t s) { V v = noise(d, s), o(v.size(), 0); float fm[4] = {in ? 620.f : 430.f, in ? 1500.f : 1050.f, in ? 2700.f : 2100.f, in ? 5200.f : 3400.f}, g[4] = {.9f, .8f, .5f, in ? .5f : .18f}; for (int k = 0; k < 4; k++) { Bq b = BP(fm[k], 1.5f); for (size_t i = 0; i < v.size(); i++) o[i] += b(v[i]) * g[k]; } env(o, [&](float t, float u) { float e = in ? powf(sinf(PI * powf(u, .72f)), 1.3f) : powf(sinf(PI * powf(u, .45f)), 1.6f); return e * (1 + .18f * gnoise(v3(t * 9, (float)s, 0))); }); return o; }
V fanBed(float d, float hz, float cut, uint32_t s) { V v = noise(d, s); run(v, LP(cut)); run(v, LP(cut * 1.6f)); Bq h = HP(60); for (size_t i = 0; i < v.size(); i++) { float t = (float)i / SR; v[i] = h(v[i]) * 2.4f * (1 + .08f * sinf(TAU * .37f * t)) + .10f * sinf(TAU * hz * t) + .06f * sinf(TAU * hz * 2.01f * t) + .035f * sinf(TAU * hz * 6.03f * t) * (1 + .3f * sinf(TAU * .8f * t)); } return v; }
struct Bus { V l, r; explicit Bus(float dur) : l(N(dur), 0), r(N(dur), 0) {}
    void add(const V& v, float at, float g, float pan = 0) { int o = (int)(at * SR); float a = (pan + 1) * PI / 4, gl = cosf(a) * g * 1.414f, gr = sinf(a) * g * 1.414f; for (size_t i = 0; i < v.size(); i++) { int k = o + (int)i; if (k < 0 || k >= (int)l.size()) continue; l[k] += v[i] * gl; r[k] += v[i] * gr; } } };
// feedback delay network: metal tube sized rooms
void reverb(Bus& b, float rt, float damp, float wet, float size) {
    const int base[8] = {1117, 1361, 1663, 1933, 2287, 2593, 2917, 3307}; int d[8]; V line[8]; int p[8] = {}; float lp[8] = {}, g[8]; for (int i = 0; i < 8; i++) { d[i] = (int)(base[i] * size); line[i].assign(d[i], 0); g[i] = powf(10.f, -3.f * d[i] / SR / rt); }
    for (size_t n = 0; n < b.l.size(); n++) { float o[8], s = 0; for (int i = 0; i < 8; i++) { o[i] = line[i][p[i]]; s += o[i]; } float L = 0, R = 0; for (int i = 0; i < 8; i++) (i & 1 ? R : L) += o[i] * (i & 2 ? -1.f : 1.f); for (int i = 0; i < 8; i++) { float x = (o[i] - s * .25f) * g[i]; lp[i] += (x - lp[i]) * damp; line[i][p[i]] = lp[i] + (i & 1 ? b.r[n] : b.l[n]) * .5f; p[i] = (p[i] + 1) % d[i]; } b.l[n] += L * wet; b.r[n] += R * wet; }
}
