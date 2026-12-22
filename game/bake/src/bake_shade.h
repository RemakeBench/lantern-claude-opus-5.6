// The baker's integrator, compiled for OptiX and for the CPU test backend.
// Light sampling follows the film's src/render/shade.h; surfaces answer as Lambert with their base colour.
// Tr provides: closest(o,d,tmax,Hit&)  occluded(o,d,tmax)  uvHit(x,y,Hit&) (which triangle covers atlas point x,y)
#pragma once
#include "bake_shared.h"
#include "render/sampler.h"
struct Hit { float t; uint32_t inst, prim; float b1, b2; };
#if !defined(__CUDA_ARCH__)
inline vec4 texel(const BTex& t, float u, float v) {   // wrap, bilinear, sRGB decoded per texel
    static const struct Lut { float f[256]; Lut() { for (int i = 0; i < 256; i++) { float x = i / 255.f; f[i] = x <= .04045f ? x / 12.92f : powf((x + .055f) / 1.055f, 2.4f); } } } L;
    float x = u * t.w - .5f, y = v * t.h - .5f; int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; vec4 r{0, 0, 0, 0};
    for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { int p = ((i + a) % t.w + t.w) % t.w, q = ((j + b) % t.h + t.h) % t.h; const uint8_t* c = t.px + 4 * ((size_t)q * t.w + p); r = r + vec4{L.f[c[0]], L.f[c[1]], L.f[c[2]], c[3] / 255.f} * ((a ? fx : 1 - fx) * (b ? fy : 1 - fy)); }
    return r;
}
#else
__device__ __forceinline__ vec4 texel(const BTex& t, float u, float v) { float4 r = tex2D<float4>((cudaTextureObject_t)t.obj, u, v); return {r.x, r.y, r.z, r.w}; }
#endif
HD vec4 meshTexel(const BParams& P, const BMesh& m, uint32_t prim, float b1, float b2) { uint32_t i0 = m.I[3 * prim], i1 = m.I[3 * prim + 1], i2 = m.I[3 * prim + 2]; vec2 uv = m.UV[i0] * (1 - b1 - b2) + m.UV[i1] * b1 + m.UV[i2] * b2; return texel(P.tex[m.tex], uv.x, (m.flags & BM_FLIPY) ? 1.f - uv.y : uv.y); }
HD vec3 offsetP(vec3 p, vec3 n) { float m = maxc(vabs(p)); return p + n * (2e-4f + m * 1.2e-6f); }   // clears the 0.06 mm vertex grid of the flattened level
HD vec3 cosHemi(vec3 n, vec2 u) { float r = sqrtf(u.x), p = TAU * u.y; vec3 t, b; onb(n, t, b); return normalize(t * (r * cosf(p)) + b * (r * sinf(p)) + n * sqrtf(fmaxf2(0.f, 1.f - u.x))); }
HD float misw(float a, float b) { float a2 = a * a, b2 = b * b; return a2 / fmaxf2(a2 + b2, 1e-20f); }

