// Helpers shared by the dock port, the mirror and the tug exterior (forward-declared in each of those files).
#include <unordered_map>
#include "assets.h"

namespace mir {
// Draw a flat assembly (modelled with the whole kit in XY, +Z out) through a warp: used to lay panels, stencils and hatches on cylinders and
// cones, and to push dents into sheet metal. Long edges are split first (conforming, so no
// cracks open up); split = 0 along x, 1 along both, 2 along y only.
void bend(const Pen& g, Mesh flat, float maxd, const std::function<vec3(vec3)>& map, int split) {
    auto far = [&](uint32_t a, uint32_t b) { vec3 d = vabs(flat.P[a] - flat.P[b]); return (split != 2 && d.x > maxd) || (split && d.y > maxd); };
    for (int it = 0; it < 9; it++) {
        std::unordered_map<uint64_t, uint32_t> mid; bool any = false; std::vector<uint32_t> I; std::vector<uint16_t> M; I.reserve(flat.I.size() * 2);
        auto half = [&](uint32_t a, uint32_t b) {
            uint64_t k = a < b ? ((uint64_t)a << 32 | b) : ((uint64_t)b << 32 | a); auto f = mid.find(k); if (f != mid.end()) return f->second;
            uint32_t v = flat.vert((flat.P[a] + flat.P[b]) * .5f, normalize(flat.N[a] + flat.N[b]), (flat.UV[a] + flat.UV[b]) * .5f, (flat.A[a] + flat.A[b]) * .5f); mid[k] = v; return v;
        };
        auto put = [&](uint32_t a, uint32_t b, uint32_t c, uint16_t m) { I.push_back(a); I.push_back(b); I.push_back(c); M.push_back(m); };
        for (size_t t = 0; t < flat.M.size(); t++) {
            uint32_t v[3] = {flat.I[3 * t], flat.I[3 * t + 1], flat.I[3 * t + 2]}; bool s[3]; int n = 0; for (int k = 0; k < 3; k++) { s[k] = far(v[k], v[(k + 1) % 3]); n += s[k]; }
            uint16_t m = flat.M[t]; if (!n) { put(v[0], v[1], v[2], m); continue; } any = true;
            if (n == 3) { uint32_t a = half(v[0], v[1]), b = half(v[1], v[2]), c = half(v[2], v[0]); put(v[0], a, c, m); put(a, v[1], b, m); put(c, b, v[2], m); put(a, b, c, m); }
            else if (n == 1) { int k = s[0] ? 0 : (s[1] ? 1 : 2); uint32_t a = v[k], b = v[(k + 1) % 3], c = v[(k + 2) % 3], h = half(a, b); put(a, h, c, m); put(h, b, c, m); }
            else { int k = !s[0] ? 0 : (!s[1] ? 1 : 2); uint32_t a = v[k], b = v[(k + 1) % 3], c = v[(k + 2) % 3], h1 = half(b, c), h2 = half(c, a); put(a, b, h1, m); put(a, h1, h2, m); put(h2, h1, c, m); }
        }
        flat.I.swap(I); flat.M.swap(M); if (!any) break;
    }
    const float e = 1e-3f; Mesh o; o.P.resize(flat.P.size()); o.N.resize(flat.P.size());
    for (size_t i = 0; i < flat.P.size(); i++) {
        vec3 p = flat.P[i], n = flat.N[i], q = map(p), a = map(p + v3(e, 0, 0)) - q, b = map(p + v3(0, e, 0)) - q, c = map(p + v3(0, 0, e)) - q;
        o.P[i] = q; o.N[i] = normalize(cross(b, c) * n.x + cross(c, a) * n.y + cross(a, b) * n.z);
    }
    o.UV = std::move(flat.UV); o.A = std::move(flat.A); o.I = std::move(flat.I); o.M = std::move(flat.M);
    if (!o.P.empty()) g.mesh(o);
}
// wrap flat (x around counter-clockwise, y along the axis +Z) on a cylinder of radius R, centred at angle a0 (degrees)
void blob(const Pen& g, float r, float stretch, int mat, uint32_t sd);
std::function<vec3(vec3)> onCyl(float R, float a0, float z0) { return [=](vec3 p) { float a = a0 * DEG + p.x / R, r = R + p.z; return v3(r * cosf(a), r * sinf(a), z0 + p.y); }; }
// wrap flat with x along the axis (sx = +1: towards +Z, -1: towards -Z) and y around, right-handed either way
std::function<vec3(vec3)> alongCyl(float R, float a0, float z0, float sx) { return [=](vec3 p) { float a = a0 * DEG - sx * p.y / R, r = R + p.z; return v3(r * cosf(a), r * sinf(a), z0 + sx * p.x); }; }

// Contact damage along X on z = 0 of the pen, in one of three characters picked by the seed: a gouge through paint and primer with two lighter skips,
// a loose drag of a few strokes of very uneven length and weight, or crumbs of paint knocked off in a row.
void scrape(const Pen& g, float len, float w, int primer, int metal, uint32_t seed) {
    Rng r(seed * 13 + 7); r.f(); int layer = 0; auto stroke = [&](float x, float y, float L, float h, float bow, int mat) { Pen q = g.mt(mat).at(0, 0, .0005f + 9e-6f * layer++); const int S = 14; uint32_t a0 = 0, b0 = 0; float ph = r.r(0, 90); for (int i = 0; i <= S; i++) { float t = (float)i / S, e = powf(fmaxf2(0.f, sinf(PI * clampf(powf(t, .7f), .015f, .985f))), .6f) * (.72f + .9f * fabsf(gnoise(v2(t * 9.f, ph)))), px = x + (t - .5f) * L, py = y + bow * (4 * t * (1 - t) - .5f) + .0022f * gnoise(v2(px * 22, ph)); uint32_t a = q.v({px, py - h * e, 0}, {0, 0, 1}, {px, py - h}, {0, 0}), b = q.v({px, py + h * e, 0}, {0, 0, 1}, {px, py + h}, {0, 0}); if (i) q.q(a0, a, b, b0); a0 = a; b0 = b; } };
    int kind = (int)(hashf(seed, 17u) * 3.f); if (kind == 0) { float L = len * r.r(.55f, .9f), bow = r.r(-.12f, .12f) * L, x = r.r(-.1f, .1f) * len, h = w * r.r(.10f, .17f); stroke(x, 0, L, h, bow, primer); stroke(x + L * .04f, 0, L * .80f, h * .52f, bow * .8f, metal); for (int k = 0; k < 2; k++) { float l = L * r.r(.10f, .26f), xx = x + r.r(-.5f, .5f) * L, yy = r.r(-1.f, 1.f) * w; stroke(xx, yy, l, h * r.r(.25f, .5f), 0, k ? metal : primer); } }
    else if (kind == 1) { int n = 5 + r.i(4); for (int k = 0; k < n; k++) { float L = len * powf(r.f(), 1.6f) * .85f + .010f; stroke(r.r(-.5f, .5f) * (len - L), (r.f() + r.f() - 1.f) * w * 1.6f, L, r.r(.0003f, .0008f) * (r.p(.25f) ? 2.6f : 1.f), r.r(-.05f, .05f) * L, r.p(.5f) ? primer : (r.p(.6f) ? metal : M_INK_GREY)); } }
    else { int n = 7 + r.i(6); for (int k = 0; k < n; k++) { float s = w * r.r(.06f, .34f) * (k ? 1.f : 1.5f); vec2 c = {r.r(-.5f, .5f) * len * .8f, (r.f() + r.f() - 1.f) * w * .9f}; Pen q = g.at(T(c.x, c.y, .0005f + 9e-6f * layer++) * Rz(r.r(-40, 40))); blob(q, s, r.r(1.f, 2.3f), primer, seed * 5 + k); if (s > w * .16f) blob(q.at(s * .05f, -s * .04f, .00002f), s * .62f, 1.5f, metal, seed * 5 + k); } }
}
// Rub marks on a ring face: thin concentric arcs of polished metal and dark transfer. Pen: ring axis = Z, marks on z = 0.
void ringRub(const Pen& g, float r0, float r1, int n, int bright, int dark, uint32_t seed) {
    Rng r(seed * 31 + 3); n = n * 3 / 2; for (int k = 0; k < n; k++) { float R = r.r(r0, r1), a = r.r(0, 360), L = r.r(4, 34) * (r.p(.2f) ? 1.8f : 1.f), h = r.r(.0003f, .0014f) * (r.p(.18f) ? 2.8f : 1.f); int S = std::max(4, (int)(L / 1.6f)); Pen q = g.mt(r.p(.68f) ? bright : dark).at(0, 0, .0005f + 3e-6f * k); uint32_t p0 = 0, p1 = 0; float dr = r.r(-.0025f, .0025f); for (int i = 0; i <= S; i++) { float t = (float)i / S, e = powf(sinf(PI * clampf(t, .02f, .98f)), .5f), A = (a + L * t) * DEG, Q = fminf2(r1, fmaxf2(r0, R + dr * t)); vec3 d = {cosf(A), sinf(A), 0}; uint32_t u = q.v(d * (Q - h * e), {0, 0, 1}, {t, 0}, {0, 0}), v = q.v(d * (Q + h * e), {0, 0, 1}, {t, 1}, {0, 0}); if (i) q.q(p0, p1, v, u); p0 = u; p1 = v; } }
}
// Exterior floodlight: yoke bracket on a foot, finned housing, reflector bowl, lens ring. Beam axis = local +X at height ~1.6 r. lens = lens material.
void floodlight(const Pen& g, float r, float tiltDeg, int lens, int body, bool withLens) {
    Pen s = g.mt(M_ALU_DARK); float h = r * 1.75f; s.at(0, 0, .006f).plate(rrect(r * 1.5f, r * 2.3f, r * .2f), .012f, .002f); for (int i = 0; i < 4; i++) boltHex(g.at((i & 1 ? 1 : -1) * r * .52f, (i & 2 ? 1 : -1) * r * .90f, .012f), r * .10f);
    s.sweep(fillet({{0, -r * 1.22f, h}, {0, -r * 1.22f, .02f}, {0, r * 1.22f, .02f}, {0, r * 1.22f, h}}, r * .25f, 6), prof({{-r * .04f, -r * .22f}, {r * .04f, -r * .22f}, {r * .04f, r * .22f}, {-r * .04f, r * .22f}}, .002f, true), false, {1, 0, 0});
    for (int k = -1; k <= 1; k += 2) { Pen q = g.at(T(0, k * r * 1.26f, h) * Rx(k > 0 ? -90 : 90)); q.mt(M_ALU_DARK).at(0, 0, -r * .04f).cyl(r * .26f, r * .10f, .002f, 24); boltHex(q.at(0, 0, r * .02f), r * .16f); }
    Pen b = g.at(T(0, 0, h) * Ry(90 - tiltDeg)); Pen c = b.mt(body);
    c.lathe({{0, -r * .95f}, {r * .55f, -r * .95f}, {r * .66f, -r * .80f}, {r * .98f, -r * .05f}, {r * 1.08f, r * .05f}, {r * 1.08f, r * .34f}, {r * .98f, r * .34f}, {r * .94f, r * .12f}}, r * .03f, 40);
    b.mt(M_CHROME).patch(36, 10, [=](float u, float v) { float a = -u * TAU, q = lerp(.16f, .94f, v) * r; return v3(q * cosf(a), q * sinf(a), -r * .55f + .67f * r * v * v); }, {1, 1}, true);
    b.mt(M_ALU_DARK).at(0, 0, -r * .5f).lathe({{r * .18f, -r * .1f}, {r * .16f, r * .16f}, {0, r * .16f}}, r * .02f, 20);
    for (int i = 0; i < 12; i++) c.at(Rz(i * 30.f) * T(r * .78f, 0, -r * .52f)).box(r * .36f, r * .035f, r * .70f, r * .012f);
    for (int i = 0; i < 6; i++) screwSocket(b.at(Rz(i * 60.f + 30) * T(r * 1.03f, 0, r * .34f)), r * .045f);
    if (withLens) b.mt(lens).lathe({{r * .96f, r * .20f}, {r * .80f, r * .245f}, {r * .4f, r * .275f}, {0, r * .285f}}, 0, 36);
    // guard bars over the lens
    for (int i = -1; i <= 1; i++) b.mt(M_STEEL_DARK).tube(fillet({{i * r * .42f, -r * .93f, r * .33f}, {i * r * .42f, -r * .85f, r * .43f}, {i * r * .42f, r * .85f, r * .43f}, {i * r * .42f, r * .93f, r * .33f}}, r * .1f, 4), r * .028f, 8);
}
// Bare metal without broad blotches: those read as smoke on wide faces. Fine grain and hairlines only.
int satin(Scene& sc, int src, vec3 c, float rough, float noise, float grime, float scratch) { Mat m = sc.mats[src]; m.color = c; m.rough = rough; m.noise = noise; m.grime = grime; m.scratch = scratch; m.tint = 0; return sc.mat(m); }
void remat(Mesh& m, int from, int to, size_t t0) { for (size_t t = t0; t < m.M.size(); t++) if (m.M[t] == from) m.M[t] = (uint16_t)to; }
// Face turned on a lathe: concentric cuts of uneven width, each with its own tone and lay. side -1: faces -Z, +1: faces +Z
void turned(const Pen& g, float r0, float z0, float r1, float z1, float side, const int* tone, int nt, uint32_t sd) {
    float r = r0; for (int j = 0; r < r1 - .0003f; j++) { float w = .0011f + .0068f * powf(hashf(sd + j, 3u), 2.4f), e = r + w > r1 - .0008f ? r1 : r + w, tl = (hashf(sd + j, 7u) - .5f) * .00016f, za = lerp(z0, z1, (r - r0) / (r1 - r0)) + side * .0003f + tl, zb = lerp(z0, z1, (e - r0) / (r1 - r0)) + side * .0003f - tl; g.mt(tone[(int)(hashf(sd + j, 11u) * nt) % nt]).latheP(side < 0 ? prof({{r, za}, {e, zb}}, 0, false) : prof({{e, zb}, {r, za}}, 0, false), 224); r = e; }
}
void nick(const Pen& g, float L, float w, int mat) { Pen q = g.mt(mat); uint32_t a = q.v({-L * .5f, 0, 0}, {0, 0, 1}, {0, 0}, {0, 0}), b = q.v({-L * .1f, -w * .5f, 0}, {0, 0, 1}, {0, 0}, {0, 0}), c = q.v({L * .5f, 0, 0}, {0, 0, 1}, {0, 0}, {0, 0}), d = q.v({-L * .1f, w * .5f, 0}, {0, 0, 1}, {0, 0}, {0, 0}); q.q(a, b, c, d); }

// Irregular patch (lost paint, grease): closed outline with noise, stretched along X
void blob(const Pen& g, float r, float stretch, int mat, uint32_t sd) { Poly p; const int n = 34; for (int i = 0; i < n; i++) { float a = TAU * i / n, c = cosf(a), s = sinf(a), k = 1.f + .42f * gnoise(v3(c * 1.1f, s * 1.1f, sd * 2.7f)) + .24f * gnoise(v3(c * 3.4f, s * 3.4f, sd * 1.3f)) + .11f * gnoise(v3(c * 9.f, s * 9.f, sd * .7f)); p.push_back({c * r * k * stretch, s * r * k}); } g.mt(mat).face(p); }
// Soft polar deposit (soot, dust, sun fading): small cells in graded tones; where the deposit thins out the cells shrink like a halftone, so there is no edge
void deposit(const Pen& g, float r0, float r1, int na, int nr, const int* ramp, int n, uint32_t sd, const std::function<vec2(float a, float r)>& f) {
    Rng R(sd * 7 + 3); for (int j = 0; j < nr; j++) for (int i = 0; i < na; i++) { float a = TAU * (i + .5f * (j & 1)) / na, r = lerp(r0, r1, (j + .5f) / nr); vec2 tc = f(a, r); float jt = R.f(), js = R.f(), j2 = R.f(); if (tc.y <= .02f) continue; float full = tc.y > .985f ? 1.03f : sqrtf(tc.y) * (.75f + .35f * js), da = PI / na * full, dr = .5f * (r1 - r0) / nr * full; int k = std::clamp((int)(tc.x * (n - 1) + (jt - .5f) * 2.4f + .5f), 0, n - 1); Pen q = g.mt(ramp[k]); if (full < 1) { a += (j2 - .5f) * TAU / na * (1 - full); r += (js - .5f) * (r1 - r0) / nr * (1 - full); }
        auto V = [&](float A, float r_) { return q.v({r_ * cosf(A), r_ * sinf(A), 0}, {0, 0, 1}, {0, 0}, {0, 0}); }; if (full > 1) { uint32_t v0 = V(a - da, r - dr), v1 = V(a - da, r + dr), v2 = V(a + da, r + dr), v3 = V(a + da, r - dr); q.q(v0, v1, v2, v3); } else { uint32_t v0 = V(a - da, r), v1 = V(a, r + dr), v2 = V(a + da, r), v3 = V(a, r - dr); q.q(v0, v1, v2, v3); } }
}
}  // namespace mir
