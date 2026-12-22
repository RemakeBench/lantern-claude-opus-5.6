// The path integrator. Compiled for the GPU (inside an OptiX raygen program) and for the CPU preview backend.
// Tr must provide:  bool closest(o,d,tmax,mask,Hit&)   bool probe(same, short incoherent helper ray)   bool occluded(o,d,tmax)
#pragma once
#include "earth.h"
#include "material.h"
#include "sampler.h"

struct Hit { float t; uint32_t inst, prim; float b1, b2; };

HD vec3 octDecode(uint32_t p) {
    float x = (float)(p & 0xffff) / 32767.5f - 1.f, y = (float)(p >> 16) / 32767.5f - 1.f, z = 1.f - fabsf(x) - fabsf(y);
    if (z < 0) { float ox = x; x = (1.f - fabsf(y)) * signf(ox); y = (1.f - fabsf(ox)) * signf(y); }
    return normalize(v3(x, y, z));
}
HD uint32_t octEncode(vec3 n) {
    float s = 1.f / (fabsf(n.x) + fabsf(n.y) + fabsf(n.z)); float x = n.x * s, y = n.y * s;
    if (n.z < 0) { float ox = x; x = (1.f - fabsf(y)) * signf(ox); y = (1.f - fabsf(ox)) * signf(y); }
    return (uint32_t)(clampf((x + 1) * 32767.5f + .5f, 0, 65535)) | (uint32_t)(clampf((y + 1) * 32767.5f + .5f, 0, 65535)) << 16;
}
HD vec3 offsetP(vec3 p, vec3 n) { float m = maxc(vabs(p)); return p + n * (4e-5f + m * 1.2e-6f); }

