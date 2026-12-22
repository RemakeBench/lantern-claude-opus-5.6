// Animation helpers: easing, keyed cameras, handheld motion, dust motes, light attachment, wrist bending.
#pragma once
#include <algorithm>
#include "../assets/modules.h"
#include "film.h"
inline float ease(float a, float b, float t) { return smootherstep(a, b, t); }
inline float pulse(float a, float b, float c, float d, float t) { return smoothstep(a, b, t) * (1 - smoothstep(c, d, t)); }
struct Key { float t; vec3 p, look; float roll = 0, fov = 53, focus = 2; };
inline Key keyAt(const std::vector<Key>& k, float t) {
    int n = (int)k.size(); if (t <= k[0].t) return k[0]; if (t >= k[n - 1].t) return k[n - 1]; int i = 0; while (i < n - 2 && t > k[i + 1].t) i++;
    float h = k[i + 1].t - k[i].t, u = (t - k[i].t) / h, u2 = u * u, u3 = u2 * u;
    auto herm = [&](auto get) { auto p0 = get(k[i]), p1 = get(k[i + 1]); auto tan = [&](int j) { if (j == 0 || j == n - 1) return (get(k[j]) - get(k[j])); return (get(k[j + 1]) - get(k[j - 1])) * (1.f / (k[j + 1].t - k[j - 1].t)); }; auto m0 = tan(i), m1 = tan(i + 1); return p0 * (2 * u3 - 3 * u2 + 1) + m0 * (h * (u3 - 2 * u2 + u)) + p1 * (-2 * u3 + 3 * u2) + m1 * (h * (u3 - u2)); };
    Key r; r.t = t; r.p = herm([](const Key& q) { return q.p; }); r.look = herm([](const Key& q) { return q.look; }); r.roll = herm([](const Key& q) { return q.roll; }); r.fov = herm([](const Key& q) { return q.fov; }); r.focus = herm([](const Key& q) { return q.focus; }); return r;
}
// Restrained handheld: slow drift plus a little breathing, amplitude in degrees / metres.
inline void setCam(Scene& sc, Key k, float T, float seed, float deg = .28f, float pos = .004f, vec3 up = {0, 0, 1}, float apert = .0006f) {
    auto n = [&](float f, float s) { return gnoise(v3(T * f, s + seed, 3.1f)) + .45f * gnoise(v3(T * f * 2.3f, s + seed + 9, 7.7f)); };
    vec3 p = k.p + v3(n(.31f, 1), n(.27f, 2), n(.36f, 3)) * pos; Xf f = frame(p, p - k.look, up); 
    f = f * Rx(deg * n(.43f, 4)) * Ry(deg * n(.37f, 5)) * Rz(k.roll + deg * .7f * n(.29f, 6)); f.m[3] = p.x; f.m[7] = p.y; f.m[11] = p.z;
    sc.cam.c2w = f; sc.cam.fovy = k.fov; sc.cam.focus = k.focus; sc.cam.aperture = apert;
}
struct Motes {   // floating dust specks: visible to the camera, cast no shadows
    std::vector<int> id; std::vector<vec3> home; uint32_t seed = 0; vec3 drift{0, 0, 0};
    void build(Scene& sc, vec3 lo, vec3 hi, int n, uint32_t sd, float rmin = .00016f, float rmax = .0006f) {
        seed = sd; int me[4]; Mat m = sc.mats[M_PAPER]; m.grime = 0; m.color = {.46f, .45f, .42f}; m.rough = .9f; int mt = sc.mat(m);
        for (int k = 0; k < 4; k++) { me[k] = sc.mesh("mote"); Pen g = sc.pen(me[k], mt); Rng r(sd + k); g.patch(7, 5, [&, k](float u, float v) { float a = u * TAU, b = (v - .5f) * PI; vec3 d = v3(cosf(b) * cosf(a), cosf(b) * sinf(a) * (k == 3 ? .3f : 1.f), sinf(b) * (k == 2 ? 2.2f : 1.f)); return d * (1.f + .5f * gnoise(d * 1.7f + v3(k * 9.f))); }, {1, 1}, true); }
        Rng r(sd * 7 + 3); for (int i = 0; i < n; i++) { vec3 p = v3(r.r(lo.x, hi.x), r.r(lo.y, hi.y), r.r(lo.z, hi.z)); float s = rmin + (rmax - rmin) * powf(r.f(), 4.f); int q = sc.add(me[r.i(4)], T(p) * Raxis(r.sph(), r.r(0, 360)) * S(s)); sc.inst[q].mask = MASK_CAMONLY; id.push_back(q); home.push_back(p); }
    }
    void beam(Scene& sc, vec3 o, vec3 d, float r, float len, int n, uint32_t sd) {   // more specks where a light shaft makes them visible
        vec3 t, b; onb(d, t, b); Rng q(sd); int me = sc.inst[id[0]].mesh; for (int i = 0; i < n; i++) { float a = q.r(0, TAU), rr = r * 1.1f * sqrtf(q.f()); vec3 p = o + d * q.r(0, len) + t * (rr * cosf(a)) + b * (rr * sinf(a)); float s = .00022f + .00036f * q.f() + .0009f * powf(q.f(), 9.f); int k = sc.add(me, T(p) * Raxis(q.sph(), q.r(0, 360)) * S(s)); sc.inst[k].mask = MASK_CAMONLY; id.push_back(k); home.push_back(p); }
    }
    void pose(Scene& sc, float t) { for (size_t i = 0; i < id.size(); i++) { vec3 h = home[i]; vec3 w = v3(gnoise(v3(h.x * 1.3f, h.y * 1.3f, h.z + t * .07f)), gnoise(v3(h.y * 1.3f + 7, h.z * 1.3f, h.x + t * .07f)), gnoise(v3(h.z * 1.3f, h.x * 1.3f + 11, h.y + t * .07f))) * .07f; vec3 p = h + w + drift * t; Xf& x = sc.inst[id[i]].xf; x.m[3] = p.x; x.m[7] = p.y; x.m[11] = p.z; sc.inst[id[i]].hidden = length(p - sc.cam.c2w.pos()) < .55f; } }   // nothing right in front of the lens
};
// Rect light over the emitting face of a lamp instance; ties the geometry to the light for MIS.
inline int attachRect(Scene& sc, int inst, vec3 dirLocal, vec3 radiance, float grow = 1.f, float vol = 0) {
    vec3 lo, hi; sc.meshes[sc.inst[inst].mesh].bounds(lo, hi); const Xf& x = sc.inst[inst].xf; vec3 c = (lo + hi) * .5f, h = (hi - lo) * .5f; int ax = fabsf(dirLocal.x) > .5f ? 0 : fabsf(dirLocal.y) > .5f ? 1 : 2; c[ax] += signf(dirLocal[ax]) * (h[ax] + .001f); int a = (ax + 1) % 3, b = (ax + 2) % 3; vec3 ua = v3(0), ub = v3(0); ua[a] = h[a] * grow; ub[b] = h[b] * grow;
    Light l; l.type = LT_RECT; l.pos = x.pt(c); l.u = x.dir(ua); l.v = x.dir(ub); l.n = normalize(x.dir(dirLocal)); l.L = radiance; l.vol = vol; sc.lights.push_back(l); sc.inst[inst].light = (int)sc.lights.size() - 1; return (int)sc.lights.size() - 1;
}
inline std::vector<int> named(const Scene& sc, const std::string& prefix) { std::vector<int> r; for (auto& k : sc.names) if (k.first.rfind(prefix, 0) == 0) r.push_back(k.second); return r; }
// An arm whose forearm can swing about the wrist while the hand stays put.
struct Arm {
    int inst = -1, mesh = -1; std::vector<vec3> P, N; vec3 fore{-1, 0, 0}; vec3 lastAxis{9, 9, 9};
    void build(Scene& sc, const ArmSpec& a, const std::string& name) { mesh = armMesh(sc, a); inst = sc.add(mesh, Xf{}, 3.f, name); fore = normalize(a.forearm); }
    void keep(Scene& sc) { P = sc.meshes[mesh].P; N = sc.meshes[mesh].N; }   // call after finalize()
    // aim: direction wrist->elbow wanted now, in the hand's local frame; wrist: position of the wrist joint in the hand's frame
    void bend(Scene& sc, vec3 aim, vec3 wrist, float limitDeg = 38.f) {
        if (P.empty()) return; aim = normalize(aim); vec3 ax = cross(fore, aim); float s = length(ax), ang = atan2f(s, dot(fore, aim)) / DEG; if (s < 1e-4f) ang = 0; ang = fminf2(ang, limitDeg); vec3 key = s > 1e-4f ? normalize(ax) * ang : v3(0); if (length(key - lastAxis) < .05f) return; lastAxis = key; Mesh& m = sc.meshes[mesh]; vec3 k = s > 1e-4f ? normalize(ax) : v3(0, 0, 1);
        parallelFor((int)(P.size() / 8192 + 1), [&](int b) { size_t e = std::min(P.size(), (size_t)(b + 1) * 8192); for (size_t i = (size_t)b * 8192; i < e; i++) { float d = dot(P[i] - wrist, fore), w = smoothstep(-.018f, .044f, d); if (w <= 0) { m.P[i] = P[i]; m.N[i] = N[i]; continue; } Xf R = Raxis(k, ang * w); m.P[i] = wrist + R.dir(P[i] - wrist); m.N[i] = R.dir(N[i]); } });
        sc.touch(mesh);
    }
};