// ---------------------------------------------------------------- lights
HD float lightWeight(const BLight& l, vec3 p, vec3 n) {   // rough upper estimate of the light's irradiance at p; 0 only if it cannot light a surface facing n
    vec3 d = l.pos - p; float d2 = dot(d, d), ext = l.type == BL_RECT ? length2(l.u) + length2(l.v) : l.type == BL_TUBE ? length2(l.u) + l.radius * l.radius : l.radius * l.radius;
    if (dot(d, n) < -sqrtf(ext) - 1e-4f) return 0;
    if (l.type == BL_RECT) { float c = -dot(d, l.n); if (l.flags & BF_TWOSIDED) c = fabsf(c); c = c / sqrtf(d2 + 1e-8f) + sqrtf(ext / (d2 + ext + 1e-8f)); if (c <= 0) return 0; return l.power * fminf2(c, 1.f) / (d2 + ext); }
    if (l.type == BL_SPOT) { float c = -dot(d, l.n) / sqrtf(d2 + 1e-8f); if (c < l.cosOut - .02f && d2 > 4 * ext) return 0; return l.power / (d2 + 1e-3f) * (c > l.cosIn ? 1.f : .5f); }
    if (l.type == BL_TUBE) return l.power / (d2 + length2(l.u) * .5f + 1e-4f);
    return l.power / (d2 + l.radius * l.radius);
}
struct LSample { vec3 wi; float dist; vec3 L; float pdf; };   // pdf in solid angle; <= 0 invalid
HD void tubeStrip(const BLight& l, vec3 p, vec3& side, vec3& n) { vec3 ax = normalize(l.u); side = normalize(cross(ax, l.pos - p)); n = cross(side, ax); }   // a tube is sampled as the flat strip that faces p
HD LSample sampleLight(const BLight& l, vec3 p, vec2 u) {
    LSample r; r.pdf = 0; r.L = l.L;
    if (l.type == BL_RECT) {
        vec3 d = l.pos + l.u * (2 * u.x - 1) + l.v * (2 * u.y - 1) - p; float d2 = dot(d, d); r.dist = sqrtf(d2); r.wi = d / r.dist; float c = -dot(r.wi, l.n); if (l.flags & BF_TWOSIDED) c = fabsf(c); if (c <= 1e-4f) return r;
        r.pdf = d2 / (c * 4.f * length(cross(l.u, l.v)));
    } else if (l.type == BL_SPHERE) {
        vec3 d = l.pos - p; float d2 = dot(d, d), s2 = l.radius * l.radius / d2; if (s2 >= .999f) return r;
        float omc = s2 / (1.f + sqrtf(1 - s2)), ct = 1 - u.x * omc, st = sqrtf(fmaxf2(0.f, 1 - ct * ct)), ph = TAU * u.y; vec3 w = normalize(d), t, b; onb(w, t, b);   // omc = 1 - cos of the cone, without cancellation
        r.wi = normalize(t * (st * cosf(ph)) + b * (st * sinf(ph)) + w * ct); r.dist = sqrtf(d2) - l.radius; r.pdf = 1.f / (TAU * fmaxf2(1e-9f, omc));
    } else if (l.type == BL_SPOT) {
        vec3 t, b; onb(l.n, t, b); float a = sqrtf(u.x) * l.radius, ph = TAU * u.y; vec3 d = l.pos + t * (a * cosf(ph)) + b * (a * sinf(ph)) - p; float d2 = dot(d, d); r.dist = sqrtf(d2); r.wi = d / r.dist; float c = -dot(r.wi, l.n);
        float k = smoothstep(l.cosOut, l.cosIn, c); if (k <= 0) return r;
        float rr = saturate((1 - c) / (1 - l.cosOut)); k *= .55f + .45f * expf(-rr * 6.f) + .10f * expf(-sqr((rr - .55f) * 9.f));   // the film's reflector pattern: hot core, soft ring
        r.L = l.L * (k / d2); r.pdf = 1.f;   // delta-like: L already includes 1/d^2
    } else {
        vec3 side, n; tubeStrip(l, p, side, n); vec3 d = l.pos + l.u * (2 * u.x - 1) + side * (l.radius * (2 * u.y - 1)) - p; float d2 = dot(d, d); r.wi = d / sqrtf(d2); r.dist = sqrtf(d2) - l.radius; float c = fabsf(dot(r.wi, n)); if (c < 1e-4f || r.dist <= 0) return r;
        r.pdf = d2 / (c * 4.f * length(l.u) * l.radius);
    }
    return r;
}
// Ray against a light's shape: distance (or -1) and the solid-angle pdf sampleLight has for that direction.
HD float hitLight(const BLight& l, vec3 o, vec3 d, float& pdf) {
    if (l.type == BL_SPOT) return -1; vec3 q = l.pos - o;
    if (l.type == BL_SPHERE) { float b = dot(q, d), d2 = dot(q, q), r2 = l.radius * l.radius; if (d2 <= r2 * 1.001f || b <= 0) return -1; vec3 e = q - d * b; float D = r2 - dot(e, e); if (D <= 0) return -1; float s2 = r2 / d2; pdf = 1.f / (TAU * fmaxf2(1e-9f, s2 / (1.f + sqrtf(1 - s2)))); return b - sqrtf(D); }
    vec3 n = l.n, U = l.u, V = l.v; if (l.type == BL_TUBE) { vec3 side; tubeStrip(l, o, side, n); V = side * l.radius; }
    float c = -dot(d, n); if (l.type == BL_TUBE || (l.flags & BF_TWOSIDED)) c = fabsf(c); if (c <= 1e-4f) return -1; float t = dot(q, n) / dot(d, n); if (t <= 0) return -1;
    vec3 e = d * t - q; if (fabsf(dot(e, U)) > length2(U) || fabsf(dot(e, V)) > length2(V)) return -1;
    pdf = t * t / (c * 4.f * length(U) * length(V)); if (l.type == BL_TUBE) { t -= l.radius; if (t <= 0) return -1; } return t;
}