// ------------------------------------------------------------ lights
HD float lightWeight(const Light& l, vec3 p) {
    vec3 d = l.pos - p; float d2 = dot(d, d);
    if (l.type == LT_RECT || l.type == LT_DISK) {
        float ext = l.type == LT_RECT ? length2(l.u) + length2(l.v) : l.radius * l.radius;
        float c = -dot(d, l.n); if (l.flags & LF_TWOSIDED) c = fabsf(c);
        c = c / sqrtf(d2 + 1e-8f); c = c + sqrtf(ext / (d2 + ext + 1e-8f)); if (c <= 0) return 0;
        return l.power * fminf2(c, 1.f) / (d2 + ext);
    }
    if (l.type == LT_SPOT) { float c = -dot(d, l.n) / sqrtf(d2 + 1e-8f); if (c < l.cosOut - .02f) return 0; return l.power / (d2 + 1e-3f) * (c > l.cosIn ? 1.f : .5f); }
    if (l.type == LT_TUBE) return l.power / (d2 + length2(l.u) * .5f + 1e-4f);
    return l.power / (d2 + l.radius * l.radius);
}
struct LSample { vec3 wi; float dist; vec3 L; float pdf; };   // pdf in solid angle; pdf<=0 invalid
HD LSample sampleLight(const Light& l, vec3 p, vec2 u, const EarthP& E) {
    LSample r; r.pdf = 0; r.L = l.L;
    if (l.type == LT_RECT || l.type == LT_DISK) {
        vec3 q;  float area;
        if (l.type == LT_RECT) { q = l.pos + l.u * (2 * u.x - 1) + l.v * (2 * u.y - 1); area = 4.f * length(cross(l.u, l.v)); }
        else { float a = sqrtf(u.x) * l.radius, t = TAU * u.y; q = l.pos + l.u * (a * cosf(t)) + l.v * (a * sinf(t)); area = PI * l.radius * l.radius; }
        vec3 d = q - p; float d2 = dot(d, d); r.dist = sqrtf(d2); r.wi = d / r.dist; float c = -dot(r.wi, l.n);
        if (l.flags & LF_TWOSIDED) c = fabsf(c);
        if (c <= 1e-4f) return r;
        r.pdf = d2 / (c * area); if (l.flags & LF_PORTAL) r.L = l.L * skyLow(E, r.wi);
    } else if (l.type == LT_SPHERE) {
        vec3 d = l.pos - p; float d2 = dot(d, d), s2 = l.radius * l.radius / d2; if (s2 >= .999f) return r;
        float cm = sqrtf(1 - s2), ct = 1 - u.x * (1 - cm), st = sqrtf(fmaxf2(0.f, 1 - ct * ct)), ph = TAU * u.y; vec3 w = normalize(d), t, b; onb(w, t, b);
        r.wi = normalize(t * (st * cosf(ph)) + b * (st * sinf(ph)) + w * ct); r.dist = sqrtf(d2) - l.radius; r.pdf = 1.f / (TAU * fmaxf2(1e-7f, 1 - cm));
    } else if (l.type == LT_SPOT) {
        vec3 t, b; onb(l.n, t, b); float a = sqrtf(u.x) * l.radius, ph = TAU * u.y; vec3 q = l.pos + t * (a * cosf(ph)) + b * (a * sinf(ph));
        vec3 d = q - p; float d2 = dot(d, d); r.dist = sqrtf(d2); r.wi = d / r.dist; float c = -dot(r.wi, l.n);
        float k = smoothstep(l.cosOut, l.cosIn, c); if (k <= 0) return r;
        // reflector pattern: hot core, soft ring
        float rr = saturate((1 - c) / (1 - l.cosOut)); k *= .55f + .45f * expf(-rr * 6.f) + .10f * expf(-sqr((rr - .55f) * 9.f));
        r.L = l.L * (k / d2); r.pdf = 1.f;   // delta-like in solid angle: L already includes 1/d^2
    } else {  // tube: strip facing p
        vec3 q0 = l.pos + l.u * (2 * u.x - 1), ax = normalize(l.u), d0 = q0 - p; vec3 side = normalize(cross(ax, d0)); vec3 q = q0 + side * (l.radius * (2 * u.y - 1));
        vec3 d = q - p; float d2 = dot(d, d); r.dist = sqrtf(d2) - l.radius; r.wi = d / sqrtf(d2); float c = sqrtf(fmaxf2(0.f, 1 - sqr(dot(r.wi, ax)))); if (c < 1e-3f || r.dist <= 0) return r;
        r.pdf = d2 / (c * 4.f * length(l.u) * l.radius);
    }
    return r;
}
HD float lightPdfHit(const Light& l, vec3 p, vec3 wi, float dist) {   // solid-angle pdf of having sampled the point hit
    if (l.type == LT_RECT) { float c = fabsf(dot(wi, l.n)); return dist * dist / fmaxf2(1e-6f, c * 4.f * length(cross(l.u, l.v))); }
    if (l.type == LT_DISK) { float c = fabsf(dot(wi, l.n)); return dist * dist / fmaxf2(1e-6f, c * PI * l.radius * l.radius); }
    if (l.type == LT_SPHERE) { float s2 = l.radius * l.radius / length2(l.pos - p); if (s2 >= .999f) return 0; return 1.f / (TAU * fmaxf2(1e-7f, 1 - sqrtf(1 - s2))); }
    if (l.type == LT_TUBE) { float c = sqrtf(fmaxf2(1e-6f, 1 - sqr(dot(wi, normalize(l.u))))); return dist * dist / fmaxf2(1e-6f, c * 4.f * length(l.u) * l.radius); }
    return 0;
}
HD int pickLight(const Params& P, vec3 p, float u, float& prob, float& W) {
    W = 0; for (int i = 0; i < P.nLights; i++) W += lightWeight(P.lights[i], p);
    if (W <= 0) return -1;
    float t = u * W, a = 0; int last = -1; float lw = 0;
    for (int i = 0; i < P.nLights; i++) { float w = lightWeight(P.lights[i], p); if (w <= 0) continue; a += w; last = i; lw = w; if (t < a) break; }
    prob = lw / W; return last;
}
HD float misw(float a, float b) { float a2 = a * a, b2 = b * b; return a2 / fmaxf2(a2 + b2, 1e-20f); }

