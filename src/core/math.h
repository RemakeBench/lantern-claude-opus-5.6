// Small math library shared by host code and CUDA/OptiX device code.
#pragma once
#include <cmath>
#include <math.h>
#include <numeric>
#include <cstdint>
#if defined(__CUDACC__)
#define HD __host__ __device__ __forceinline__
#define HDN __host__ __device__ __noinline__
#else
#define HD inline
#define HDN inline
#endif

// C++20 <cmath> puts std::lerp(float,float,float) in the global namespace on some toolchains; keep ours unambiguous.
#define lerp mixf
constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717959f;
constexpr float DEG = PI / 180.f;

struct vec2 { float x, y; };
struct vec3 {
    float x, y, z;
    HD float& operator[](int i) { return (&x)[i]; }
    HD float operator[](int i) const { return (&x)[i]; }
};
struct vec4 { float x, y, z, w; };
struct ivec3 { int x, y, z; };

HD vec2 v2(float x, float y) { return {x, y}; }
HD vec3 v3(float x, float y, float z) { return {x, y, z}; }
HD vec3 v3(float s) { return {s, s, s}; }
HD vec4 v4(float x, float y, float z, float w) { return {x, y, z, w}; }

HD vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
HD vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
HD vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
HD vec2 operator*(float s, vec2 a) { return {a.x * s, a.y * s}; }
HD vec2 operator-(vec2 a) { return {-a.x, -a.y}; }
HD float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
HD float cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }
HD float length(vec2 a) { return sqrtf(dot(a, a)); }
HD vec2 normalize(vec2 a) { float l = length(a); return l > 0 ? a * (1.f / l) : v2(1, 0); }