// ---------------------------------------------------------------- surfaces
struct SurfPt { vec3 p, n, ng, alb, emit; bool front; int inst; };
HD vec3 toWorldN(const BInst& in, vec3 v) { const float* m = in.w2o.m; return normalize(v3(m[0] * v.x + m[4] * v.y + m[8] * v.z, m[1] * v.x + m[5] * v.y + m[9] * v.z, m[2] * v.x + m[6] * v.y + m[10] * v.z)); }
HD SurfPt surfaceAt(const BParams& P, const Hit& h, bool smooth) {   // smooth: move the point onto the curved surface the vertex normals suggest (Hanika 2021), against shadow-terminator facets
    SurfPt s; const BInst& in = P.inst[h.inst]; const BMesh& m = P.meshes[in.mesh]; uint32_t i0 = m.I[3 * h.prim], i1 = m.I[3 * h.prim + 1], i2 = m.I[3 * h.prim + 2]; float b0 = 1 - h.b1 - h.b2; vec3 A = m.P[i0], B = m.P[i1], C = m.P[i2], n0 = m.N[i0], n1 = m.N[i1], n2 = m.N[i2];
    vec3 pl = A * b0 + B * h.b1 + C * h.b2, nl = n0 * b0 + n1 * h.b1 + n2 * h.b2, gl = cross(B - A, C - A); if (length2(nl) < 1e-12f) nl = gl;
    s.ng = toWorldN(in, gl); s.n = toWorldN(in, nl);
    if (smooth && dot(gl, nl) > 0) { vec3 a = pl - A, b = pl - B, c = pl - C; a = a - n0 * fminf2(0.f, dot(a, n0)); b = b - n1 * fminf2(0.f, dot(b, n1)); c = c - n2 * fminf2(0.f, dot(c, n2)); pl = A * b0 + B * h.b1 + C * h.b2 + (a * b0 + b * h.b1 + c * h.b2); }
    s.p = in.o2w.pt(pl); vec3 col = m.color; if (m.tex >= 0) { vec4 t = meshTexel(P, m, h.prim, h.b1, h.b2); col = col * v3(t.x, t.y, t.z); }
    s.alb = vmin(vmax(col, v3(0)), v3(.95f)); s.emit = m.emit; s.front = true; s.inst = (int)h.inst; return s;
}
HD void faceRay(SurfPt& s, vec3 d) { s.front = dot(s.ng, d) < 0; if (!s.front) s.ng = -s.ng; if (dot(s.n, s.ng) < 0) s.n = -s.n; }