// ------------------------------------------------------------ dust: single scattering along a camera segment
HD float dustDensity(const Medium& M, vec3 p) {
    vec3 q = (p + M.drift) * M.freq; vec3 w = v3(gnoise(q * .7f), gnoise(q * .7f + v3(5.f)), gnoise(q * .7f + v3(11.f))) * .9f; float n = fbm(q + w, 4, .58f); float d = saturate(.34f + 1.55f * n); return M.sigma * lerp(1.f, d * d * 2.6f + .06f, M.hetero);
}
// Sunlight that has come through a dirty pane: blotches, wiped streaks and a soft rim, constant along the beam.
HD float sunGobo(const Params& P, vec3 p) {
    if (P.sunGobo <= 0) return 1.f; vec3 t, b; onb(P.sunDir, t, b); vec2 q = v2(dot(p, t), dot(p, b));
    float n = fbm(q * 7.f, 4, 3.f), s = fbm(v3(q.x * 46.f + q.y * 9.f, q.y * 5.f - q.x * 2.f, 8.f), 3), f = gnoise(q * 95.f, 5.f);
    float g = saturate(.50f + .75f * n + 1.75f * s + .35f * f); return lerp(1.f, g * g * 1.45f + .03f, P.sunGobo);
}
// A shaft of dusty sunlight: hottest along the axis and near the pane, fading with depth, warm where it is dense.
HD vec3 beamShape(const Params& P, vec3 p) {
    if (P.beamK <= 0) return v3(1.f); float s = (P.beamO.y - p.y) / fmaxf2(P.sunDir.y, .05f); vec3 q = p + P.sunDir * s; float dx = q.x - P.beamO.x, wn = floorf(dx / P.beamStep + .5f); dx -= P.beamStep * wn; float dz = q.z - P.beamO.z;
    float r = sqrtf(dx * dx + dz * dz) / P.beamR, core = 1.f - smoothstep(.45f, 1.05f, r), fall = expf(-P.beamK * fmaxf2(s, 0.f)); float g = (.02f + 1.15f * core) * (.62f + .75f * fall) * (wn == 1.f ? .30f : 1.f);   /* the middle pane is frosted over */ return v3(1.f, .985f, .95f) * g;
}
HD float paneT(const Params& P, vec3 p) { if (P.beamK <= 0) return 1.f; float s = (P.beamO.y - p.y) / fmaxf2(P.sunDir.y, .05f); return s > 0 && floorf((p.x + P.sunDir.x * s - P.beamO.x) / P.beamStep + .5f) == 1.f ? .30f : 1.f; }
template <class Tr> HD vec3 dust(const Params& P, Tr& tr, vec3 o, vec3 d, float tmax, Smp& smp) {
    const Medium& M = P.med; vec3 L = v3(0);
    // clip to the dusty box
    float t0 = 0, t1 = fminf2(tmax, M.maxDist);
    for (int k = 0; k < 3; k++) { float inv = 1.f / (fabsf(d[k]) < 1e-7f ? 1e-7f : d[k]); float a = (M.lo[k] - o[k]) * inv, b = (M.hi[k] - o[k]) * inv; if (a > b) { float t = a; a = b; b = t; } t0 = fmaxf2(t0, a); t1 = fminf2(t1, b); }
    if (t1 <= t0) return L;
    if (maxc(M.air) > 0) { float tau = 0; for (int i = 0; i < 3; i++) tau += dustDensity(M, o + d * lerp(t0, t1, (i + .5f) / 3.f)); L += M.air * (1.f - expf(-tau / 3.f * (t1 - t0))); }
    vec2 u = smp.d2();
    if (P.sunVol > 0 && maxc(P.sunL) > 0) {
        float t = lerp(t0, t1, u.x); vec3 p = o + d * t; vec3 tt, bb; onb(P.sunDir, tt, bb); vec2 q = smp.d2(); float r = sqrtf(q.x) * .020f; vec3 wi = normalize(P.sunDir + tt * (r * cosf(TAU * q.y)) + bb * (r * sinf(TAU * q.y)));
        if (!tr.occluded(p, wi, 1e6f)) L += P.sunL * beamShape(P, p) * (smoothstep(.5f, 1.5f, t) * sunGobo(P, p) * P.sunVol * dustDensity(M, p) * hg(dot(d, wi), M.g) * (t1 - t0));
    }
    // one lamp, equi-angular along the ray
    float W = 0; for (int i = 0; i < P.nLights; i++) W += P.lights[i].vol; 
    if (W > 0) {
        float x = u.y * W; int li = 0; for (; li < P.nLights - 1; li++) { x -= P.lights[li].vol; if (x < 0) break; }
        const Light& l = P.lights[li]; float pl = l.vol / W;
        float del = dot(l.pos - o, d); float D = fmaxf2(length(o + d * del - l.pos), .02f), ta = atanf((t0 - del) / D), tb = atanf((t1 - del) / D);
        vec2 q = smp.d2(); float s = D * tanf(lerp(ta, tb, q.x)); float t = del + s; float pdf = D / ((tb - ta) * (D * D + s * s));
        if (t > t0 && t < t1 && pl > 0) {
            vec3 p = o + d * t; LSample ls = sampleLight(l, p, smp.d2(), P.earth);
            if (ls.pdf > 0 && !tr.occluded(p, ls.wi, ls.dist * .999f - .002f)) L += ls.L * (dustDensity(M, p) * smoothstep(.15f, .85f, ls.dist) * hg(dot(d, ls.wi), M.g) / (ls.pdf * pdf * pl));   // the first metre is kept clear, as a lens hood would
        }
    }
    return L;
}