HD vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
HD vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
HD vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
HD vec3 operator/(vec3 a, vec3 b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
HD vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
HD vec3 operator*(float s, vec3 a) { return {a.x * s, a.y * s, a.z * s}; }
HD vec3 operator/(vec3 a, float s) { return a * (1.f / s); }
HD vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
HD vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
HD vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
HD vec3& operator*=(vec3& a, vec3 b) { a = a * b; return a; }
HD vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
HD float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
HD vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
HD float length(vec3 a) { return sqrtf(dot(a, a)); }
HD float length2(vec3 a) { return dot(a, a); }
HD vec3 normalize(vec3 a) { float l = length(a); return l > 1e-20f ? a * (1.f / l) : v3(0, 0, 1); }
HD vec3 reflect(vec3 i, vec3 n) { return i - n * (2.f * dot(i, n)); }

HD vec4 operator+(vec4 a, vec4 b) { return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
HD vec4 operator*(vec4 a, float s) { return {a.x * s, a.y * s, a.z * s, a.w * s}; }

HD float fminf2(float a, float b) { return a < b ? a : b; }
HD float fmaxf2(float a, float b) { return a > b ? a : b; }
HD float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
HD float saturate(float x) { return clampf(x, 0.f, 1.f); }
HD float lerp(float a, float b, float t) { return a + (b - a) * t; }
HD vec2 lerp(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
HD vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
HD vec3 lerp(vec3 a, vec3 b, vec3 t) { return {lerp(a.x, b.x, t.x), lerp(a.y, b.y, t.y), lerp(a.z, b.z, t.z)}; }
HD float smoothstep(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3.f - 2.f * t); }
HD float smootherstep(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * t * (t * (t * 6.f - 15.f) + 10.f); }
HD float fractf(float x) { return x - floorf(x); }
HD float sqr(float x) { return x * x; }
HD float signf(float x) { return x < 0 ? -1.f : 1.f; }
HD float maxc(vec3 a) { return fmaxf2(a.x, fmaxf2(a.y, a.z)); }
HD float minc(vec3 a) { return fminf2(a.x, fminf2(a.y, a.z)); }
HD float lum(vec3 a) { return 0.2126f * a.x + 0.7152f * a.y + 0.0722f * a.z; }
HD vec3 vmin(vec3 a, vec3 b) { return {fminf2(a.x, b.x), fminf2(a.y, b.y), fminf2(a.z, b.z)}; }
HD vec3 vmax(vec3 a, vec3 b) { return {fmaxf2(a.x, b.x), fmaxf2(a.y, b.y), fmaxf2(a.z, b.z)}; }
HD vec3 vabs(vec3 a) { return {fabsf(a.x), fabsf(a.y), fabsf(a.z)}; }
HD vec3 vexp(vec3 a) { return {expf(a.x), expf(a.y), expf(a.z)}; }
HD bool finite3(vec3 a) { return fabsf(a.x) < 1e30f && fabsf(a.y) < 1e30f && fabsf(a.z) < 1e30f; }

// Orthonormal basis from a normal (Duff et al.)
HD void onb(vec3 n, vec3& t, vec3& b) {
    float s = n.z >= 0 ? 1.f : -1.f;
    float a = -1.f / (s + n.z), c = n.x * n.y * a;
    t = {1.f + s * n.x * n.x * a, s * c, -s * n.x};
    b = {c, s + n.y * n.y * a, -n.y};
}

// Affine transform, row-major 3x4 (same layout as OptixInstance::transform).
struct Xf {
    float m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    HD vec3 col(int i) const { return {m[i], m[4 + i], m[8 + i]}; }
    HD vec3 pos() const { return col(3); }
    HD vec3 pt(vec3 p) const {
        return {m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7],
                m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]};
    }
    HD vec3 dir(vec3 p) const {
        return {m[0] * p.x + m[1] * p.y + m[2] * p.z, m[4] * p.x + m[5] * p.y + m[6] * p.z,
                m[8] * p.x + m[9] * p.y + m[10] * p.z};
    }
};
HD Xf xf_cols(vec3 a, vec3 b, vec3 c, vec3 p) {
    Xf r;
    r.m[0] = a.x; r.m[1] = b.x; r.m[2] = c.x; r.m[3] = p.x;
    r.m[4] = a.y; r.m[5] = b.y; r.m[6] = c.y; r.m[7] = p.y;
    r.m[8] = a.z; r.m[9] = b.z; r.m[10] = c.z; r.m[11] = p.z;
    return r;
}
HD Xf operator*(const Xf& a, const Xf& b) { return xf_cols(a.dir(b.col(0)), a.dir(b.col(1)), a.dir(b.col(2)), a.pt(b.pos())); }
HD Xf T(vec3 p) { return xf_cols({1, 0, 0}, {0, 1, 0}, {0, 0, 1}, p); }
HD Xf T(float x, float y, float z) { return T(v3(x, y, z)); }
HD Xf S(float s) { return xf_cols({s, 0, 0}, {0, s, 0}, {0, 0, s}, {0, 0, 0}); }
HD Xf S(float x, float y, float z) { return xf_cols({x, 0, 0}, {0, y, 0}, {0, 0, z}, {0, 0, 0}); }
HD Xf Rx(float deg) { float c = cosf(deg * DEG), s = sinf(deg * DEG); return xf_cols({1, 0, 0}, {0, c, s}, {0, -s, c}, {0, 0, 0}); }
HD Xf Ry(float deg) { float c = cosf(deg * DEG), s = sinf(deg * DEG); return xf_cols({c, 0, -s}, {0, 1, 0}, {s, 0, c}, {0, 0, 0}); }
HD Xf Rz(float deg) { float c = cosf(deg * DEG), s = sinf(deg * DEG); return xf_cols({c, s, 0}, {-s, c, 0}, {0, 0, 1}, {0, 0, 0}); }
HD Xf Raxis(vec3 k, float deg) {
    k = normalize(k);
    float c = cosf(deg * DEG), s = sinf(deg * DEG);
    auto rot = [&](vec3 v) { return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); };
    return xf_cols(rot({1, 0, 0}), rot({0, 1, 0}), rot({0, 0, 1}), {0, 0, 0});
}
// Frame with +Z along `z`, +Y as close to `up` as possible.
HD Xf frame(vec3 pos, vec3 z, vec3 up = {0, 0, 1}) {
    z = normalize(z);
    vec3 x = cross(up, z);
    if (length2(x) < 1e-10f) x = cross(fabsf(z.x) < 0.9f ? v3(1, 0, 0) : v3(0, 1, 0), z);
    x = normalize(x);
    return xf_cols(x, cross(z, x), z, pos);
}
HD Xf inverse(const Xf& a) {
    vec3 c0 = a.col(0), c1 = a.col(1), c2 = a.col(2);
    vec3 r0 = cross(c1, c2), r1 = cross(c2, c0), r2 = cross(c0, c1);
    float det = dot(c0, r0), id = 1.f / det;
    r0 *= id; r1 *= id; r2 *= id;
    Xf r;
    vec3 p = a.pos();
    r.m[0] = r0.x; r.m[1] = r0.y; r.m[2] = r0.z; r.m[3] = -dot(r0, p);
    r.m[4] = r1.x; r.m[5] = r1.y; r.m[6] = r1.z; r.m[7] = -dot(r1, p);
    r.m[8] = r2.x; r.m[9] = r2.y; r.m[10] = r2.z; r.m[11] = -dot(r2, p);
    return r;
}
HD Xf lerpXf(const Xf& a, const Xf& b, float t) {  // good enough for small rotations
    vec3 z = normalize(lerp(a.col(2), b.col(2), t)), y = lerp(a.col(1), b.col(1), t);
    vec3 x = normalize(cross(y, z));
    float s = lerp(length(a.col(0)), length(b.col(0)), t);
    return xf_cols(x * s, cross(z, x) * s, z * s, lerp(a.pos(), b.pos(), t));
}