// ---------------------------------------------------------------- light arriving at a point
struct Acc { vec3 E[MAXG], D[MAXG]; float ao; bool rejected; };
// Adds T * (irradiance at p) per group. texel: excluded groups lose their direct part, and a first ray that lands on the inside of a one-sided surface
// marks the sample as buried. Every light is found both by sampling it and by the cosine ray, weighted with the power heuristic.
template <class Tr> HD void gather(const BParams& P, Tr& tr, vec3 p, vec3 n, vec3 ng, vec3 T, bool isTexel, Smp& smp, Acc& A) {
    vec3 wi0 = v3(0); A.ao = 1; A.rejected = false;
    auto add = [&](int g, vec3 c, vec3 dir, int k) { if (P.clampInd > 0 && k > 0) { float l = lum(c); if (l > P.clampInd) c = c * (P.clampInd / l); } A.E[g] += c; A.D[g] += (k == 0 ? dir : wi0) * lum(c); };
    for (int k = 0; k <= P.maxBounce; k++) {
        vec3 po = offsetP(p, ng); float W[MAXG]; vec2 ur = smp.d2(); const bool first = isTexel && k == 0; uint32_t skip = first ? P.exclude : 0u; auto off = [&](const BLight& l) { return first && ((l.flags & BF_INDIRECT) || (skip >> l.group & 1)); };   // direct light that the game draws itself
        for (int g = 0; g < P.nG; g++) {   // one shadow ray per group, so every layer converges on its own
            W[g] = 0; if (skip >> g & 1) continue; for (int i = P.gBegin[g]; i < P.gBegin[g + 1]; i++) if (!off(P.lights[i])) W[g] += lightWeight(P.lights[i], p, n); if (W[g] <= 0) continue;
            float u = fractf(ur.x + g * .61803399f) * W[g], a = 0, lw = 0; int li = -1; for (int i = P.gBegin[g]; i < P.gBegin[g + 1]; i++) { if (off(P.lights[i])) continue; float w = lightWeight(P.lights[i], p, n); if (w <= 0) continue; a += w; li = i; lw = w; if (u < a) break; }
            const BLight& l = P.lights[li]; LSample s = sampleLight(l, p, smp.d2()); if (s.pdf <= 0) continue; float c = dot(n, s.wi), pl = s.pdf * lw / W[g]; if (c <= 0 || dot(ng, s.wi) <= 0) continue;
            float w = l.type == BL_SPOT ? 1.f : misw(pl, c / PI); if (tr.occluded(po, s.wi, s.dist * .9995f - .0015f)) continue; add(g, T * s.L * (c * w / pl), s.wi, k);
        }
        for (int i = 0; i < P.nSun; i++) {
            const BLight& l = P.suns[i]; if (off(l)) continue; vec3 t, b; onb(l.n, t, b); vec2 q = smp.d2(); float ct = 1 - q.x * (1 - l.cosOut), st = sqrtf(fmaxf2(0.f, 1 - ct * ct)); vec3 wi = normalize(t * (st * cosf(TAU * q.y)) + b * (st * sinf(TAU * q.y)) + l.n * ct); float c = dot(n, wi);
            if (c > 0 && dot(ng, wi) > 0 && !tr.occluded(po, wi, 1e6f)) add(l.group, T * l.L * c, wi, k);
        }
        vec3 d = cosHemi(n, smp.d2()); float gs = dot(d, ng); if (gs <= 0) { d = normalize(d - ng * (2.f * gs - 1e-4f)); gs = dot(d, ng); if (gs <= 0) return; } float bp = fmaxf2(dot(n, d), 1e-4f) / PI; if (k == 0) wi0 = d;
        Hit h; bool hit = tr.closest(po, d, 1e7f, h); float tmax = hit ? h.t : 1e30f; bool ended = false;
        if (isTexel && k == 0) {
            A.ao = hit ? smoothstep(0.f, 1.f, sqrtf(saturate(h.t / P.aoDist))) : 1.f;
            if (hit) { const BMesh& m = P.meshes[P.inst[h.inst].mesh]; if (!(m.flags & (BM_TWOSIDED | BM_ALPHA))) { uint32_t q = 3 * h.prim; vec3 g = cross(m.P[m.I[q + 1]] - m.P[m.I[q]], m.P[m.I[q + 2]] - m.P[m.I[q]]); if (dot(toWorldN(P.inst[h.inst], g), d) > 0) { A.rejected = true; return; } } }
        }
        if (P.portals) { int best = -1; float bq = 0; for (int i = 0; i < P.nL; i++) if (P.lights[i].flags & BF_PORTAL) { float pdf, t = hitLight(P.lights[i], p, d, pdf); if (t > 0 && t * .9995f - .0015f < tmax) { tmax = t; best = i; bq = pdf; } }   // a portal closes its opening: nothing behind it is looked at
            if (best >= 0) { const BLight& l = P.lights[best]; ended = true; if (!off(l)) { float pl = lightWeight(l, p, n) / fmaxf2(W[l.group], 1e-20f); add(l.group, T * l.L * (PI * misw(bp, bq * pl)), d, k); } } }
        for (int i = 0; i < P.nL; i++) { const BLight& l = P.lights[i]; if ((l.flags & BF_PORTAL) || off(l)) continue; float pdf, t = hitLight(l, p, d, pdf); if (t <= 0 || t * .9995f - .0015f >= tmax) continue; float pl = lightWeight(l, p, n) / fmaxf2(W[l.group], 1e-20f); add(l.group, T * l.L * (PI * misw(bp, pdf * pl)), d, k); }
        if (ended) return;
        if (!hit) { for (int g = 0; g < P.nG; g++) if (!(skip >> g & 1) && maxc(P.sky[g]) > 0) add(g, T * P.sky[g] * PI, d, k); return; }
        SurfPt s = surfaceAt(P, h, false); faceRay(s, d); const BInst& in = P.inst[h.inst];
        if (in.group >= 0 && !(skip >> in.group & 1) && maxc(s.emit) > 0 && (s.front || (P.meshes[in.mesh].flags & BM_TWOSIDED))) add(in.group, T * s.emit * PI, d, k);
        T *= s.alb; if (maxc(T) <= 1e-6f) return; if (k >= 1) { float q = clampf(maxc(T) * (isTexel ? 1.f : PI), .05f, .95f); if (smp.d1() > q) return; T = T / q; }
        p = po + d * fmaxf2(h.t - 5e-4f, h.t * .5f); n = s.n; ng = s.ng;   // from the ray and a little back along it: a hit beside a corner must not end up behind the next wall
    }
}
HD Acc accZero() { Acc A; for (int g = 0; g < MAXG; g++) { A.E[g] = v3(0); A.D[g] = v3(0); } A.ao = 1; A.rejected = false; return A; }