// ------------------------------------------------------------ one camera sample
// Gas and spray: emission density of a jet leaving the origin along +Z (object space, metres).
HD float jetDensity(const Mat& m, vec3 q, float tint, float seed) {
    if (q.z < -.02f) return 0; const float r0 = m.pat.x, a = m.pat.y, tc = m.pat.z; float r = sqrtf(q.x * q.x + q.y * q.y), z = fmaxf2(q.z, 0.f);
    if (m.pat.w < .5f) {   // vacuum plume: hot throat, core that thins out within a few nozzle widths, very wide faint lobe, slight filaments
        float s = z + r0 / tc, k = r / s, th = expf(-z / (1.55f * a)) / sqr(1.f + z / a); float ang = gnoise(v3(q.x / s * 9.f, q.y / s * 9.f, seed + tint * .35f)), roll = gnoise(v3(q.x * m.bumpScale, q.y * m.bumpScale, q.z * m.bumpScale - tint * 2.2f + seed));
        float sk = fmaxf2(0.f, 1.f - 2.1f * fabsf(gnoise(v3(q.x / s * 15.f, q.y / s * 15.f, seed * 3.f + tint * .5f)))), streak = sk * sk * 2.2f; float core = (.26f * expf(-sqr(k / tc)) * (.15f + 1.7f * streak) + 3.2f * expf(-sqr(k / (tc * .20f))) * expf(-z / (1.5f * a))) * th * fmaxf2(.25f, 1.f + m.wear * (.4f * ang + .6f * roll)), lobe = .026f * (.12f + 1.9f * streak) * expf(-sqr(k / (tc * 2.4f))) * expf(-z / (1.9f * a)) / (1.f + z / a) * (1.f + m.wear * .9f * roll), hot = 7.f * expf(-sqr(r / (r0 * 1.1f)) - z / (r0 * 2.0f)); core *= 1.f + .55f * expf(-z / (1.2f * a)) * cosf(z / a * 9.5f) * expf(-sqr(k / (tc * .55f)));   /* faint shock cells near the lip */
        return fmaxf2(0.f, core + lobe + hot) * (1.f - smoothstep(3.6f * a, 7.4f * a, z)) * (1.f - smoothstep(2.0f * a, 5.6f * a, r));
    }
    // mist: a tight jet that breaks up, slows down and rolls into a drifting cloud
    float R = r0 + tc * powf(z, .92f), k = r / R; if (k > 2.6f) return 0; vec3 w = q * m.bumpScale + v3(seed, 0, -tint * 1.6f); float t1 = fbm(w + v3(gnoise(w * .6f), gnoise(w * .6f + v3(7.f)), 0) * 1.1f, 4, .58f); float grow = smoothstep(.04f, .42f, z);
    float body = expf(-sqr(k * lerp(1.f, .80f + .75f * t1, grow))) * expf(-z / (1.35f * a)) / (1.f + .5f * z / a) * lerp(1.f, sqr(saturate(.32f + 2.1f * t1)) * 2.3f, grow * m.wear), jet = (7.5f + 14.f * expf(-z / .035f)) * expf(-sqr(r / (r0 * 1.2f + z * tc * .30f))) * expf(-z / (a * .55f)) * (.8f + .5f * gnoise(v3(q.x / (z + .02f) * 14.f, q.y / (z + .02f) * 14.f, z * 9.f - tint * 7.f)));
    return fmaxf2(0.f, body + jet) * (1.f - smoothstep(a * 1.9f, a * 3.0f, z));
}
struct SampleOut { vec3 L, alb, nrm; };
template <class Tr> HD SampleOut tracePath(const Params& P, Tr& tr, int x, int y, uint32_t s) {
    Smp smp; smp.seed = hash2((uint32_t)(x + 1) * 7919u, (uint32_t)(y + 1)); smp.idx = s; smp.dim = 0;
    SampleOut out; out.L = v3(0); out.alb = v3(0); out.nrm = v3(0);
    float goldK = 0; vec3 goldBase = v3(0);
    // camera
    vec2 j = smp.d2(), lens = smp.d2(); float tm = smp.d1();
    float fx = tanf(P.cam0.fovy * .5f * DEG), asp = (float)P.w / P.h;
    // Gaussian-ish pixel filter by warping
    auto tent = [](float u) { return u < .5f ? sqrtf(2 * u) - 1.f : 1.f - sqrtf(2 - 2 * u); };
    float px = ((x + .5f + tent(j.x) * .85f) / P.w * 2 - 1) * asp * fx, py = (1 - (y + .5f + tent(j.y) * .85f) / P.h * 2) * fx;
    Xf cam = lerpXf(P.cam0.c2w, P.cam1.c2w, tm);
    vec3 dl = v3(px, py, -1); vec3 ol = v3(0);
    if (P.cam0.aperture > 0) { float r = sqrtf(lens.x) * P.cam0.aperture, a = TAU * lens.y; ol = v3(r * cosf(a), r * sinf(a), 0); dl = dl * lerp(P.cam0.focus, P.cam1.focus, tm) - ol; }
    vec3 o = cam.pt(ol), d = normalize(cam.dir(dl));
    float pixAng = 2 * fx / P.h;
    vec3 T = v3(1); vec3 aovT = v3(1); float dist = 0; bool specChain = true, aovDone = false; float bpdf = 0, W = 0; vec3 prevP = o; float pathRough = 0;
    int glassEv = 0, passes = 0, glow = 0; uint32_t jets[5]; int jetMat[5], nj = 0; bool dusty = P.med.sigma > 0;
    for (int depth = 0; depth <= P.maxDepth;) {
        Hit h; int mask = specChain ? (MASK_SOLID | MASK_GLASS | MASK_DECAL | MASK_LIQUID | MASK_CAMONLY) : MASK_SOLID;
        bool hit = tr.closest(o, d, 1e7f, mask, h);
        for (int k = 0; k < nj; k++) {   // march the piece of the ray inside each luminous volume
            const InstGPU& ji = P.inst[jets[k]]; const Mat& jm = P.mats[jetMat[k]]; float len = hit ? h.t : 30.f; vec3 jo = ji.w2o.pt(o), jd = ji.w2o.dir(d); const int N = 28; float xi = smp.d1(), sum = 0; for (int i = 0; i < N; i++) sum += jetDensity(jm, jo + jd * (len * (i + xi) / N), ji.tint, ji.seed); out.L += T * jm.emit * (sum * len / N * ji.emit);
        }
        if (dusty && specChain && dist < P.med.maxDist && passes < 6) out.L += T * dust(P, tr, o, d, hit ? h.t : 1e6f, smp);
        if (!hit) {
            vec3 sky;
            if (specChain) { sky = skyFull(P.earth, o, d, smp.d1(), false); }
            else sky = P.earth.on ? skyLow(P.earth, d) : v3(0);
            // sun disc
            if (maxc(P.sunL) > 0) { float c = dot(d, P.sunDir); if (c > P.sunCos) { float ps = 1.f / (TAU * (1 - P.sunCos)); float w = depth == 0 || bpdf <= 0 ? 1.f : misw(bpdf, ps); vec3 Ls = P.sunL * ps * w * skySunT(P.earth, d); if (depth > 0) Ls = vmin(Ls, v3(pathRough > 0 ? fminf2(P.clampIndirect * 30.f, 120.f) : 480.f));   /* a mirrored sun glints, but never outshines the sun itself */ sky += Ls; } }
            vec3 c = T * sky; if (depth > 0 && !specChain) { float l = lum(c); if (l > P.clampIndirect) c = c * (P.clampIndirect / l); }
            out.L += c;
            if (!aovDone) { vec3 a = sky * P.earth.expo; out.alb += aovT * (a / (v3(1.f) + a)); out.nrm += -d; aovDone = true; }
            break;
        }
        dist += h.t;
        const InstGPU& in = P.inst[h.inst]; const MeshGPU& me = P.meshes[in.mesh];
        uint32_t i0 = me.I[3 * h.prim], i1 = me.I[3 * h.prim + 1], i2 = me.I[3 * h.prim + 2]; float b0 = 1 - h.b1 - h.b2;
        const Mat& m = P.mats[in.matOverride >= 0 ? in.matOverride : me.M[h.prim]];
        vec3 p0 = me.P[i0], e1 = me.P[i1] - p0, e2 = me.P[i2] - p0; VAttr a0 = me.V[i0], a1 = me.V[i1], a2 = me.V[i2];
        vec3 pl = p0 + e1 * h.b1 + e2 * h.b2; vec3 ngl = cross(e1, e2);
        vec3 nl = normalize(octDecode(a0.n) * b0 + octDecode(a1.n) * h.b1 + octDecode(a2.n) * h.b2);
        auto toW = [&](vec3 v) { return normalize(v3(in.w2o.m[0] * v.x + in.w2o.m[4] * v.y + in.w2o.m[8] * v.z, in.w2o.m[1] * v.x + in.w2o.m[5] * v.y + in.w2o.m[9] * v.z, in.w2o.m[2] * v.x + in.w2o.m[6] * v.y + in.w2o.m[10] * v.z)); };
        vec3 p = in.o2w.pt(pl), ng = toW(ngl), n = toW(nl); bool front = dot(ng, d) < 0;
        if (m.kind == MK_LIQUID) {
            // refracting solid
            float eta = front ? 1.f / m.ior : m.ior; vec3 nn = front ? n : -n; float c = clampf(-dot(d, nn), 0.f, 1.f), F = fresnelDiel(c, eta);
            if (smp.d1() < F) { d = normalize(reflect(d, nn)); o = offsetP(p, front ? ng : -ng); }
            else { float s2 = eta * eta * (1 - c * c); d = normalize(d * eta + nn * (eta * c - sqrtf(fmaxf2(0.f, 1 - s2)))); o = offsetP(p, front ? -ng : ng); }
            T *= m.color; if (++passes > 14) break; if (passes > 1) aovT *= v3(.97f); specChain = true; bpdf = 0; continue;
        }
        if (!front) ng = -ng;
        if (dot(n, ng) < 0) n = -n;
        if (dot(n, d) > -.02f) n = normalize(n - d * (dot(n, d) + .02f + 1e-3f));
        Ctx c; c.pl = pl * in.scale; c.nl = normalize(ngl); c.uv = v2(a0.u, a0.v) * b0 + v2(a1.u, a1.v) * h.b1 + v2(a2.u, a2.v) * h.b2;
        auto at = [&](int sh) { return (((a0.a >> sh) & 0xffff) * b0 + ((a1.a >> sh) & 0xffff) * h.b1 + ((a2.a >> sh) & 0xffff) * h.b2) * (1.f / 65535.f); };
        c.edge = at(0); c.mask = at(16); c.n = n; c.seed = in.seed; c.tint = in.tint; c.emit = in.emit; c.occ = 0; c.foot = dist * pixAng / fmaxf2(.15f, -dot(d, n)); c.cam = specChain; c.front = front;
        if (m.kind == MK_JET) {
            if (front) { if (nj < 5) { jets[nj] = h.inst; jetMat[nj] = in.matOverride >= 0 ? in.matOverride : (int)me.M[h.prim]; nj++; } }
            else for (int k = 0; k < nj; k++) if (jets[k] == h.inst) { jets[k] = jets[nj - 1]; jetMat[k] = jetMat[nj - 1]; nj--; break; }
            o = offsetP(p, -ng); if (++glow > 40) break; continue;
        }
        if (m.kind == MK_GLOW) {   // luminous gas: a shell seen face-on is thicker than at its silhouette
            float k = fabsf(dot(normalize(toW(nl)), d)), v = c.uv.y; float an = c.uv.x * TAU; float st = .80f + (.55f + m.wear) * gnoise(v3(cosf(an) * 2.6f, sinf(an) * 2.6f, v * 2.2f - in.tint + in.seed)) + (.30f + m.wear * .8f) * gnoise(v3(cosf(an) * 7.f, sinf(an) * 7.f, v * 5.f - in.tint * 2.f + in.seed));
            out.L += T * m.emit * (in.emit * k * k * fmaxf2(0.f, st) * smoothstep(0.f, m.rough, v) * expf(-v * m.aux) * sqr(1.f - v));
            o = offsetP(p, -ng); if (++glow > 40) break; continue;
        }
        if (m.kind == MK_GLASS) {
            // thin pane: reflect, scatter in the dirt film, or go straight through
            float cs = fabsf(dot(d, n)), F = schlick1(.04f, cs) ; F = .20f * 2 * F / (1 + F);   // both faces, anti-reflection coated
            vec3 q = c.pl; vec2 pp = planar(q, c.nl); float dirt = 0;
            if (P.clay == 0) { float nz = fbm(q * 5.f, 4); dirt = m.grime * saturate(.20f + .55f * nz) + m.grime * .9f * c.edge; dirt += m.scratch * .5f * scratches(pp, .06f, .0002f, 5u, .6f);
              // fingerprints: oval clusters of ridges
              Worley2 w = worley2(pp * 9.f, 77u); if (u01(hash1(w.id)) < .20f) { vec2 e = v2(w.d.x * 1.5f, w.d.y) * (1.f / 9.f); float r = length(e); if (r < .012f) dirt += m.grime * .55f * (1 - smoothstep(.007f, .012f, r)) * (.5f + .5f * sinf(r * 9000.f + 4 * gnoise(q * 160.f))); } }
            float ur = smp.d1(); glassEv++; if (++passes > 14) break;
            if (ur < F) { d = reflect(d, n); o = offsetP(p, ng); T *= v3(1.f); aovT *= v3(1.f); continue; }
            ur = (ur - F) / (1 - F);
            if (ur < dirt * .55f) { // diffuse dust film lit from either side
                Surf s; s.n = n; s.alb = v3(.30f, .28f, .25f); s.f0 = v3(.02f); s.a = .5f; s.coat = 0; s.coatA = .01f; s.trans = v3(.30f, .28f, .25f); s.sheen = v3(0); s.emit = v3(0); s.opacity = 1; s.aov = s.alb;
                vec3 add = v3(0); vec3 op = offsetP(p, ng), om = offsetP(p, -ng);
                if (maxc(P.sunL) > 0) { float sd = dot(P.sunDir, n); float pdf; vec3 f = bsdfEval(s, -d, P.sunDir, pdf); if (!tr.occluded(sd > 0 ? op : om, P.sunDir, 1e6f)) add += f * P.sunL * (P.beamK > 0 ? .7f : 1.f); }
                float pr, WW; int li = pickLight(P, p, smp.d1(), pr, WW); if (li >= 0) { LSample ls = sampleLight(P.lights[li], p, smp.d2(), P.earth); if (ls.pdf > 0) { float pdf; vec3 f = bsdfEval(s, -d, ls.wi, pdf); if (!tr.occluded(dot(ls.wi, n) > 0 ? op : om, ls.wi, ls.dist * .999f - .002f)) add += f * ls.L / (ls.pdf * pr); } }
                out.L += T * add; if (!aovDone) { out.alb += aovT * s.alb; out.nrm += n; aovDone = true; } break;
            }
            T *= m.color; o = offsetP(p, -ng); aovT *= m.color; continue;
        }
        // tangent frame
        if (c.cam && uvPattern(m.pattern)) {
            float du1 = a1.u - a0.u, dv1 = a1.v - a0.v, du2 = a2.u - a0.u, dv2 = a2.v - a0.v, det = du1 * dv2 - du2 * dv1;
            if (fabsf(det) > 1e-14f) { vec3 tu = (e1 * dv2 - e2 * dv1) * (1.f / det); c.tl = normalize(tu - c.nl * dot(tu, c.nl)); c.bl = cross(c.nl, c.tl); vec3 tv = (e2 * du1 - e1 * du2) * (1.f / det); if (dot(tv, c.bl) < 0) c.bl = -c.bl; }
            else onb(c.nl, c.tl, c.bl);
        } else onb(c.nl, c.tl, c.bl);
        c.tw = normalize(in.o2w.dir(c.tl)); c.bw = normalize(in.o2w.dir(c.bl));
        if (c.cam && passes < 8 && m.grime > 0) {  // short occlusion ray for cavity dirt
            float R = .055f / fmaxf2(.05f, m.noise); vec3 w = cosHemi(n, smp.d2()); Hit ah; if (tr.probe(offsetP(p, ng), w, R, MASK_SOLID, ah)) c.occ = sqrtf(fmaxf2(0.f, 1.f - ah.t / R));
        }
        Surf s = evalMaterial(m, c, P.tex, P.clay != 0);
        if (P.wetR > 0 && m.kind == MK_LEAF && !P.clay) {   // a film of water on every leaf the spray reaches, patchy at its rim
            vec3 wq = p - P.wetO; float al = dot(wq, P.wetD), rd = length(wq - P.wetD * al); float wt = smoothstep(-.05f, .12f, al) * (1.f - smoothstep(1.0f, 1.6f, al)) * (1.f - smoothstep(P.wetR * .7f, P.wetR * 1.3f, rd / (al * .8f + .22f) + .35f * gnoise(p * 14.f)));
            if (wt > .01f) { s.coat = fmaxf2(s.coat, .85f * wt); s.coatA = lerp(s.coatA, .012f, wt); s.alb = s.alb * lerp(1.f, .74f, wt); }
        }
        if (s.opacity < 1) { o = offsetP(p, -ng); if (++passes > 14) break; continue; }
        if (dot(s.n, d) > -.01f) s.n = n;
        // emission
        if (maxc(s.emit) > 0) {
            float w = 1; if (!specChain || bpdf > 0) { if (in.light >= 0) { const Light& l = P.lights[in.light]; float pl = W > 0 ? lightWeight(l, prevP) / W : 0; w = misw(bpdf, lightPdfHit(l, prevP, d, h.t) * pl); } }
            vec3 e = T * s.emit * w; if (!specChain) { float l = lum(e); if (l > P.clampIndirect) e = e * (P.clampIndirect / l); }
            out.L += e; 
        }
        if (!aovDone) {
            bool mirror = s.a < .012f && lum(s.f0) > .5f;
            if (mirror && depth < 2) aovT *= s.f0; else { vec3 e = s.emit * P.earth.expo; out.alb += aovT * vmin(s.aov + e / (v3(1) + e), v3(1)); out.nrm += s.n; aovDone = true; }
        }
        vec3 wo = -d;
        // NEE: sun
        bool isLast = depth == P.maxDepth;
        vec3 Ld = v3(0); vec3 po = offsetP(p, ng), pi = offsetP(p, -ng);
        if (maxc(P.sunL) > 0) {
            vec3 tt, bb; onb(P.sunDir, tt, bb); vec2 q = smp.d2(); float ct = 1 - q.x * (1 - P.sunCos), st = sqrtf(fmaxf2(0.f, 1 - ct * ct)); vec3 wi = normalize(tt * (st * cosf(TAU * q.y)) + bb * (st * sinf(TAU * q.y)) + P.sunDir * ct);
            float pb; vec3 f = bsdfEval(s, wo, wi, pb); float gs = dot(wi, ng);
            if (maxc(f) > 0 && (gs > 0 || lum(s.trans) > 0) && !tr.occluded(gs > 0 ? po : pi, wi, 1e6f)) { float ps = 1.f / (TAU * (1 - P.sunCos)); Ld += f * P.sunL * misw(ps, pb) * skySunT(P.earth, wi) * (lerp(1.f, sunGobo(P, p), .40f) * paneT(P, p)); }   // frost softens the patch
        }
        float WW = 0;
        if (P.nLights > 0) {
            float pr; int li = pickLight(P, p, smp.d1(), pr, WW); vec2 q = smp.d2();
            if (li >= 0) {
                const Light& l = P.lights[li]; LSample ls = sampleLight(l, p, q, P.earth);
                if (ls.pdf > 0) {
                    float pb; vec3 f = bsdfEval(s, wo, ls.wi, pb); float gs = dot(ls.wi, ng); if (l.flags & LF_FILL) f = f * (smoothstep(.02f, .12f, s.a) * (1.f - saturate(s.coat)));
                    if (maxc(f) > 0 && (gs > 0 || lum(s.trans) > 0) && !tr.occluded(gs > 0 ? po : pi, ls.wi, ls.dist * .9995f - .0015f)) {
                        float w = (l.type == LT_SPOT || (l.flags & LF_PORTAL)) ? 1.f : misw(ls.pdf * pr, pb); Ld += f * ls.L * (w / (ls.pdf * pr));
                    }
                }
            }
        }
        { vec3 cc = T * Ld; if (!specChain || depth > 0) { float l = lum(cc); if (l > P.clampIndirect) cc = cc * (P.clampIndirect / l); } out.L += cc; }
        out.L += T * s.alb * P.ambient;
        if (isLast) break;
        // continue
        vec3 wi, w; float pdf; bool spec; vec2 ub = smp.d2(); float ul = smp.d1();
        if (!bsdfSample(s, wo, ub, ul, wi, w, pdf, spec)) break;
        float gs = dot(wi, ng); if (dot(wi, s.n) > 0 ? gs <= 0 : gs >= 0) break;
        if (goldK == 0 && specChain && m.kind == MK_MIRROR && m.color.x > 1.5f * m.color.z && P.clay == 0) { goldK = .72f; goldBase = out.L; }   // metallic gold absorbs blue so steeply that a blue scene comes back as gold light, not as green
        T *= w; o = gs > 0 ? po : pi; d = wi; bpdf = pdf; W = WW; prevP = p; depth++;
        pathRough = fmaxf2(pathRough, spec ? 0.f : 1.f);
        specChain = specChain && spec && depth <= 3;
        if (depth >= 2) { float q = clampf(maxc(T), .05f, .95f); if (depth >= 3 || q < .3f) { if (smp.d1() > q) break; T = T / q; } }
        if (!finite3(T)) break;
    }
    if (goldK > 0) { vec3 c = out.L - goldBase; const vec3 au = v3(1.42f, .93f, .40f); out.L = goldBase + lerp(c, au * lum(c), goldK); }
    if (!finite3(out.L)) out.L = v3(0);
    return out;
}