// ---------------------------------------------------------------- hashing
HD uint32_t hash1(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
HD uint32_t hash2(uint32_t a, uint32_t b) { return hash1(a ^ (hash1(b) + 0x9e3779b9U + (a << 6) + (a >> 2))); }
HD uint32_t hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 0x8da6b343U ^ (uint32_t)y * 0xd8163841U ^ (uint32_t)z * 0xcb1ab31fU;
    return hash1(h);
}
HD float u01(uint32_t h) { return (h >> 8) * (1.f / 16777216.f); }
HD float hashf(uint32_t a) { return u01(hash1(a)); }
HD float hashf(uint32_t a, uint32_t b) { return u01(hash2(a, b)); }

// ---------------------------------------------------------------- noise
// Gradient noise in about [-1,1].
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
HD float gnoise(vec2 p, float seed = 0.f) { return gnoise(v3(p.x, p.y, seed + 0.37f)); }
HD float fbm(vec3 p, int oct, float gain = 0.5f, float lac = 2.03f) {
    float s = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) {
        s += a * gnoise(p); n += a; a *= gain;
        p = v3(p.y * lac + 17.3f, p.z * lac - 5.1f, p.x * lac + 9.7f);
    }
    return s / n;
}
HD float fbm(vec2 p, int oct, float seed = 0.f, float gain = 0.5f) { return fbm(v3(p.x, p.y, seed + 0.37f), oct, gain); }
HD float ridged(vec3 p, int oct, float gain = 0.5f) {
    float s = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) {
        float v = 1.f - fabsf(gnoise(p)); s += a * v * v; n += a; a *= gain;
        p = v3(p.y * 2.03f + 17.3f, p.z * 2.03f - 5.1f, p.x * 2.03f + 9.7f);
    }
    return s / n;
}
struct Worley { float f1, f2; uint32_t id; vec3 d; };
HD Worley worley(vec3 p) {
    float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z);
    int ix = (int)fx, iy = (int)fy, iz = (int)fz;
    Worley r{9.f, 9.f, 0, {0, 0, 0}};
    for (int k = -1; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        uint32_t h = hash3(ix + i, iy + j, iz + k);
        vec3 q = v3(fx + i + (h & 1023) / 1023.f, fy + j + ((h >> 10) & 1023) / 1023.f, fz + k + ((h >> 20) & 1023) / 1023.f) - p;
        float d = dot(q, q);
        if (d < r.f1) { r.f2 = r.f1; r.f1 = d; r.id = h; r.d = q; }
        else if (d < r.f2) r.f2 = d;
    }
    r.f1 = sqrtf(r.f1); r.f2 = sqrtf(r.f2);
    return r;
}
struct Worley2 { float f1, f2; uint32_t id; vec2 d; };
HD Worley2 worley2(vec2 p, uint32_t seed = 0, float jitter = 1.f) {
    float fx = floorf(p.x), fy = floorf(p.y);
    int ix = (int)fx, iy = (int)fy;
    Worley2 r{9.f, 9.f, 0, {0, 0}};
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        uint32_t h = hash3(ix + i, iy + j, (int)seed);
        vec2 q = v2(fx + i + 0.5f + ((h & 1023) / 1023.f - .5f) * jitter - p.x, fy + j + 0.5f + (((h >> 10) & 1023) / 1023.f - .5f) * jitter - p.y);
        float d = dot(q, q);
        if (d < r.f1) { r.f2 = r.f1; r.f1 = d; r.id = h; r.d = q; }
        else if (d < r.f2) r.f2 = d;
    }
    r.f1 = sqrtf(r.f1); r.f2 = sqrtf(r.f2);
    return r;
}

// Host-side deterministic RNG for scene building.
struct Rng {
    uint32_t s;
    HD explicit Rng(uint32_t seed = 1) : s(hash1(seed + 0x51ed27U)) {}
    HD uint32_t u() { s += 0x9e3779b9U; return hash1(s); }
    HD float f() { return u01(u()); }                                  // [0,1)
    HD float r(float a, float b) { return a + (b - a) * f(); }          // [a,b)
    HD int i(int n) { return (int)(u() % (uint32_t)n); }                // 0..n-1
    HD bool p(float prob) { return f() < prob; }
    HD vec3 sph() { float z = r(-1, 1), a = r(0, TAU), q = sqrtf(1 - z * z); return {q * cosf(a), q * sinf(a), z}; }
};