// One sample of one atlas texel, at a random place inside the texel. Returns false when that place is not on any chart.
template <class Tr> HD bool texelSample(const BParams& P, Tr& tr, int x, int y, uint32_t s, Acc& A) {
    Smp smp; smp.seed = hash2((uint32_t)(x + 1) * 7919u, (uint32_t)(y + 1)); smp.idx = s; smp.dim = 0; vec2 j = smp.d2(); Hit h; if (!tr.uvHit(x + j.x, y + j.y, h)) return false;
    SurfPt q = surfaceAt(P, h, true); if (dot(q.n, q.ng) < 0) q.ng = -q.ng;
    { const BInst& in = P.inst[h.inst]; const BMesh& m = P.meshes[in.mesh]; vec3 c = in.o2w.pt((m.P[m.I[3 * h.prim]] + m.P[m.I[3 * h.prim + 1]] + m.P[m.I[3 * h.prim + 2]]) * (1.f / 3.f)) - q.p; float l = length(c); if (l > 0) q.p += c * fminf2(.5f, 3e-4f / l); }   // same for starting points on the rim of a wall
    gather(P, tr, q.p, q.n, q.ng, v3(1), true, smp, A); return true;
}
HD vec3 probeDir(int layout, float u, float v) {   // v = 0 is the first row
    if (layout == 0) { float ph = (u - .5f) * TAU, el = (v - .5f) * PI; return v3(cosf(el) * cosf(ph), sinf(el), cosf(el) * sinf(ph)); }   // inverse of three.js equirectUv(dir), flipY = false
    float ph = (u - .5f) * TAU, th = v * PI; return v3(sinf(th) * cosf(ph), sinf(th) * sinf(ph), cosf(th));                                 // z up, first row looks up
}
HD vec3 atlasAt(const BParams& P, float x, float y) { x -= .5f; y -= .5f; int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; vec3 r = v3(0); int N = P.atlasN; for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { int p = i + a, q = j + b; p = p < 0 ? 0 : p >= N ? N - 1 : p; q = q < 0 ? 0 : q >= N ? N - 1 : q; r += P.atlas[(size_t)q * N + p] * ((a ? fx : 1 - fx) * (b ? fy : 1 - fy)); } return r; }
// One sample of a probe or camera pixel: radiance per group, plus albedo and normal for the denoiser.
template <class Tr> HD void pixelSample(const BParams& P, Tr& tr, int x, int y, uint32_t s, Acc& A, vec3& alb, vec3& nrm) {
    Smp smp; smp.seed = hash2((uint32_t)(x + 1) * 7919u, (uint32_t)(y + 1) * 31u); smp.idx = s; smp.dim = 0; vec2 j = smp.d2(); float u = (x + j.x) / P.w, v = (y + j.y) / P.h;
    vec3 d = P.mode == MODE_PROBE ? probeDir(P.layout, u, v) : normalize(P.camZ + P.camX * (2 * u - 1) + P.camY * (1 - 2 * v)); Hit h; bool hit = false; float t0 = 0; alb = v3(0); nrm = -d;
    for (int k = 0; k < 24; k++) {   // look through the back of one-sided surfaces, as three.js does with FrontSide materials
        hit = tr.closest(P.camP + d * t0, d, 1e7f, h); if (!hit) break; const BInst& bi = P.inst[h.inst]; const BMesh& m = P.meshes[bi.mesh]; if (m.flags & (BM_TWOSIDED | BM_ALPHA)) break;
        uint32_t q = 3 * h.prim; if (dot(toWorldN(bi, cross(m.P[m.I[q + 1]] - m.P[m.I[q]], m.P[m.I[q + 2]] - m.P[m.I[q]])), d) <= 0) break; t0 += h.t + 1e-5f; hit = false;
    }
    float tmax = hit ? t0 + h.t : 1e30f;
    for (int i = 0; i < P.nL; i++) { const BLight& l = P.lights[i]; if (!(l.flags & (BF_PORTAL | BF_VISIBLE))) continue; float pdf, t = hitLight(l, P.camP, d, pdf); if (t > 0 && t < tmax) { A.E[l.group] += l.L; alb = l.L / (v3(1) + l.L); if (l.flags & BF_PORTAL) return; } }
    if (!hit) { for (int g = 0; g < P.nG; g++) A.E[g] += P.sky[g]; return; }
    SurfPt q = surfaceAt(P, h, false); faceRay(q, d); const BInst& in = P.inst[h.inst]; if (maxc(q.emit) > 0) A.E[in.group < 0 ? 0 : in.group] += q.emit; alb = vmin(q.alb + q.emit / (v3(1) + q.emit), v3(1)); nrm = q.n;
    if (P.mode == MODE_LOOK && in.lm) { const BMesh& m = P.meshes[in.mesh]; uint32_t i0 = m.I[3 * h.prim], i1 = m.I[3 * h.prim + 1], i2 = m.I[3 * h.prim + 2]; vec2 t = m.LM[i0] * (1 - h.b1 - h.b2) + m.LM[i1] * h.b1 + m.LM[i2] * h.b2; A.E[0] += q.alb * atlasAt(P, in.lx + t.x * in.ls, in.ly + t.y * in.ls) * (1.f / PI); return; }
    gather(P, tr, q.p, q.n, q.ng, q.alb * (1.f / PI), false, smp, A);
}
// One sample of the irradiance on a surface at point y that faces +X, -X, +Y, -Y, +Z or -Z.
template <class Tr> HD void cubeSample(const BParams& P, Tr& tr, int x, int y, uint32_t s, Acc& A) {
    Smp smp; smp.seed = hash2((uint32_t)(x + 1) * 7919u, (uint32_t)(y + 1) * 127u); smp.idx = s; smp.dim = 0; int a = x % 6; vec3 n = v3(0); n[a / 2] = a & 1 ? -1.f : 1.f; gather(P, tr, P.pts[y], n, n, v3(1), true, smp, A);
}
// Adds sppN samples of pixel (x, y) to the sums.
template <class Tr> HD void launchPixel(const BParams& P, Tr& tr, int x, int y) {
    const size_t k = (size_t)y * P.w + x, N = (size_t)P.w * P.h; Acc S = accZero(); float ao = 0, n = 0, r = 0; vec3 al = v3(0), nm = v3(0);
    for (int s = 0; s < P.sppN; s++) {
        Acc A = accZero(); if (P.mode == MODE_LM) { if (!texelSample(P, tr, x, y, P.spp0 + s, A)) continue; if (A.rejected) { r += 1; continue; } ao += A.ao; } else if (P.mode == MODE_CUBE) { cubeSample(P, tr, x, y, P.spp0 + s, A); if (A.rejected) { r += 1; continue; } } else { vec3 a, m; pixelSample(P, tr, x, y, P.spp0 + s, A, a, m); al += a; nm += m; }
        bool ok = true; for (int g = 0; g < P.nG; g++) ok = ok && finite3(A.E[g]) && finite3(A.D[g]); if (!ok) continue; n += 1; for (int g = 0; g < P.nG; g++) { S.E[g] += A.E[g]; S.D[g] += A.D[g]; }
    }
    if (n + r <= 0) return; for (int g = 0; g < P.nG; g++) { P.E[g * N + k] += S.E[g]; if (P.D) P.D[g * N + k] += S.D[g]; } P.cnt[k] += n; if (P.mode == MODE_CUBE) P.rej[k] += r; else if (P.mode == MODE_LM) { P.ao[k] += ao; P.rej[k] += r; } else { P.alb[k] += al; P.nrm[k] += nm; }
}
