// First-person pressure-suit arm: gloved hand (forward kinematics + implicit surface), rotating wrist disconnect, folded sleeve.
//
// HAND frame (right hand): origin = wrist joint, +X = towards the fingers, +Y = thumb side, +Z = back of the hand. Left arms are the
// mirror image (y -> -y); printed things are pre-mirrored so they still read.
#include <algorithm>
#include <array>
#include <unordered_map>
#include "../core/font.h"
#include "modules.h"

// Pen::plate insets its rims by the wear width; with narrow webs between slots that must stay small or the loops cross.
static Pen fine(Pen p, float w = .0004f) { p.edgeW = w; return p; }
namespace {
constexpr float MM = .001f;
float bell(float x) { return expf(-x * x); }
float sstep(float a, float b, float x) { return smoothstep(a, b, x); }

// ------------------------------------------------------------------------------------------------ digits
// A chain is a run of straight pieces joined by true circular arcs, so arc length and direction vary smoothly across a bent joint.
struct Prim { bool arc = false; vec3 a, d; float s0 = 0, len = 0, b0 = 0; vec3 c, u, v; float R = 0, th = 0, ct = 1, st = 0; };   // b0: bend angle accumulated before this piece
struct Chain {
    Prim g[9]; int n = 0; float L = 0; float mid[4] = {0, 0, 0, 0};       // mid: arc length at the middle of each bend
    void build(const std::vector<vec3>& P, float bendR) {
        n = 0; L = 0; float b = 0; vec3 cur = P[0]; int nP = (int)P.size();
        auto line = [&](vec3 to) { vec3 d = to - cur; float l = length(d); if (l > 1e-6f) { Prim& q = g[n++]; q.arc = false; q.a = cur; q.d = d / l; q.s0 = L; q.len = l; q.b0 = b; L += l; cur = to; } };
        for (int i = 1; i + 1 < nP; i++) {
            vec3 a = P[i - 1] - P[i], e = P[i + 1] - P[i]; float la = length(a), le = length(e); a = a / la; e = e / le; float th = PI - acosf(clampf(dot(a, e), -1, 1)); if (th < .02f) { line(P[i]); mid[i - 1] = L; continue; }
            float t = std::min(bendR * tanf(th * .5f), .46f * std::min(la, le)); line(P[i] + a * t); Prim& q = g[n++]; q.arc = true; q.R = t / tanf(th * .5f); q.th = th; q.ct = cosf(th); q.st = sinf(th); q.c = P[i] + normalize(a + e) * (q.R / cosf(th * .5f)); q.u = normalize(cur - q.c); q.v = -a; q.s0 = L; q.len = q.R * th; q.b0 = b; mid[i - 1] = L + q.len * .5f; L += q.len; b += th; cur = P[i] + e * t;
        }
        line(P[nP - 1]);
    }
    float nearest(vec3 p, int& bi, float& bt) const {   // squared distance; bt = local parameter (length, or cosine/sine packed later)
        float best = 1e9f; bi = 0; bt = 0; for (int i = 0; i < n; i++) { const Prim& q = g[i];
            if (!q.arc) { vec3 w = p - q.a; float t = clampf(dot(w, q.d), 0, q.len), d2 = length2(w - q.d * t); if (d2 < best) { best = d2; bi = i; bt = t; } }
            else { vec3 w = p - q.c; float x = dot(w, q.u), y = dot(w, q.v); if (y < 0 || q.st * x - q.ct * y < 0) continue; float m = sqrtf(x * x + y * y), h2 = length2(w) - m * m, d2 = h2 + sqr(m - q.R); if (d2 < best) { best = d2; bi = i; bt = atan2f(y, x); } } }
        return best; }
    void at(int i, float t, vec3& p, vec3& tan, float& s, float& bend) const { const Prim& q = g[i]; if (!q.arc) { p = q.a + q.d * t; tan = q.d; s = q.s0 + t; bend = q.b0; } else { float c = cosf(t), n1 = sinf(t); p = q.c + (q.u * c + q.v * n1) * q.R; tan = q.v * c - q.u * n1; s = q.s0 + q.R * t; bend = q.b0 + t; } }
    void atS(float s, vec3& p, vec3& tan) const { int i = 0; while (i + 1 < n && g[i + 1].s0 <= s) i++; float so, b; at(i, g[i].arc ? (s - g[i].s0) / g[i].R : s - g[i].s0, p, tan, so, b); }
};
struct Digit {
    Chain c; vec3 lat{0, 1, 0};                       // lat: sideways axis; dorsal = cross(tangent, lat)
    float sj[4] = {0, 0, 0, 0};                       // arc length at root joint, middle joint, end joint, tip centre
    float r0 = .0123f, r1 = .0103f;                   // radius at the root joint and the tip
    vec3 J[4]; float sCap = 0, sRing = 0; bool thumb = false; vec3 bc; float br = 0; float v[4] = {.5f, .5f, .5f, .5f};   // v: personal variation of the pleats at each joint
};
struct Hit { float d, s, w, l; vec3 t; float e = 0, bend = 0; };   // distance to the axis, arc length, dorsal and lateral components of the direction (unit), end-cap factor, bend so far
Hit axis(const Digit& D, vec3 p) {
    int bi; float bt; float d = sqrtf(D.c.nearest(p, bi, bt)); vec3 q, t; float s, b; D.c.at(bi, bt, q, t, s, b); vec3 u = d > 1e-7f ? (p - q) / d : v3(0, 0, 1); vec3 dor = cross(t, D.lat);
    float w = dot(u, dor), l = dot(u, D.lat), m = sqrtf(w * w + l * l), k = 1.f / fmaxf2(m, .55f);
    return {d, s, w * k, l * k, t, bi == D.c.n - 1 ? fmaxf2(0.f, dot(u, t)) : 0.f, b};
}
float knuckleLine(float y); float guardReg(vec3 p);
constexpr float SEAM_HI = .42f, SEAM_LO = -.48f;      // dorsal / palmar edge of the side strip (fourchette)
float radiusAt(const Digit& D, const Hit& h, bool detail) {
    float s = h.s, L = D.sj[3]; float k = saturate((s - D.sj[0]) / (L - D.sj[0])); float r = lerp(D.r0, D.r1, powf(k, .82f));
    if (s < D.sj[0]) r = lerp(D.r0, D.r0 + (D.thumb ? .0045f : .001f), saturate((D.sj[0] - s) / .030f));
    // pressurised bulge between the joints, waist at the joints
    float m1 = (D.sj[0] + D.sj[1]) * .5f, m2 = (D.sj[1] + D.sj[2]) * .5f;
    r += .40f * MM * bell((s - m1) / .012f) + .30f * MM * bell((s - m2) / .0085f);
    r -= .60f * MM * bell((s - D.sj[1]) / .006f) + .50f * MM * bell((s - D.sj[2]) / .005f);
    // fingertip: nail side slopes down, pulp fuller, end a little blunt
    float tip = sstep(D.sj[2] + .003f, D.sj[3], s); r += tip * (-.0017f * fmaxf2(h.w, 0.f) + .0004f * fmaxf2(-h.w, 0.f)) * (1 - .4f * h.e) + tip * (-.0010f * h.w * h.w + .0004f * h.l * h.l) + .0004f * sqr(h.e) - .0010f * h.e * (1 - h.e);
    r *= 1.f + .035f * (h.l * h.l - .5f);             // a little wider than high
    if (!detail) return r;
    float dors = sstep(-.35f, .45f, h.w), palm = sstep(.1f, -.6f, h.w);
    for (int j = D.thumb ? 1 : 0; j < 3; j++) {       // accordion pleats over the knuckles, creases inside
        float v = D.v[j], x = s - D.sj[j] + (v - .5f) * .0022f + .0016f * h.l * (D.v[3] - .5f) + .0006f * gnoise(v3(h.l * 2.1f, h.w * 2.1f, v * 40 + j)); float wd = (j == 1 ? .0088f : (j == 0 ? .0070f : .0066f)) * (.80f + .42f * v), env = saturate(1.f - sqr(x / wd)); if (env <= 0) continue; env = sqrtf(env);
        float lam = (j == 1 ? .0043f : .0038f) * (.84f + .40f * D.v[(j + 1) & 3]); float c = fabsf(sinf(PI * (x / lam + .5f)));
        r += env * dors * (.70f + .60f * D.v[(j + 2) & 3]) * (j == 1 ? 1.15f : .85f) * (D.thumb ? (j == 1 ? .55f : 1.35f) : 1.f) * MM * (sqrtf(c) - .72f);
        r -= env * palm * (.75f * MM) * (bell(x / .0011f) + .6f * bell((x - .0042f) / .0009f) + .6f * bell((x + .0042f) / .0009f));
    }
    if (h.w > -.45f) {   // slack cloth between the pleats: a few uneven folds running round and across the finger
        float mid = fmaxf2(sstep(D.sj[0] + .008f, D.sj[0] + .014f, s) * sstep(D.sj[1] - .007f, D.sj[1] - .012f, s), sstep(D.sj[1] + .008f, D.sj[1] + .012f, s) * sstep(D.sj[2] - .005f, D.sj[2] - .009f, s)); if (mid > 0) { float g = 1 - fabsf(gnoise(v3(s * 78 + D.r0 * 9e4f + h.l * 1.1f, h.w * 1.1f, h.l * 1.3f + D.r1 * 7e4f))), g2 = gnoise(v3(s * 40, h.l * 1.5f, D.r0 * 5e4f)); r += mid * sstep(-.45f, .1f, h.w) * MM * (.85f * (g * g * g * g * g - .30f) * (.65f + .6f * g2) + .22f * g2); } }
    if (D.thumb) { float e = s - D.sRing; r += .50f * MM * bell(e / .0009f) - .32f * MM * bell((fabsf(e) - .0020f) / .0007f); }
    if (!D.thumb && h.w > -.1f) for (float o : {-.0112f, .0112f}) { float e = s - D.sj[1] - o; r += sstep(-.1f, .3f, h.w) * (.42f * MM * bell(e / .0008f) - .26f * MM * bell((fabsf(e) - .0018f) / .0006f)); }
    // side seams: raised lap with a needle groove on each side
    float al = fabsf(h.l) + .25f;
    if (fabsf(h.l) > .35f && s > (D.thumb ? D.sRing : D.sj[0] - .004f) && s < D.sCap + .0062f * sstep(-.25f, .75f, h.w) - .0012f) for (float w0 : {SEAM_HI, SEAM_LO}) {
        float e = (h.w - w0) * r / al; r += .50f * MM * bell(e / .00085f) - .30f * MM * bell((fabsf(e) - .0019f) / .0006f);
    }
    return r;
}
// Chain through joints J0..J3 with rounded bends. `back`: how far the chain continues behind J0 along `backDir`.
void buildDigit(Digit& D, const vec3 J[4], vec3 lat, float back, vec3 backDir, float r0, float r1, float bendR) {
    D.lat = normalize(lat); D.r0 = r0; D.r1 = r1; for (int i = 0; i < 4; i++) D.J[i] = J[i];
    std::vector<vec3> P; if (back > 0) P.push_back(J[0] + normalize(backDir) * back); for (int i = 0; i < 4; i++) P.push_back(J[i]); D.c.build(P, bendR);
    int o = back > 0 ? 1 : 0; D.sj[0] = o ? D.c.mid[0] : 0; D.sj[1] = D.c.mid[o]; D.sj[2] = D.c.mid[1 + o]; D.sj[3] = D.c.L; D.sCap = D.sj[2] + (D.thumb ? .0060f : .0052f); D.sRing = D.sj[1] + .0100f; { uint32_t q = (uint32_t)(r0 * 1e6f) * 31u + (uint32_t)(r1 * 1e6f); for (int i = 0; i < 4; i++) D.v[i] = hashf(q, 5u + i); }
    vec3 lo = v3(1e9f), hi = v3(-1e9f); for (auto& q : P) { lo = vmin(lo, q); hi = vmax(hi, q); } D.bc = (lo + hi) * .5f; D.br = length(hi - lo) * .5f + .016f;
}

// ------------------------------------------------------------------------------------------------ hand
struct RC { vec3 a, b; float r1, r2, k; };
struct Hand {
    Digit f[5];                                       // 0 thumb, 1 index .. 4 little
    std::vector<RC> palm;
    vec3 F{-1, 0, 0};                                 // wrist -> elbow, hand frame
    vec3 ring; float ringR = .0425f;                  // centre of the glove-side end of the disconnect
    Chain wc; float wl = 0;   // wrist tube (gusset) axis
    std::function<float(vec3)> obj;                   // held object: the glove is pressed flat against it (positive outside)
    struct Crease { vec3 q, t, n; float L, w, h, bend; }; std::vector<Crease> creases; float gz = .016f, gs = 0;   // gz, gs: height and slope of the rigid knuckle plate
      // folds and palm lines, laid on the surface
    uint32_t seed = 1;
};
void layCreases(Hand& H);
bool cast(const Hand& H, vec3 o, vec3 d, float tmax, vec3& hit, bool detail);
const vec3 MCP[5] = {{.018f, .021f, -.012f}, {.092f, .0348f, -.0010f}, {.0955f, .0115f, .0008f}, {.0905f, -.0118f, -.0004f}, {.0820f, -.0338f, -.0048f}};
const float LEN[5][3] = {{.046f, .034f, .0200f}, {.0430f, .0252f, .0158f}, {.0478f, .0310f, .0178f}, {.0446f, .0282f, .0170f}, {.0328f, .0192f, .0142f}};
const float RAD[5][2] = {{.0137f, .0110f}, {.0129f, .0088f}, {.0132f, .0091f}, {.0126f, .0086f}, {.0113f, .0076f}};

void finger(Hand& H, int i, float mcp, float pip, float dip, float splay) {   // degrees
    float c = cosf(splay * DEG), s = sinf(splay * DEG); vec3 b = v3(c, s, 0), z = v3(0, 0, 1); vec3 J[4]; J[0] = MCP[i]; float a = 0; const float fl[3] = {mcp, pip, dip};
    for (int k = 0; k < 3; k++) { a += fl[k] * DEG; J[k + 1] = J[k] + (b * cosf(a) - z * sinf(a)) * LEN[i][k]; }
    buildDigit(H.f[i], J, cross(z, b), .022f, v3(-1, (i - 2.4f) * .16f, 0), RAD[i][0], RAD[i][1], .0100f);
}
void thumb(Hand& H, vec3 j1, vec3 j2, vec3 j3, vec3 outward) {
    vec3 J[4] = {MCP[0], j1, j2, j3}; H.f[0].thumb = true; vec3 T = normalize(j3 - j1);
    buildDigit(H.f[0], J, cross(outward, T), 0, v3(-1, 0, 0), RAD[0][0], RAD[0][1], .0105f);
}
// Finger joint angles that lay each phalanx against a cylinder (point C, direction a, radius R) in the finger's own flexion plane.
void wrapFinger(Hand& H, int i, vec3 C, vec3 a, float R, float splay, float curl) {
    float c = cosf(splay * DEG), s = sinf(splay * DEG); vec3 b = v3(c, s, 0), lat = v3(-s, c, 0); vec3 B = MCP[i]; vec3 cc = C + a * (dot(B - C, lat) / dot(a, lat));
    vec2 cen = v2(dot(cc - B, b), cc.z - B.z), P = {0, 0}; float prev = 0; const float press[3] = {.0014f, .0019f, .0026f}; float fl[3]; const float lo[3] = {10, 12, 8}, hi[3] = {88, 108, 62};
    for (int k = 0; k < 3; k++) {
        const float D = R + lerp(RAD[i][0], RAD[i][1], .2f + .35f * k) + .0006f - press[k]; vec2 v = cen - P; float beta = atan2f(-v.y, v.x), ph = beta - asinf(clampf(D / length(v), -1, 1)); if (ph < prev - 1.f) ph += TAU;
        float rel = clampf((ph - prev) / DEG, lo[k], hi[k]); fl[k] = rel * curl; prev += rel * DEG; P = P + v2(cosf(prev), -sinf(prev)) * LEN[i][k];
    }
    finger(H, i, fl[0], fl[1], fl[2], splay);
}
void wrapThumb(Hand& H, vec3 C, vec3 a, float R) {
    vec3 z = v3(0, 0, 1), px = normalize(cross(a, z)) * -1.f;                    // px: towards the wrist
    if (px.x > 0) px = -px;
    float D = R + .0108f; auto cen = [&](float y) { return C + a * ((y - C.y) / a.y); };
    auto pt = [&](float th, float y, float L) { float Dj = hypotf(D, L * .5f); return cen(y) + (z * cosf(th) + px * sinf(th)) * Dj; };
    float y1 = .043f, y2 = .0565f, y3 = .0605f; float best = 1e9f, th = 1.9f;
    for (float t = .9f; t < 2.9f; t += .01f) { float e = fabsf(length(pt(t, y1, LEN[0][1]) - MCP[0]) - LEN[0][0]); if (e < best) { best = e; th = t; } }
    float t2 = th + 2 * atanf(LEN[0][1] * .5f / D) * 1.06f, t3 = t2 + 2 * atanf(LEN[0][2] * .5f / D) * 1.25f;
    vec3 p1 = pt(th, y1, LEN[0][1]), p2 = pt(t2, y2, LEN[0][1]), p3 = pt(t3, y3, LEN[0][2]); vec3 d = normalize(p2 - p1); p2 = p1 + d * LEN[0][1]; p3 = p2 + normalize(p3 - p2) * LEN[0][2];
    thumb(H, p1, p2, p3, normalize(p2 - cen(y2)));
}
void finishHand(Hand& H) {
    vec3 t1 = H.f[0].J[1];
    H.palm = {{{.008f, .016f, .001f}, {.087f, .0338f, -.0012f}, .0170f, .0152f, .010f}, {{.006f, .006f, .002f}, {.0905f, .0113f, .0006f}, .0175f, .0157f, .010f},
              {{.006f, -.006f, .002f}, {.0855f, -.0116f, -.0006f}, .0170f, .0152f, .010f}, {{.008f, -.015f, 0}, {.0775f, -.0325f, -.0045f}, .0160f, .0142f, .010f},
              {{.012f, -.021f, -.008f}, {.060f, -.0300f, -.0120f}, .0165f, .0135f, .012f}, {{.026f, .018f, -.007f}, lerp(lerp(MCP[0], t1, .55f), lerp(v3(.008f, .016f, .001f), MCP[1], .62f), .5f), .0150f, .0105f, .020f}};
    // wrist tube: from inside the palm, round the wrist joint, to the ring
    H.F = normalize(H.F); vec3 P0 = v3(.018f, 0, -.002f), Pw = v3(-.010f, 0, -.002f); H.ring = Pw + H.F * .046f; H.wc.build({P0, Pw, H.ring}, .060f); H.wl = H.wc.L; layCreases(H);
}
// Smooth gauntlet + gusset around the wrist.
float wristD(const Hand& H, vec3 p, float* sOut = nullptr) {
    int bi; float bt; vec3 c, t; float s, bn; H.wc.nearest(p, bi, bt); H.wc.at(bi, bt, c, t, s, bn); if (bi == H.wc.n - 1) { float over = clampf(dot(p - c, t), 0, .004f); c += t * over; s += over; } float d = length(p - c); vec3 u = d > 1e-7f ? (p - c) / d : v3(0, 0, 1); if (sOut) *sOut = s;
    float x = s / H.wl, l = u.y - dot(t, u) * t.y; float r = lerp(.0302f, .0420f, sstep(.10f, .95f, x)); r *= 1.f + .20f * (l * l - .35f) * (1 - sstep(.4f, 1.f, x));
    // bellows: three convolutes, rounded crests with pinched roots
    float b0 = H.wl - .0335f, b1 = H.wl - .0035f; if (s > b0 - .004f && s < b1 + .004f) { float k = (s - b0) / .0100f; float env = sstep(b0 - .004f, b0 + .003f, s) * sstep(b1 + .004f, b1 - .001f, s); float c = fabsf(sinf(PI * k)), an = atan2f(u.z, u.y); r += env * (.0034f * (sqrtf(c) - .55f) + (1 - c) * .0009f * sinf(an * 27 + 2.2f * sinf(an * 4 + floorf(k + .5f) * 2.f)) + .0005f * c * sinf(an * 11 + 3 * floorf(k) + 1.5f * sinf(an * 5))); }
    return d - r;
}
// Sewn panel lines on the hand and gauntlet: signed distance to the seam plane, or 1 when out of its span.
int palmSeams(vec3 p, float out[4]) {
    out[0] = p.x - .0165f - .22f * p.z; float k = (p.x > .0170f + .22f * p.z && p.x < .058f && p.z > 0) ? 1.f : 0.f;
    out[1] = k ? p.y - .0150f - (p.x - .0165f) * .115f : 1; out[2] = k ? p.y + .0150f + (p.x - .0165f) * .115f : 1; out[3] = 1; return 3;
}
float box2(vec2 p, vec2 h, float r) { vec2 q = {fabsf(p.x) - h.x + r, fabsf(p.y) - h.y + r}; return length(v2(fmaxf2(q.x, 0), fmaxf2(q.y, 0))) + fminf2(fmaxf2(q.x, q.y), 0) - r; }
float barPad(vec3 p) { return box2({p.x - .076f + .10f * fabsf(p.y), p.y}, {.0085f, .0400f}, .006f); }
float heelPad(vec3 p) { return box2({p.x - .0305f, p.y + .0265f}, {.0140f, .0140f}, .008f); }
float palmPadReg(vec3 p) { return fminf2(barPad(p), heelPad(p)); }
struct Eval { float d; int dig; Hit h; float palmD, wr, ws, cuff = 0; };   // dig: digit whose surface is nearest, -1 palm, -2 wrist
Eval evalHand(const Hand& H, vec3 p, bool detail) {
    Eval e; e.dig = -1; e.h = {1e9f, 0, 1, 0, {1, 0, 0}};
    float pd = 1e9f; for (auto& c : H.palm) { float d = sdRoundCone(p, c.a, c.b, c.r1, c.r2); pd = pd > 1e8f ? d : smin(pd, d, c.k); }
    float fd = 1e9f, fd0 = 1e9f, td = 1e9f, tk = .0005f; for (int i = 0; i < 5; i++) {
        const Digit& D = H.f[i]; float far = length(p - D.bc) - D.br; if (far > fminf2(fd, pd) + .014f) continue;   // cannot reach the surface through any of the blends
        Hit h = axis(D, p); float d = h.d - radiusAt(D, h, detail && far < .004f);
        if (i == 0) { td = d; tk = .013f * sstep(D.sj[1] + .010f, D.sj[1] - .012f, h.s) + .0005f; }
        else if (d < fd0) fd0 = d;
        if (d < fd) { fd = d; e.dig = i; e.h = h; }
    }
    float wr = 1.f; e.ws = 0; if (p.x < .078f) wr = wristD(H, p, &e.ws); e.wr = wr; pd = smin(pd, wr, .014f); float d = smin(smin(fd0, pd, .0058f), td, tk); e.palmD = smin(pd, td, tk); e.cuff = pd;
    if (pd < fd - .001f) e.dig = wr < pd + .004f && p.x < .012f ? -2 : -1;
    if (detail && p.z < 0) detail = palmPadReg(p) > .0030f || p.z > -.004f;
    if (detail) {   // cloth: slack folds on the back of the hand and gathers at the wrist
        float a = saturate(1.f - fabsf(d) / .004f); if (p.x > .038f && p.x < .076f && p.x > 0) { float an = atan2f(p.z + .006f, p.y); if (an < -1.6f) an += TAU; if (an > .50f && an < 3.85f) a *= sstep(.0080f, .0128f, fabsf(p.x - .0575f - .0045f * cosf(an))); }   // pressed flat under the hand strap
        if (a > 0) {
            float so = H.seed * 3.1f; float palmW = e.dig < 0 ? 1.f : .35f;
            float n = gnoise(v3(p.x * 55 + so, p.y * 95, p.z * 95)), n2 = gnoise(v3(p.x * 150 + so, p.y * 210, p.z * 210));
            float fold = 1.f - fabsf(gnoise(v3(p.x * 62 + p.y * 20 + so, p.y * 38 - p.x * 14, p.z * 40 + 5))); fold = fold * fold * fold * fold;
            float ang = atan2f(p.z + .002f, p.y); float gat = sstep(.030f, .004f, p.x) * sstep(H.wl - .029f, H.wl - .040f, e.ws) * (.5f + .5f * sinf(ang * 17 + 2.f * n));
            if (p.z > 0 && p.x > .055f && p.x < .110f) d -= a * .0011f * bell((guardReg(p) - .0030f) / .0017f);   // cloth swells round the edge that is sewn into it
            if (e.dig < 0) { float sd[4]; int ns = palmSeams(p, sd); for (int i = 0; i < ns; i++) if (fabsf(sd[i]) < .004f) d -= a * (.50f * bell(sd[i] / .00095f) - .34f * bell((fabsf(sd[i]) - .0021f) / .0007f)) * MM; }
            if (e.dig < 0 || (e.dig == 0 && e.h.s < H.f[0].sRing - .004f)) for (auto& c : H.creases) { vec3 q = p - c.q; float x = dot(q, c.t), tp = 1 - sqr(x / c.L); if (tp <= 0 || length2(q) > sqr(c.L * 1.15f)) continue; float y = dot(q, c.n) + c.bend * x * x, yy = y / c.w; if (fabsf(yy) > 5) continue; tp = sqrtf(tp) * tp;
                d -= a * c.h * tp * (c.h > 0 ? expf(-powf(fabsf(yy) * (yy > 0 ? 1.5f : .60f), 1.5f)) - .30f * bell((yy - 1.6f) / 1.1f) : bell(yy) - .45f * (bell((yy - 1.9f) / .9f) + bell((yy + 1.9f) / .9f))); }
            d -= a * (palmW * (.20f * n + .85f * (fold - .35f)) + .10f * n2 + .32f * gat) * MM;
        }
    }
    e.d = d; return e;
}
float handD(const Hand& H, vec3 p, bool detail = true) {
    float d = evalHand(H, p, detail).d; if (H.obj && d < .012f) d = smax(d, .00025f - H.obj(p), .0030f); return d;
}

// ------------------------------------------------------------------------------------------------ mesh helpers
// Splits triangles of material `from` exactly along g = 0; the g < 0 side becomes `to`.
void splitRegion(Mesh& m, size_t tri0, int from, int to, const std::function<float(vec3 p, vec3 n)>& g) {
    std::vector<float> G(m.P.size(), 0.f); std::vector<uint8_t> need(m.P.size(), 0); size_t nt = m.M.size();
    for (size_t t = tri0; t < nt; t++) if (m.M[t] == from) for (int k = 0; k < 3; k++) need[m.I[3 * t + k]] = 1;
    parallelFor((int)(m.P.size() / 1024 + 1), [&](int b) { size_t e = std::min(m.P.size(), (size_t)(b + 1) * 1024); for (size_t i = (size_t)b * 1024; i < e; i++) if (need[i]) { G[i] = g(m.P[i], m.N[i]); if (fabsf(G[i]) < 1e-7f) G[i] = 1e-7f; } });
    std::unordered_map<uint64_t, uint32_t> cut; auto mid = [&](uint32_t a, uint32_t b) {
        uint64_t key = a < b ? ((uint64_t)a << 32 | b) : ((uint64_t)b << 32 | a); auto it = cut.find(key); if (it != cut.end()) return it->second;
        float t = clampf(G[a] / (G[a] - G[b]), .02f, .98f); uint32_t v = m.vert(lerp(m.P[a], m.P[b], t), normalize(lerp(m.N[a], m.N[b], t)), t < .5f ? m.UV[a] : m.UV[b], lerp(m.A[a], m.A[b], t)); cut[key] = v; return v; };
    for (size_t t = tri0; t < nt; t++) {
        if (m.M[t] != from) continue; uint32_t v[3] = {m.I[3 * t], m.I[3 * t + 1], m.I[3 * t + 2]}; bool s[3] = {G[v[0]] < 0, G[v[1]] < 0, G[v[2]] < 0}; int c = s[0] + s[1] + s[2];
        if (c == 0) continue; if (c == 3) { m.M[t] = (uint16_t)to; continue; }
        int k = 0; bool lone = c == 1; while (s[k] != lone) k++; uint32_t a = v[k], b = v[(k + 1) % 3], d = v[(k + 2) % 3], ab = mid(a, b), da = mid(d, a);
        m.I[3 * t] = a; m.I[3 * t + 1] = ab; m.I[3 * t + 2] = da; m.M[t] = (uint16_t)(lone ? to : from); m.tri(ab, b, d, lone ? from : to); m.tri(ab, d, da, lone ? from : to);
    }
}
// Drops triangles that lie completely inside another solid (never visible) and compacts the mesh.
void cullInside(Mesh& m, const std::function<bool(vec3)>& in) {
    std::vector<uint8_t> h(m.P.size(), 0); parallelFor((int)(m.P.size() / 1024 + 1), [&](int b) { size_t e = std::min(m.P.size(), (size_t)(b + 1) * 1024); for (size_t i = (size_t)b * 1024; i < e; i++) h[i] = in(m.P[i]); });
    Mesh o; std::vector<uint32_t> map(m.P.size(), ~0u); for (size_t t = 0; t < m.M.size(); t++) { uint32_t v[3]; bool all = true; for (int k = 0; k < 3; k++) all &= h[m.I[3 * t + k]] != 0; if (all) continue; for (int k = 0; k < 3; k++) { uint32_t i = m.I[3 * t + k]; if (map[i] == ~0u) map[i] = o.vert(m.P[i], m.N[i], m.UV[i], m.A[i]); v[k] = map[i]; } o.tri(v[0], v[1], v[2], m.M[t]); }
    o.name = m.name; m = std::move(o);
}
// Removes small loose islands of triangles.
void dropCrumbs(Mesh& m, int minTris) {
    std::vector<uint32_t> up(m.P.size()); for (size_t i = 0; i < up.size(); i++) up[i] = (uint32_t)i; auto root = [&](uint32_t a) { while (up[a] != a) { up[a] = up[up[a]]; a = up[a]; } return a; };
    for (size_t t = 0; t < m.M.size(); t++) { uint32_t a = root(m.I[3 * t]); up[root(m.I[3 * t + 1])] = a; up[root(m.I[3 * t + 2])] = a; } std::vector<int> cnt(m.P.size(), 0); for (size_t t = 0; t < m.M.size(); t++) cnt[root(m.I[3 * t])]++;
    size_t o = 0; for (size_t t = 0; t < m.M.size(); t++) if (cnt[root(m.I[3 * t])] >= minTris) { for (int k = 0; k < 3; k++) m.I[3 * o + k] = m.I[3 * t + k]; m.M[o++] = m.M[t]; } m.I.resize(3 * o); m.M.resize(o);
}
// One sewn stitch: a grain of thread lying on the cloth, ends diving in.
void stitch(Mesh& m, vec3 a, vec3 b, vec3 n, float r, int mat) {
    vec3 t = normalize(b - a), s = normalize(cross(n, t)); n = cross(t, s); float L = length(b - a); uint32_t base = (uint32_t)m.P.size(); const float ku[4] = {0, .25f, .75f, 1}, kr[4] = {.40f, 1.f, 1.f, .40f}, kz[4] = {-1.8f, -.40f, -.40f, -1.8f};
    for (int i = 0; i < 4; i++) for (int k = 0; k < 5; k++) { float c = cosf(k * TAU / 5), q = sinf(k * TAU / 5); vec3 o = s * c + n * q; m.vert(a + t * (ku[i] * L) + n * (kz[i] * r) + o * (r * kr[i]), o, {ku[i] * L, k * r}, {0, 0}); }
    for (int i = 0; i < 3; i++) for (int k = 0; k < 5; k++) { uint32_t x = base + i * 5 + k, y = base + i * 5 + (k + 1) % 5; m.quad(x, y, y + 5, x + 5, mat); }
}
struct SP { vec3 p, n; bool ok = true; };
void stitchLine(Mesh& m, const std::vector<SP>& L, int mat, float pitch = .0032f, float len = .0023f, float r = .00034f) {
    pitch *= .60f; len *= .60f; r *= .66f; float acc = 0, next = pitch * .3f; for (size_t i = 0; i + 1 < L.size(); i++) {
        float d = length(L[i + 1].p - L[i].p); while (next < acc + d && d > 1e-7f) {
            float u = (next - acc) / d; vec3 p = lerp(L[i].p, L[i + 1].p, u), n = normalize(lerp(L[i].n, L[i + 1].n, u)), t = normalize(L[i + 1].p - L[i].p);
            if (L[i].ok && L[i + 1].ok && d < .02f) stitch(m, p - t * (len * .5f), p + t * (len * .5f), n, r, mat); next += pitch; }
        acc += d; }
}

// ------------------------------------------------------------------------------------------------ glove
struct GloveOut { Mesh cloth, trim; };   // both in the hand frame; `trim` holds stitches, straps, prints
vec3 gradHand(const Hand& H, vec3 p, float h = .0008f) { return normalize(v3(handD(H, p + v3(h, 0, 0)) - handD(H, p - v3(h, 0, 0)), handD(H, p + v3(0, h, 0)) - handD(H, p - v3(0, h, 0)), handD(H, p + v3(0, 0, h)) - handD(H, p - v3(0, 0, h)))); }
bool cast(const Hand& H, vec3 o, vec3 d, float tmax, vec3& hit, bool detail = false) { float t = 0; for (int i = 0; i < 90 && t < tmax; i++) { float v = handD(H, o + d * t, detail); if (v < 5e-5f) { hit = o + d * t; return true; } t += v * .7f; } return false; }

void layCreases(Hand& H) {   // x along the hand, angle round it (0 thumb side, 90 back, -90 palm), direction of the fold against the circumference, half length, width, height
    const float K[][6] = {{.011f, 8, 16, .027f, .0030f, .0019f}, {.021f, -6, -13, .025f, .0030f, .0020f}, {.031f, 16, 21, .021f, .0027f, .0016f}, {.004f, 42, -11, .025f, .0031f, .0018f}, {.003f, -36, 10, .025f, .0031f, .0019f}, {.045f, 30, 58, .020f, .0028f, .0018f}, {.052f, 40, 42, .018f, .0026f, .0015f}, {.039f, 46, 74, .018f, .0026f, .0013f},
        {.007f, 96, 9, .028f, .0032f, .0016f}, {.031f, 86, -17, .028f, .0029f, .0020f}, {.041f, 106, 25, .024f, .0027f, .0017f}, {.036f, 64, -36, .021f, .0026f, .0016f}, {.024f, 122, 30, .022f, .0027f, .0016f}, {.045f, 140, -14, .019f, .0025f, .0014f}, {.012f, 180, -15, .026f, .0030f, .0018f}, {.024f, 192, 13, .022f, .0030f, .0016f}, {.037f, 172, -21, .020f, .0030f, .0013f}, {.027f, -78, 9, .028f, .0030f, .0016f}, {.014f, -101, -9, .030f, .0031f, .0018f},
        {.050f, -58, 64, .031f, .0021f, -.0019f}, {.0635f, -88, 13, .031f, .0019f, -.0016f}, {.046f, -100, -24, .026f, .0019f, -.0014f}, {.037f, -70, 38, .020f, .0018f, -.0011f}};
    std::vector<Hand::Crease> out; Rng r(H.seed * 31 + 7); for (auto& k : K) { float a = (k[1] + r.r(-5, 5)) * DEG, o = (k[2] + r.r(-5, 5)) * DEG; vec3 d = v3(0, cosf(a), sinf(a)), c = v3(0, -sinf(a), cosf(a)), hit; if (!cast(H, v3(k[0] + r.r(-.002f, .002f), 0, -.004f) + d * .080f, -d, .080f, hit, false)) continue; vec3 t = c * cosf(o) + v3(1, 0, 0) * sinf(o); out.push_back({hit, t, cross(d, t), k[3], k[4], k[5] * r.r(.85f, 1.15f), r.r(-7, 7)}); }
    H.creases = out;
    // the knuckle plate is rigid: one constant curve across the hand and a straight slope, resting on the highest knuckle
    float hb = 0, hf = 0; int n = 0; for (int i = 0; i <= 6; i++) { float y = lerp(-.030f, .032f, i / 6.f), mx = knuckleLine(y); vec3 a, b; if (cast(H, v3(mx - .0210f, y, .050f), v3(0, 0, -1), .060f, a, false) && cast(H, v3(mx - .0040f, y, .050f), v3(0, 0, -1), .060f, b, false)) { hb += a.z; hf += b.z; n++; } }
    H.gs = n ? clampf((hf - hb) / n / .0170f, -.30f, .04f) : 0.f; H.gz = 0; for (int i = 0; i <= 10; i++) for (int j = 0; j <= 5; j++) { float y = lerp(-.036f, .037f, i / 10.f), x = knuckleLine(y) - lerp(.0215f, .0030f, j / 5.f); vec3 h; if (cast(H, v3(x, y, .050f), v3(0, 0, -1), .060f, h, false)) H.gz = fmaxf2(H.gz, h.z - H.gs * (x - .084f) + sqr(y - .0085f) / .25f); }
}
float knuckleLine(float y) { return .0925f + .135f * y - 3.4f * y * y; }   // smooth arc through the knuckles
float bars(float x, float pitch) { float f = fabsf(fractf(x / pitch) - .5f) * 2; return sstep(.92f, .55f, f); }   // rounded moulded ribs, 1 on the rib

// Outline of the knuckle guard in the plane of the hand: a band across the knuckles with one rounded lobe per finger.
float guardReg(vec3 p) { float x = p.x - knuckleLine(p.y) + .0075f; return box2({x + .0052f, p.y - .0003f}, {.0112f, .0405f}, .0104f); }
// Everything moulded in silicone: fingertip caps, knuckle guard, palm and finger pads. Each is a real solid proud of the cloth.
enum { PADS_ALL = 0, PADS_REST, PADS_GUARD };
float padsD(const Hand& H, vec3 p, int part = PADS_ALL) {
    float out = 1e9f; Eval e = evalHand(H, p, false); if (e.d > .012f) return e.d - .006f;
    float obj = H.obj ? H.obj(p) : 1.f;
    if (part != PADS_GUARD) for (int i = 0; i < 5; i++) {
        const Digit& D = H.f[i]; if (length(p - D.bc) - D.br > .012f) continue; Hit h = axis(D, p); float base = h.d - radiusAt(D, h, false), r = base > .01f ? D.r1 : h.d - base;
        float blend = base - e.d; if (blend > .004f && h.s < D.sj[2]) continue;                     // here the palm covers this digit: no pad may poke out
        // cap: a thimble that wraps the pulp and the very tip and leaves the cloth of the nail side free
        float rel = h.s - D.sCap, cuff = rel - .0062f * sstep(-.25f, .75f, h.w) + .0010f * sstep(0.f, -.9f, h.w);
        float t = .00038f + .00038f * bell((cuff - .0010f) / .0007f), ax = h.s + h.e * h.d - D.sCap;     // rolled lip along the seam
        t += .00044f * (bars(ax, i ? .0026f : .0030f) - .5f) * sstep(.62f, .25f, h.w) * sstep(.0022f, .0040f, cuff) * sstep(.86f, .55f, h.e);                        // moulded tread round the pulp and sides
        if (h.w > .1f) { float nl = fmaxf2(fabsf(h.l) * r - (i ? .0042f : .0054f), fabsf(ax - (i ? .0118f : .0125f)) - (i ? .0034f : .0050f)); t += .0006f * sstep(.0003f, -.0005f, nl) - .0004f * bell((nl - .0008f) / .0005f) - .0004f * sstep(-.0008f, -.0014f, nl) * bars(ax, .0021f) * .8f; }   // ribbed nail guard
        out = fminf2(out, smax(base - t, -cuff, .0008f));
        if (i > 0 && h.w > .3f) {   // moulded plate on the back of the first phalanx
            float ps = fabsf(h.s - (D.sj[0] + D.sj[1]) * .5f - .0020f) - (D.sj[1] - D.sj[0]) * .5f + .0165f, pw = fabsf(h.l) * r - .0062f; vec2 q = {ps + .0035f, pw + .0035f}; float reg = length(v2(fmaxf2(q.x, 0), fmaxf2(q.y, 0))) + fminf2(fmaxf2(q.x, q.y), 0) - .0035f; float th = .00055f + .0012f * sstep(-.0012f, -.0026f, reg) - .0006f * sstep(-.0024f, -.0032f, reg) * (1 - bars(h.s, .0042f)); out = fminf2(out, smax(base - th, reg, .0006f)); }
        for (int k = i == 0 ? 1 : 0; k < 2; k++) {   // grip pads on the inside of the two long phalanges
            float a = D.sj[k] + (k ? .0085f : .0150f), b = D.sj[k + 1] - (k ? .0055f : .0085f); if (i == 0) a = D.sRing + .0040f; if (b - a < .005f || h.w > .2f) continue;
            float ww = (h.w + .50f) * r * 1.1f, ring = fmaxf2(fmaxf2(fabsf(h.s - (a + b) * .5f) - (b - a) * .5f, ww), (blend - .0008f) * 3.f);
            float th = .0009f + .00045f * (bars(h.s - a, .0030f) - .5f) * sstep(-.0010f, -.0026f, ring) + .00035f * bell((ring + .0008f) / .0006f); out = fminf2(out, fminf2(smax(base - th, ring, .0006f), smax(base - .00038f, ring - .0014f, .0004f)));   // bead, and the thin glue flange it is bonded down with
        }
    }
    if (part != PADS_REST) {   // knuckle guard: a flexible sheet with four raised pods, bridging the valleys between the knuckles
        float sm = 1e9f; for (int i = 1; i < 5; i++) { const Digit& D = H.f[i]; if (length(p - D.J[0]) > .045f) continue; Hit h = axis(D, p); float d = h.d - radiusAt(D, h, false); sm = sm > 1e8f ? d : smin(sm, d, .015f); }
        sm = sm > 1e8f ? e.palmD : smin(sm, e.palmD, .012f);
        float x = p.x - knuckleLine(p.y) + .0075f, reg = fmaxf2(guardReg(p), -.004f - p.z), t = .0021f, pod = 0; for (int i = 1; i < 5; i++) { float yy = (p.y - MCP[i].y) / (i == 4 ? .0088f : .0094f), xx = (x + .0052f) / .0074f; float q = powf(fabsf(xx), 3.6f) + powf(fabsf(yy), 3.6f); pod = fmaxf2(pod, .82f * sstep(1.0f, .72f, q) + .18f * sstep(.72f, .10f, q)); }
        float groove = pod * (bell((x + .0024f) / .0006f) + bell((x + .0080f) / .0006f)); t += .0034f * pod - .0016f * groove;
              // rolled edge, then the needle groove that sews it down
        float plate = p.z - H.gz - H.gs * (p.x - .084f) + sqr(p.y - .0085f) / .25f; out = fminf2(out, fminf2(smax(plate - t, reg, .0019f), smax(sm - .00075f, fmaxf2(guardReg(p) - .0013f, -.004f - p.z), .0005f)));   // plate with a rolled edge, standing on its sewn flange
    }
    if (p.z < .004f && part != PADS_GUARD) {   // palm pads
        float base = e.palmD; auto pad = [&](float reg, float a) { float th = .0013f + .0005f * (bars(p.x * cosf(a) + p.y * sinf(a), .0034f) - .5f) * sstep(0.f, -.0022f, reg); out = fminf2(out, smax(base - th, fmaxf2(reg, p.z + .006f), .0012f)); };
        pad(barPad(p), .15f); pad(heelPad(p), .7f);
    }
    if (H.obj) out = smax(out, .00015f - obj, .0012f);
    return out;
}
void buildGlove(const Hand& H, GloveOut& G) {
    vec3 lo = v3(1e9f), hi = v3(-1e9f); auto grow = [&](vec3 p, float r) { lo = vmin(lo, p - v3(r)); hi = vmax(hi, p + v3(r)); };
    for (auto& D : H.f) { grow(D.bc, D.br * .2f); vec3 q, t; for (float x = 0; x <= D.c.L; x += D.c.L * .0999f) { D.c.atS(x, q, t); grow(q, .020f); } } for (auto& c : H.palm) { grow(c.a, .022f); grow(c.b, .022f); }
    vec3 cutP = H.ring + H.F * .004f;
    vec3 plo = lo, phi = hi; { vec3 q, t; for (int i = 0; i <= 8; i++) { H.wc.atS(H.wl * i / 8.01f, q, t); grow(q, .048f); } }
    auto uvOf = [&](vec3 p, vec3 n) { Eval e = evalHand(H, p, false); SdfAttr a; a.a = {.55f * sstep(-.15f, -.8f, n.z), 0}; a.mat = M_SUIT; if (e.dig >= 0) { float r = .0115f; a.uv = {e.h.s + e.h.e * e.h.d + r * e.h.w * e.h.bend, atan2f(e.h.l, e.h.w) * r}; if (H.f[e.dig].thumb && e.h.s < H.f[0].sRing) { const Digit& D = H.f[0]; vec3 t = D.c.g[0].d, dor = cross(t, D.lat), q = p - D.J[0]; a.uv = fabsf(dot(n, dor)) > fabsf(dot(n, D.lat)) ? v2(dot(q, t), dot(q, D.lat)) : v2(dot(q, t), dot(q, dor)); }   // woven along the thumb's own axis
        a.a.x += .85f * sstep(.30f, .95f, e.h.s / H.f[e.dig].sj[3]); } else if (e.dig == -2) a.a.x += .55f * sstep(H.wl - .040f, H.wl, e.ws), a.uv = {e.ws, atan2f(p.y, p.z) * .040f}; else { vec3 q = vabs(n); a.uv = q.z >= .8f * fmaxf2(q.x, q.y) ? v2(p.x, p.y) : (q.y >= q.x ? v2(p.x, p.z) : v2(p.z, p.y)); } return a; };
    sdfMesh(G.cloth, Xf{}, lo, hi, .00090f, [&](vec3 p) { return fmaxf2(handD(H, p), dot(p - cutP, H.F)); }, uvOf, 1.9f);
    // side strips of the fingers and the wrist bellows are the darker reinforcement cloth: split exactly on the seam
    splitRegion(G.cloth, 0, M_SUIT, M_SUIT_GREY, [&](vec3 p, vec3) {
        Eval e = evalHand(H, p, false); float g = .01f; if (e.dig >= 0) { const Digit& D = H.f[e.dig]; const Hit& h = e.h; float r = lerp(D.r0, D.r1, .5f), al = fabsf(h.l) + .25f; float a = (h.w - SEAM_HI) * r / al + .0011f, b = (SEAM_LO - h.w) * r / al + .0011f; g = fmaxf2(fmaxf2(a, b), (.3f - fabsf(h.l)) * r); g = fmaxf2(g, (D.thumb ? D.sRing : D.sj[0] + .0095f) - h.s); if (!D.thumb) g = fminf2(g, fmaxf2(fabsf(h.s - D.sj[1]) - .0112f, (SEAM_HI - .06f - h.w) * r));   // grey stretch panel over the joint
            }
        float bel = (H.wl - .0350f) - e.ws; if (e.dig < 0) g = fminf2(g, p.x < .02f ? bel : .01f); return g; });
    sdfMesh(G.trim, Xf{}, plo, phi, .00072f, [&](vec3 p) { return padsD(H, p, PADS_REST); }, [&](vec3 p, vec3 n) { SdfAttr a = uvOf(p, n); a.mat = M_GLOVE_PAD; a.a = {n.z > .25f && p.x < .112f ? .75f * sstep(.3f, .9f, n.z) : .45f, 1}; return a; }, 1.9f);
    sdfMesh(G.trim, Xf{}, v3(.052f, -.056f, -.010f), v3(.114f, .056f, .036f), .00046f, [&](vec3 p) { return padsD(H, p, PADS_GUARD); }, [&](vec3 p, vec3 n) { SdfAttr a = uvOf(p, n); a.mat = M_GLOVE_PAD; a.a = {n.z > .25f && p.x < .112f ? .75f * sstep(.3f, .9f, n.z) : .45f, 1}; return a; }, 1.9f);   // the guard is seen close up: finer mesh
    cullInside(G.trim, [&](vec3 p) { return handD(H, p) < -.0007f; }); dropCrumbs(G.trim, 420); cullInside(G.cloth, [&](vec3 p) { return padsD(H, p) < -.0009f; });
    Mesh& T = G.trim;
    {   // stitching beside the panel seams of the hand
        auto row = [&](std::vector<SP> L) { stitchLine(T, L, M_STRAP_GREY, .0031f, .0022f, .00032f); }; const vec3 c = v3(.0165f, 0, -.004f);
        for (float o : {-.0021f, .0021f}) { std::vector<SP> L; for (int i = 0; i <= 150; i++) { float a = TAU * i / 150; vec3 d = v3(0, cosf(a), sinf(a)); vec3 b = c + v3(o, 0, 0), h; d.x = .22f * d.z; b.x += .22f * b.z; d = normalize(d); bool ok = cast(H, b + d * .07f, -d, .07f, h, true); L.push_back({h, d, ok}); } row(L); }
        for (float sg : {-1.f, 1.f}) for (float o : {-.0021f, .0021f}) { std::vector<SP> L; for (int i = 0; i <= 26; i++) { float x = lerp(.0225f, .0560f, i / 26.f), y = sg * (.0150f + (x - .0165f) * .115f) + o; vec3 h; bool ok = cast(H, v3(x, y, .05f), v3(0, 0, -1), .06f, h, true); ok = ok && (x < .044f - .006f * (y < 0)) && evalHand(H, h, false).dig < 0 && fabsf(h.z - .0150f) < .0042f && axis(H.f[0], h).d > .0250f; L.push_back({h, v3(0, 0, 1), ok}); } row(L); }
        const Digit& D = H.f[0]; for (float o : {-.0020f, .0020f}) { std::vector<SP> L; vec3 q, t; D.c.atS(D.sRing + o, q, t); vec3 dor = cross(t, D.lat); for (int i = 0; i <= 64; i++) { float a = TAU * i / 64; vec3 d = dor * cosf(a) + D.lat * sinf(a), h; bool ok = cast(H, q + d * .024f, -d, .024f, h, true); ok = ok && fabsf(length(h - q) - .0135f) < .0020f; L.push_back({h, d, ok}); } row(L); }
        // the guard is sewn down through the groove behind its lip
        std::vector<SP> L; const int n = 220; vec2 cen = {knuckleLine(0) - .0115f, .0008f}; for (int i = 0; i <= n; i++) { float a = TAU * i / n; vec2 d = {cosf(a) * .5f, sinf(a)}; d = normalize(d); float lo2 = 0, hi2 = .070f; for (int k = 0; k < 18; k++) { float m = (lo2 + hi2) * .5f; vec2 q = cen + d * m; if (guardReg({q.x, q.y, 0}) < -.0031f) lo2 = m; else hi2 = m; } vec2 q = cen + d * lo2; float z = .045f; bool ok = false; for (int k = 0; k < 60 && z > -.004f; k++) { float v = padsD(H, {q.x, q.y, z}); if (v < 6e-5f) { ok = true; break; } z -= fmaxf2(v * .6f, 5e-5f); } vec3 p = {q.x, q.y, z}; const float e = .0006f; vec3 nn = normalize(v3(padsD(H, p + v3(e, 0, 0)) - padsD(H, p - v3(e, 0, 0)), padsD(H, p + v3(0, e, 0)) - padsD(H, p - v3(0, e, 0)), padsD(H, p + v3(0, 0, e)) - padsD(H, p - v3(0, 0, e)))); L.push_back({p, nn, ok}); } stitchLine(T, L, M_STRAP_GREY, .0030f, .0021f, .00030f);
    }
    // the cap is sewn to the cloth: a row of stitches follows its edge round every finger
    for (int i = 0; i < 5; i++) { const Digit& D = H.f[i]; std::vector<SP> L; for (int k = 0; k <= 72; k++) { float a = TAU * k / 72, w = cosf(a), l = sinf(a), x = D.sCap + .0062f * sstep(-.25f, .75f, w) - .0010f * sstep(0.f, -.9f, w) - .0021f; vec3 c, t; D.c.atS(x, c, t); vec3 u = cross(t, D.lat) * w + D.lat * l; Hit h{0, x, w, l, t}; vec3 q = c + u * radiusAt(D, h, true); for (int it = 0; it < 2; it++) q = q - u * clampf(handD(H, q), -.002f, .002f); SP sp{q, u, true}; sp.ok = handD(H, q + u * .0012f) > .0009f && (!H.obj || H.obj(q) > .0012f); L.push_back(sp); } stitchLine(T, L, M_STRAP_GREY, .0027f, .0019f, .00030f); }
    // and the gusset convolutes are quilted down along their roots
    for (int k = 0; k < 4; k++) { float x = H.wl - .0335f + k * .0100f - (k == 0 ? .0028f : 0.f); vec3 c, t; H.wc.atS(x, c, t); vec3 e1 = normalize(v3(0, 1, 0) - t * t.y), e2 = cross(t, e1); std::vector<SP> L; for (int i = 0; i <= 150; i++) { float a = TAU * i / 150; vec3 d = e1 * cosf(a) + e2 * sinf(a), h; bool ok = cast(H, c + d * .070f, -d, .070f, h, true); L.push_back({h, d, ok && x < H.wl - .0020f}); } stitchLine(T, L, k == 0 ? M_STRAP_GREY : M_SUIT, .0034f, .0024f, .00034f); }
    for (int i = 1; i < 5; i++) for (float o : {-.0133f, .0133f}) { const Digit& D = H.f[i]; std::vector<SP> L; vec3 c, t; D.c.atS(D.sj[1] + o, c, t); vec3 dor = cross(t, D.lat); for (int k = 0; k <= 26; k++) { float a = lerp(-1.05f, 1.05f, k / 26.f), w = cosf(a), l = sinf(a); vec3 u = dor * w + D.lat * l; Hit h{0, D.sj[1] + o, w, l, t}; vec3 q = c + u * radiusAt(D, h, true); for (int it = 0; it < 2; it++) q = q - u * clampf(handD(H, q), -.002f, .002f); SP sp{q, u, true}; sp.ok = handD(H, q + u * .0012f) > .0009f; L.push_back(sp); } stitchLine(T, L, M_STRAP_GREY, .0032f, .0021f, .00027f); }
    // stitching along the four seams of every digit
    for (int i = 0; i < 5; i++) for (float sd : {-1.f, 1.f}) for (float w0 : {SEAM_HI}) {
        const Digit& D = H.f[i]; std::vector<SP> L; for (float x = D.thumb ? D.sRing + .003f : D.sj[0] + .003f; x < D.sCap - .0030f; x += .0013f) {
            vec3 c, t; D.c.atS(x, c, t); vec3 dor = cross(t, D.lat); float l = sqrtf(1 - w0 * w0) * sd; vec3 u = dor * w0 + D.lat * l; Hit h{0, x, w0, l, t}; float r = radiusAt(D, h, true);
            vec3 q = c + u * r; for (int it = 0; it < 2; it++) q = q - u * clampf(handD(H, q), -.002f, .002f); SP sp{q, u, true}; sp.ok = handD(H, q + u * .0012f) > .0009f && (!H.obj || H.obj(q) > .0012f); L.push_back(sp); }
        stitchLine(T, L, M_STRAP_GREY, .0036f, .0022f, .00026f);
    }
}

// Flat webbing along a list of stations (left edge, right edge, normal), lying `lift` above them.
struct Station { vec3 a, b, n; };
void webbing(Mesh& m, const std::vector<Station>& S, float lift, float th, int mat, bool closed = false) {
    const int K = 12; const float px[K] = {-1, -.985f, -.93f, -.5f, 0, .5f, .93f, .985f, 1, .93f, 0, -.93f}, pz[K] = {.45f, .82f, 1, 1, 1, 1, 1, .82f, .45f, 0, 0, 0}; uint32_t base = (uint32_t)m.P.size(); float s = 0; int n = (int)S.size();
    for (int i = 0; i < n; i++) { if (i) s += length((S[i].a + S[i].b) - (S[i - 1].a + S[i - 1].b)) * .5f; vec3 mid = (S[i].a + S[i].b) * .5f, h = (S[i].b - S[i].a) * .5f, hn = normalize(h), nn = normalize(S[i].n - hn * dot(S[i].n, hn)); float hw = length(h);
        for (int k = 0; k < K; k++) { vec3 q = k < 2 ? -hn * .85f + nn * .4f : (k == 7 || k == 8 ? hn * .85f + nn * .4f : (k > 8 ? -nn : nn)); m.vert(mid + h * px[k] + nn * (lift + pz[k] * th), normalize(q), {s, px[k] * hw}, {fabsf(px[k]) > .97f ? .5f : 0.f, 0}); } }
    for (int i = 0; i + 1 < n; i++) for (int k = 0; k < K; k++) { uint32_t a = base + i * K + k, b = base + i * K + (k + 1) % K; vec3 fn = cross(m.P[b] - m.P[a], m.P[a + K] - m.P[a]); if (dot(fn, m.N[a] + m.N[b]) >= 0) m.quad(a, b, b + K, a + K, mat); else m.quad(a, a + K, b + K, b, mat); }
    if (!closed) for (int e = 0; e < 2; e++) { int i = e ? n - 1 : 0; vec3 out = normalize((S[i].a + S[i].b) - (S[e ? n - 2 : 1].a + S[e ? n - 2 : 1].b)); uint32_t c = (uint32_t)m.P.size(); for (int k = 0; k < K; k++) m.vert(m.P[base + i * K + k], out, m.UV[base + i * K + k], {.4f, 0}); for (int k = 1; k + 1 < K; k++) { vec3 fn = cross(m.P[c + k] - m.P[c], m.P[c + k + 1] - m.P[c]); if (dot(fn, out) >= 0) m.tri(c, c + k, c + k + 1, mat); else m.tri(c, c + k + 1, c + k, mat); } }
}
void wristStrap(const Hand& H, Mesh& T, float x0, float kz, float ky) {
    const float hw = .0062f; const int N = 150; std::vector<Station> st(N + 1); for (int i = 0; i < N; i++) { float a = -PI + TAU * i / N; vec3 d = v3(0, cosf(a), sinf(a)); vec3 e[4]; for (int k = 0; k < 4; k++) { vec3 o = v3(x0 + hw * (k / 1.5f - 1) + kz * d.z + ky * d.y, 0, -.003f); e[k] = o + d * .034f;
            // march to the cuff itself, without the thumb (which may stand up beside it), then out of any cloth that is still higher
            float t = .062f; for (int q = 0; q < 80 && t > .015f; q++) { float v = evalHand(H, o + d * t, false).cuff; if (v < 5e-5f) break; t -= v * .7f; } for (int q = 0; q < 12; q++) { float v = handD(H, o + d * t, true); if (v > 0 || q == 11) break; t += fminf2(-v + 5e-5f, .0010f); } e[k] = o + d * t; } float ra = dot(e[0], d), rb = dot(e[3], d), up = 0; for (int k = 0; k < 4; k++) up = fmaxf2(up, dot(e[k], d) - lerp(ra, rb, k / 3.f)); st[i].a = v3(e[0].x, 0, 0) + v3(0, e[0].y, e[0].z) + d * up; st[i].b = e[3] + d * up; st[i].n = d; }
    for (int pass = 0; pass < 6; pass++) { auto t = st; for (int i = 0; i < N; i++) { int p = (i + N - 1) % N, n = (i + 1) % N; st[i].a = (t[p].a + t[i].a * 2 + t[n].a) * .25f; st[i].b = (t[p].b + t[i].b * 2 + t[n].b) * .25f; } } st[N] = st[0]; webbing(T, st, -.0002f, .0016f, M_STRAP_GREY, true);
    auto at = [&](float a) { float x = (a + PI) / TAU * N; int i = std::clamp((int)x, 0, N - 1); float u = x - i; Station q; q.a = lerp(st[i].a, st[i + 1].a, u); q.b = lerp(st[i].b, st[i + 1].b, u); q.n = v3(0, cosf(a), sinf(a)); return q; }; const float R = .034f, ab = 58 * DEG;
    for (float w : {.12f, .88f}) { std::vector<SP> L; for (int i = 0; i <= 200; i++) { Station q = at(-PI + TAU * i / 200.f * .9999f); L.push_back({lerp(q.a, q.b, w) + q.n * .00142f, q.n}); } stitchLine(T, L, M_SUIT, .0032f, .0022f, .00030f); }
    auto lay = [&](float x0, float x1, int n, float w0, float th, int mat, float lift) { std::vector<Station> t; for (int i = 0; i <= n; i++) { Station q = at(ab - lerp(x0, x1, (float)i / n) / R); t.push_back({lerp(q.a, q.b, w0) + q.n * lift, lerp(q.a, q.b, 1 - w0) + q.n * lift, q.n}); } webbing(T, t, 0, th, mat); };
    lay(0, .0400f, 40, .03f, .0014f, M_STRAP_GREY, .0014f); lay(.0290f, .0415f, 14, .01f, .0024f, M_STRAP_ORANGE, .0015f);
    Station q = at(ab); vec3 tb = normalize(at(ab + .03f).a - at(ab - .03f).a); Pen g; g.m = &T; Pen b = g.at(xf_cols(tb, normalize(cross(q.n, tb)), q.n, (q.a + q.b) * .5f + q.n * .0014f)); fine(b.mt(M_ALU_DARK).at(0, 0, .0010f)).plate(rrect(.0150f, .0215f, .0028f), .0022f, .0006f, {rrect(.0056f, .0150f, .0012f)}); b.mt(M_STEEL).at(0, 0, .0016f).box(.0022f, .0160f, .0016f, .0006f);
    std::vector<SP> L; const vec2 c[5] = {{.0303f, .16f}, {.0402f, .16f}, {.0402f, .84f}, {.0303f, .84f}, {.0303f, .16f}}; for (int k = 0; k < 4; k++) for (int j = 0; j < 8; j++) { vec2 w = lerp(c[k], c[k + 1], j / 8.f); Station t = at(ab - w.x / R); L.push_back({lerp(t.a, t.b, w.y) + t.n * .0039f, t.n}); } stitchLine(T, L, M_SUIT, .0030f, .0021f, .00036f);
}
// Adjustment strap over the back of the hand: sewn anchor beside the thumb web, across the metacarpals, round the edge of the palm;
// ladder-lock buckle, and the free tail lying flat along the strap with a folded pull tab.
void handStrap(const Hand& H, Mesh& T) {
    Pen g; g.m = &T; const float hw = .0085f; auto dirAt = [](float a) { return v3(0, cosf(a), sinf(a)); };
    const float a0 = 33 * DEG, a1 = 176 * DEG; const int N = 104; std::vector<Station> st(N + 1);
    for (int i = 0; i <= N; i++) { float a = lerp(a0, a1, (float)i / N), xc = .0575f + .0045f * cosf(a); vec3 d = dirAt(a); vec3 e[5]; for (int k = 0; k < 5; k++) { vec3 o = v3(xc + hw * (k - 2) * .5f, 0, -.006f); if (!cast(H, o + d * .085f, -d, .085f, e[k])) e[k] = o; }
        // taut webbing: straight across, touching the highest point of the cloth under it
        float ra = dot(e[0], d), rb = dot(e[4], d), up = 0; for (int k = 0; k < 5; k++) up = fmaxf2(up, dot(e[k], d) - lerp(ra, rb, k * .25f)); st[i].a = v3(xc - hw, 0, -.006f) + d * (ra + .006f * d.z + up); st[i].b = v3(xc + hw, 0, -.006f) + d * (rb + .006f * d.z + up); st[i].n = d; }
    for (int pass = 0; pass < 10; pass++) { auto t = st; for (int i = 1; i < N; i++) { st[i].a = (t[i - 1].a + t[i].a * 2 + t[i + 1].a) * .25f; st[i].b = (t[i - 1].b + t[i].b * 2 + t[i + 1].b) * .25f; } }
    std::vector<float> arc(N + 1, 0); auto C = [&](int i) { return (st[i].a + st[i].b) * .5f; }; for (int i = 1; i <= N; i++) arc[i] = arc[i - 1] + length(C(i) - C(i - 1));
    for (int i = 0; i <= N; i++) { vec3 t = normalize(C(std::min(N, i + 1)) - C(std::max(0, i - 1))), x = normalize(st[i].b - st[i].a), n = cross(x, t); st[i].n = dot(n, st[i].n) < 0 ? -n : n; }
    auto at = [&](float s) { int i = 0; while (i + 1 < N && arc[i + 1] < s) i++; float u = clampf((s - arc[i]) / (arc[i + 1] - arc[i]), -1, 2); Station q; q.a = lerp(st[i].a, st[i + 1].a, u); q.b = lerp(st[i].b, st[i + 1].b, u); q.n = normalize(lerp(st[i].n, st[i + 1].n, saturate(u))); return q; };
    webbing(T, st, .0002f, .0015f, M_STRAP_GREY); const float top = .0017f, Ltot = arc[N];
    auto rowAt = [&](float s, float x, float z) { Station q = at(s); return SP{lerp(q.a, q.b, .5f + x / (2 * hw)) + q.n * z, q.n}; };
    for (float x : {-.0068f, .0068f}) { std::vector<SP> L; for (float s = .0125f; s < Ltot - .0125f; s += .0015f) L.push_back(rowAt(s, x, top - .0001f)); stitchLine(T, L, M_STRAP_ORANGE); }
    { std::vector<SP> L; const vec2 q[8] = {{.0018f, -.0066f}, {.0112f, -.0066f}, {.0112f, .0066f}, {.0018f, .0066f}, {.0018f, -.0066f}, {.0112f, .0066f}, {.0112f, -.0066f}, {.0018f, .0066f}}; for (int k = 0; k < 7; k++) for (int j = 0; j < 8; j++) { vec2 w = lerp(q[k], q[k + 1], j / 8.f); L.push_back(rowAt(w.x, w.y, top - .00005f)); } stitchLine(T, L, M_STRAP_ORANGE, .0036f, .0028f, .00052f); std::vector<SP> L2; for (int k = 0; k < 7; k++) for (int j = 0; j < 8; j++) { vec2 w = lerp(q[k], q[k + 1], j / 8.f); L2.push_back(rowAt(Ltot - w.x, w.y, top - .0001f)); } stitchLine(T, L2, M_STRAP_ORANGE); }   // box-X that anchors the strap at both ends
    // buckle
    float sb = Ltot * .64f; Station q = at(sb); vec3 tb = normalize(C((int)(N * .64f) + 2) - C((int)(N * .64f) - 2)); Pen b = g.at(xf_cols(tb, normalize(cross(q.n, tb)), q.n, (q.a + q.b) * .5f + q.n * top));
    fine(b.mt(M_ALU_DARK).at(0, 0, .0006f)).plate(rrect(.0225f, .0250f, .0030f), .0020f, .0006f, {movePoly(rrect(.0046f, .0182f, .0012f), {-.0062f, 0}), movePoly(rrect(.0046f, .0182f, .0012f), {.0062f, 0})});
    b.mt(M_ALU_DARK).at(0, 0, .0017f).box(.0052f, .0186f, .0014f, .0005f); for (int k = -3; k <= 3; k++) b.mt(M_ALU_DARK).at(-.0001f, k * .0025f, .0025f).box(.0040f, .0011f, .0010f, .0003f);
    // tail: up over the centre bar, down, then flat on the strap back towards the thumb
    std::vector<Station> tail; const float tl = .0320f; for (int i = 0; i <= 40; i++) { float u = i / 40.f, x = lerp(.0040f, tl, u), z = top + .00005f + .0017f * sstep(.0036f, .0060f, x) * sstep(.0175f, .0122f, x); Station w = at(sb - x); tail.push_back({lerp(w.a, w.b, .03f) + w.n * z, lerp(w.a, w.b, .97f) + w.n * z, w.n}); } webbing(T, tail, 0, .0013f, M_STRAP_GREY);
    std::vector<Station> tab; for (int i = 0; i <= 14; i++) { float x = lerp(tl - .0125f, tl + .0010f, i / 14.f); Station w = at(sb - x); float e = fminf2((float)i, 14.f - i), z = top + .0001f - .0006f * sstep(1.5f, 0.f, e); tab.push_back({lerp(w.a, w.b, .015f) + w.n * z, lerp(w.a, w.b, .985f) + w.n * z, w.n}); } webbing(T, tab, 0, .0027f, M_STRAP_ORANGE);
    { std::vector<SP> L; const vec2 c[5] = {{tl - .0105f, -.0062f}, {tl - .0010f, -.0062f}, {tl - .0010f, .0062f}, {tl - .0105f, .0062f}, {tl - .0105f, -.0062f}}; for (int k = 0; k < 4; k++) for (int j = 0; j < 8; j++) { vec2 w = lerp(c[k], c[k + 1], j / 8.f); L.push_back(rowAt(sb - w.x, w.y, top + .0027f)); } stitchLine(T, L, M_STRAP_GREY, .0026f, .0018f, .0003f); }
}

// ------------------------------------------------------------------------------------------------ wrist disconnect
// Local frame: +Z towards the elbow, z = 0 at the glove side face; +X = the side the wearer sees.
constexpr float RING_LEN = .0375f, RING_OUT = .0520f;
// Turned ring whose arrises are rubbed bright for about a millimetre.
void wornLathe(const Pen& g, const std::vector<vec2>& p, float bevel, int n, float worn = .0011f) { g.latheP(prof(p, bevel, false, 28.f, 2, worn), n); }
void wristRing(const Pen& g, uint32_t seed, bool mirror) {
    const float R = .0505f; const int n = 128;
    // glove-side: cloth clamp band with a worm-screw housing
    g.mt(M_STEEL).lathe({{.0430f, -.0052f}, {.0472f, -.0052f}, {.0472f, .0016f}, {.0430f, .0016f}}, .0006f, n);
    for (int s = 0; s < 1; s++) { Pen q = g.at(Rz(118)).at(.0484f, 0, -.0018f).at(Ry(90)); q.mt(M_STEEL).at(0, 0, 0).box(.0076f, .0150f, .0040f, .0010f); q.mt(M_STEEL_DARK).at(0, .0085f, .0002f).at(Rx(-90)).cyl(.0027f, .0045f, .0005f, 20); q.mt(M_STEEL_DARK).at(0, .0108f, .0002f).box(.0044f, .0006f, .0010f, .0002f); }
    // glove half ring: stepped, with a scalloped grip edge
    { const int N = 160; auto prof1 = std::vector<vec2>{{.0425f, .0018f}, {.0486f, .0018f}, {.0502f, .0030f}, {R, .0042f}, {R, .0118f}, {.0496f, .0128f}, {.0465f, .0128f}, {.0465f, .0140f}, {.0425f, .0140f}}; wornLathe(g.mt(M_ALU_DARK), prof1, .0004f, N);
      for (int k = 0; k < 24; k++) if (k % 6 != 5) { Pen q = g.at(Rz(k * 15.f + 4)).at(R + .0002f, 0, .0072f).at(Ry(90)); q.mt(M_ALU_DARK).plate(rrect(.0056f, .0086f, .0012f), .0012f, .0004f); for (int b = -2; b <= 2; b++) q.mt(M_ALU_DARK).at(0, b * .0015f, .0008f).box(.0044f, .0007f, .0010f, .0003f); } }   // ribbed lands for a gloved grip
    // bearing gap: race and balls glimpsed between the halves
    g.mt(M_STEEL).lathe({{.0440f, .0136f}, {.0470f, .0136f}, {.0470f, .0166f}, {.0440f, .0166f}}, .0002f, n); for (int k = 0; k < 60; k++) g.mt(M_STEEL).at(Rz(k * 6.f)).at(.0474f, 0, .0151f).sphere(.0011f, 10);
    // thin orange-anodised lock ring with grip flats and two thumb tabs
    { std::vector<vec2> p{{.0450f, .0164f}, {.0512f, .0164f}, {.0520f, .0172f}, {.0520f, .0206f}, {.0512f, .0214f}, {.0450f, .0214f}}; wornLathe(g.mt(M_ANOD_ORANGE), p, .0004f, n, .0014f); for (float a : {28.f, 208.f}) { Pen q = g.at(Rz(a)); for (float da : {-7.f, 0.f, 7.f}) q.mt(M_ANOD_ORANGE).at(Rz(da)).at(.0531f, 0, .0189f).at(Ry(90)).box(.0046f, .0062f, .0030f, .0009f, 2); for (int k = -4; k <= 4; k++) q.mt(M_STEEL_DARK).at(Rz(k * 2.3f)).at(.0546f, 0, .0189f).box(.0006f, .0008f, .0036f, .0002f); } }
    // suit half ring: bolted, engraved with index marks, two spring-loaded release pawls
    { std::vector<vec2> p{{.0425f, .0222f}, {.0498f, .0222f}, {.0510f, .0234f}, {.0510f, .0336f}, {.0500f, .0346f}, {.0425f, .0346f}}; wornLathe(g.mt(M_ALU_DARK), p, .0004f, n); g.mt(M_RUBBER_BLACK).lathe({{.0440f, .0212f}, {.0492f, .0212f}, {.0492f, .0224f}, {.0440f, .0224f}}, .0002f, n);
      for (int k = 0; k < 12; k++) { if (k == 1 || k == 7) continue; Pen q = g.at(Rz(k * 30.f + 13)).at(.0507f, 0, .0300f).at(Ry(90)); q.mt(M_STEEL_DARK).at(0, 0, 0).ring(.0030f, .0016f, .0008f, .0002f, 24); screwSocket(q.at(0, 0, -.0014f), .0024f, M_STEEL); }
      for (float a : {43.f, 223.f}) { Pen q = g.at(Rz(a)).at(.0508f, 0, .0284f).at(Ry(90)); fine(q.mt(M_ALU_DARK).at(0, 0, .0010f)).plate(rrect(.0100f, .0190f, .0025f), .0034f, .0008f, {rrect(.0058f, .0118f, .0016f)}); q.mt(M_ANOD_ORANGE).at(-.0002f, 0, .0014f).box(.0050f, .0110f, .0040f, .0009f, 2); for (int k = -3; k <= 3; k++) q.mt(M_ANOD_ORANGE).at(-.0002f, k * .0014f, .0036f).box(.0044f, .0006f, .0005f, .0002f); }
      // engraved index scale: every 5 degrees on the visible half, numbered each 30
      for (int k = -14; k <= 14; k++) { float len = k % 6 == 0 ? .0034f : (k % 3 == 0 ? .0026f : .0016f); Pen q = g.at(Rz(k * 5.f)).at(.05102f, 0, .0236f + len * .5f + .0002f).at(Ry(90)); if (k > 5 && k < 13) continue; q.mt(M_PLASTIC_WHITE).at(0, 0, .00006f).face(rrect(len, k % 6 == 0 ? .00055f : .00035f, .0001f)); }
      for (int k = -2; k <= 0; k++) { Pen q = g.at(Rz(k * 30.f)).at(.05102f, 0, .0300f).at(Ry(90)).at(Rz(90)); if (mirror) q = q.at(S(-1, 1, 1)); char s[8]; snprintf(s, 8, "%d", std::abs(k) * 30); (void)q; q.mt(M_PLASTIC_WHITE).text(s, .0022f, 0, .17f, 1.f, .00010f); } }
    // sleeve clamp band
    g.mt(M_STEEL).lathe({{.0430f, .0344f}, {.0502f, .0344f}, {.0502f, .0366f}, {.0512f, .0372f}, {.0512f, .0412f}, {.0430f, .0412f}}, .0006f, n);
    { const std::string id = "TUG 9  SZ L-R  P/N 0417-22  LUBE 180 D"; float a = -112; for (char ch : id) { Pen q = g.at(Rz(a)).at(.0470f, 0, .04122f).at(Rz(90)); if (mirror) q = q.at(S(-1, 1, 1)); if (ch != ' ') q.mt(M_PLASTIC_BLACK).text(std::string(1, ch), .0024f, -1, .13f, 1.f, .00015f); a += (ch == ' ' ? .0011f : textWidth(std::string(1, ch)) * .0024f + .0007f) / .0470f / DEG; } }   // stamped round the flange
    for (float a : {150.f}) { Pen q = g.at(Rz(a)).at(.0524f, 0, .0392f).at(Ry(90)); q.mt(M_STEEL).box(.0066f, .0170f, .0044f, .0010f); q.mt(M_STEEL_DARK).at(0, .0095f, .0004f).at(Rx(-90)).cyl(.0025f, .0045f, .0005f, 20); }
}

// ------------------------------------------------------------------------------------------------ sleeve
struct Fold { float a, s, c, n, len, w, h, bend; };
struct Sleeve {
    static constexpr int NA = 352, NS = 420;           // height grid: about 1 x 1.15 mm, low-passed so that no crest is sharper than the mesh can carry
    vec3 o, F, U, V; float s0 = .0385f, s1 = .515f; std::vector<Fold> folds; uint32_t seed = 1; bool left = false; float aSeam = -1.9f; float bandA = .1050f, bandB = .1500f, strapS = .2250f; std::vector<float> grid;
    struct Flat { float a, s, ra, rs; }; std::vector<Flat> flats;
    float base(float s) const { float r = lerp(.0447f, .0528f, sstep(.036f, .120f, s)); r = lerp(r, .0570f, sstep(.12f, .26f, s)); r = lerp(r, .0605f, sstep(.36f, .46f, s)); return r; }
    float panelS(float a) const { return .4120f + .0070f * sinf(a + 2.1f); }                                     // seam that joins the upper-arm panel
    float strapC(float a) const { return strapS + .0024f * sinf(a + .8f) + .0011f * sinf(2 * a); }              // the strap never sits quite square
    vec3 centre(float s) const { float k = fmaxf2(0.f, s - .275f), bend = k < .07f ? k * k / .14f : k - .035f; return o + F * s + U * (-.008f * sqr(sstep(.05f, .40f, s)) - .24f * bend) + V * (.005f * sinf(s * 9.f) * sstep(.05f, .3f, s)); }
    static float wrap(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }
    // Heavy coated canvas: a few big folds with rounded crests and broad flat facets between them, small puckers only where the cloth is sewn or strapped.
    float raw(float a, float s, float& crispOut) const {
        float crisp = 0;
        float R = base(s), h = 0, val = 0, stiff = 1; for (auto& f : flats) { float da = fabsf(wrap(a - f.a)) * R / f.ra, ds = fabsf(s - f.s) / f.rs; float d = powf(powf(da, 4) + powf(ds, 4), .25f); stiff = fminf2(stiff, sstep(.92f, 1.55f, d)); }
        float ca = cosf(a) * R, sa = sinf(a) * R; float n1 = gnoise(v3(ca * 24, sa * 24, s * 19 + seed * 7.3f)), n3 = gnoise(v3(ca * 13, sa * 13, s * 10 + seed * 5.1f)), n4 = gnoise(v3(ca * 14 + 9, sa * 14, s * 11 - seed * 2.1f));
        for (auto& f : folds) {   // a fold is a long roll of cloth: broad, round, one side steeper, dying out at both ends
            float du = wrap(a - f.a) * .057f, ds = s - f.s, x = du * f.c + ds * f.n; if (fabsf(x) > f.len) continue; float y = -du * f.n + ds * f.c + f.bend * x * x; if (fabsf(y) > f.w * 4) continue;
            float tp = 1 - sqr(x / f.len); tp = powf(tp, .85f); float w = f.w * (.62f + .30f * tp) * (1 + .20f * n1), yy = y / w; float v = f.h * tp * (1 + .30f * n3) * expf(-powf(fabsf(yy) * (yy > 0 ? 1.25f : .78f), 1.65f)); h = -smin(-h, -v, .0024f); val = fmaxf2(val, .40f * f.h * tp * bell(y / (w * 2.3f))); }
        {   // small sharp creases and a rumpled surface, 5 to 15 mm apart: what makes it cloth from across the room
            float q1 = 1 - fabsf(gnoise(v3(ca * 46 + s * 22, sa * 46 - s * 17, s * 58 + seed * 4.1f))), q2 = 1 - fabsf(gnoise(v3(ca * 74 - s * 30, sa * 74, s * 66 + 7 + seed))), where = sstep(-.45f, .30f, n1 + .3f * n4); q1 *= q1; q2 *= q2; crisp += (.0011f * (q1 * q1 * q1 - .22f) + .0007f * (q2 * q2 - .30f)) * (.35f + .65f * where); }
        h += -val + .0022f * n3 + .0010f * n1; { float q = 1 - fabsf(gnoise(v3(ca * 19 + s * 11, sa * 19 - s * 8, s * 17 + seed * 2.7f))); h += .0009f * (q * q * q - .42f) + .00030f * gnoise(v3(ca * 60, sa * 60, s * 50)); }   // slack between the rolls, old creases
        float band = sstep(bandA - .008f, bandA + .002f, s) * sstep(bandB + .021f, bandB + .010f, s); h *= 1 - .14f * band; h *= lerp(left ? .17f : .06f, 1.f, stiff);
        // puckers beside the sewn edges
        for (float q : {bandA - .0085f, bandB + .0205f}) h += .00075f * sinf(a * 27 + 5 * n3 + 2 * n1) * bell((s - q) / .0052f) * stiff;
        { float v = s - panelS(a); h += .0012f * bell((fabsf(v) - .0085f) / .0050f) * sinf(a * 27 + 3 * n1) - .0010f * bell(v / .012f); }
        float u = wrap(a - aSeam) * R; h += .0011f * bell((fabsf(u) - .0085f) / .0050f) * sinf(s * TAU / .0135f + 2.5f * n1) * sstep(.05f, .07f, s);
        // gathers where the cloth is clamped into the ring and into the upper-arm bearing
        for (int e = 0; e < 2; e++) { float g = e ? sstep(s1 - .040f, s1 - .008f, s) : sstep(.072f, .040f, s); h = lerp(h, h * .10f, g) + g * .0012f * sinf(a * 22 + 1.5f * n1); }
        // cinched flat under the adjustment strap, bulging over its edges
        float d = fabsf(s - strapC(a)), k = sstep(.0105f, .0230f, d), swell = .75f + .45f * n3 + .30f * sinf(a * 5 + seed) * (s < strapS ? 1.f : -1.f); h = lerp(-.0058f + .0012f * n3 + .0005f * n1, h, k) + .0044f * bell((d - .0225f) / .0092f) * swell * lerp(.35f, 1.f, stiff) + .0013f * sinf(a * 13 + 4 * n3) * bell((d - .0170f) / .0060f) * lerp(.2f, 1.f, stiff);
        crispOut = crisp * stiff * k * (1 - .30f * band) * sstep(.056f, .076f, s) * sstep(s1 - .010f, s1 - .045f, s); return h; }
    void bake() {
        grid.assign(NA * (NS + 1), 0); std::vector<float> cr(grid.size()); parallelFor(NS + 1, [&](int j) { for (int i = 0; i < NA; i++) grid[j * NA + i] = raw(-PI + TAU * i / NA, lerp(s0, s1, (float)j / NS), cr[j * NA + i]); });
        std::vector<float> t(grid.size()); for (int pass = 0; pass < 5; pass++) { if (pass == 4) for (size_t i = 0; i < grid.size(); i++) grid[i] += cr[i];   // creases only get the last, single pass
            for (int j = 0; j <= NS; j++) for (int i = 0; i < NA; i++) t[j * NA + i] = (grid[j * NA + (i + NA - 1) % NA] + 2 * grid[j * NA + i] + grid[j * NA + (i + 1) % NA]) * .25f; for (int j = 0; j <= NS; j++) for (int i = 0; i < NA; i++) grid[j * NA + i] = (t[std::max(0, j - 1) * NA + i] + 2 * t[j * NA + i] + t[std::min(NS, j + 1) * NA + i]) * .25f; } }
    float height(float a, float s) const {
        float x = (wrap(a) + PI) / TAU * NA, y = clampf((s - s0) / (s1 - s0), 0, .99999f) * NS; int i = (int)floorf(x), j = (int)y; float fx = x - i, fy = y - j; i = ((i % NA) + NA) % NA; int i1 = (i + 1) % NA;
        float h = lerp(lerp(grid[j * NA + i], grid[j * NA + i1], fx), lerp(grid[(j + 1) * NA + i], grid[(j + 1) * NA + i1], fx), fy); float u = wrap(a - aSeam) * base(s), v = s - panelS(a); float u2 = wrap(a - aSeam - 2.55f) * base(s), l2 = sstep(.0056f, .0040f, fabsf(u2)) * sstep(strapS + .012f, strapS + .016f, s); return h + .0011f * fmaxf2(l2, fmaxf2(sstep(.0056f, .0040f, fabsf(u)), sstep(.0056f, .0040f, fabsf(v)))); }   // flat-felled seam lap
    vec3 radial(float a) const { return U * cosf(a) + V * sinf(a); }
    // Folds roll over: the higher the cloth stands, the further it leans, towards the strap from both sides, so crests hang over the valley beside them.
    vec3 at(float a, float s, float lift = 0) const { float h = height(a, s), c = strapC(a), side = s < c ? sstep(.010f, .045f, c - s) : -sstep(.010f, .045f, s - c); float lean = side * .55f * fmaxf2(0.f, h - .0015f) * sstep(.050f, .075f, s) * sstep(s1 - .012f, s1 - .045f, s); return centre(s + lean) + radial(a) * (base(s) + h + lift); }
    vec3 normal(float a, float s, float e = .0022f) const { float da = e / .057f; vec3 n = cross(at(a + da, s) - at(a - da, s), at(a, s - e) - at(a, s + e)); return normalize(n); }
    Xf frameAt(float a, float s, float lift) const { vec3 n = normal(a, s, .006f), y = -F; vec3 x = normalize(cross(y, n)); return xf_cols(x, cross(n, x), n, at(a, s, lift)); }   // x = along the circumference, y = towards the hand
};
void foldSet(Sleeve& S, uint32_t seed) {
    Rng r(seed * 97 + 5); auto add = [&](float a, float s, float deg, float len, float w, float h, float bend) { S.folds.push_back({a, s, cosf(deg * DEG), sinf(deg * DEG), len, w, h, bend}); };
    // behind the ring: a few soft diagonal rolls where the cuff is pushed back
    for (int i = 0; i < 5; i++) add(-PI + (i + r.r(-.3f, .3f)) * TAU / 5, r.r(.074f, .094f), (i % 3 ? 1 : -1) * r.r(14, 38), r.r(.050f, .080f), r.r(.0080f, .0105f), r.r(.0060f, .0090f), r.r(-3, 3));
    // forearm: slack drapes
    for (int i = 0; i < 4; i++) add(-PI + (i + r.r(-.35f, .35f)) * TAU / 4, r.r(.165f, .205f), (r.p(.6f) ? 1 : -1) * r.r(25, 55), r.r(.060f, .090f), r.r(.0085f, .0115f), r.r(.0060f, .0090f), r.r(-3, 3));
    // elbow: a stack of deep rolls across the inside of the bend, each reaching round most of the arm and fading on the outside
    const float at[5] = {.262f, .289f, .318f, .345f, .374f}, hh[5] = {.0085f, .0125f, .0140f, .0115f, .0080f}; for (int k = 0; k < 5; k++) { float a = PI + r.r(-.35f, .35f); add(Sleeve::wrap(a), at[k] + r.r(-.004f, .004f), (k & 1 ? 1 : -1) * r.r(3, 13), r.r(.125f, .165f), r.r(.0088f, .0110f), hh[k] * r.r(.92f, 1.12f), r.r(-1.1f, 1.1f)); }
    for (int k = 0; k < 4; k++) add((k & 1 ? 1 : -1) * r.r(.35f, 1.5f), .276f + k * .034f + r.r(-.006f, .006f), (k & 1 ? -1 : 1) * r.r(24, 48), r.r(.095f, .130f), r.r(.0085f, .0110f), r.r(.0085f, .0120f), r.r(-2, 2));   // long pulls running off the elbow
    // upper arm: long drapes hanging from the elbow
    for (int i = 0; i < 3; i++) add(-PI + (i + r.r(-.3f, .3f)) * TAU / 3, r.r(.420f, .455f), (i & 1 ? 1 : -1) * r.r(42, 64), r.r(.100f, .140f), r.r(.0095f, .0125f), r.r(.0085f, .0120f), r.r(-3, 3));
}
// Regular grid with smooth normals; every quad is split along the diagonal that runs with the fold, so crests do not zig-zag.
void gridMesh(Mesh& m, int nu, int nv, const std::vector<vec3>& P, int mat, vec2 uv, bool wrapU, const std::function<float(int, int)>& dirt = nullptr) {
    auto id = [&](int i, int j) { return j * (nu + 1) + i; }; std::vector<vec3> N(P.size()); for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { int i0 = i > 0 ? i - 1 : (wrapU ? nu - 1 : 0), i1 = i < nu ? i + 1 : (wrapU ? 1 : nu); N[id(i, j)] = normalize(cross(P[id(i1, j)] - P[id(i0, j)], P[id(i, std::min(nv, j + 1))] - P[id(i, std::max(0, j - 1))])); }
    uint32_t b = (uint32_t)m.P.size(); for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) m.vert(P[id(i, j)], N[id(i, j)], {uv.x * i / nu, uv.y * j / nv}, {dirt ? dirt(i, j) : 0.f, 0});
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t q[4] = {(uint32_t)id(i, j), (uint32_t)id(i + 1, j), (uint32_t)id(i + 1, j + 1), (uint32_t)id(i, j + 1)}; if (dot(N[q[0]], N[q[2]]) >= dot(N[q[1]], N[q[3]])) m.quad(b + q[0], b + q[1], b + q[2], b + q[3], mat); else m.quad(b + q[1], b + q[2], b + q[3], b + q[0], mat); }
}
// Splits long triangles so that flat prints can bend with the cloth.
void tess(Mesh& m, float maxLen) {
    for (size_t t = 0; t < m.M.size(); t++) for (int guard = 0; guard < 12; guard++) { uint32_t v[3] = {m.I[3 * t], m.I[3 * t + 1], m.I[3 * t + 2]}; int k = 0; float L = 0; for (int e = 0; e < 3; e++) { float l = length(m.P[v[e]] - m.P[v[(e + 1) % 3]]); if (l > L) { L = l; k = e; } } if (L <= maxLen) break;
        uint32_t a = v[k], b = v[(k + 1) % 3], c = v[(k + 2) % 3]; uint32_t n = m.vert((m.P[a] + m.P[b]) * .5f, normalize(m.N[a] + m.N[b]), (m.UV[a] + m.UV[b]) * .5f, (m.A[a] + m.A[b]) * .5f); m.I[3 * t] = a; m.I[3 * t + 1] = n; m.I[3 * t + 2] = c; m.tri(n, b, c, m.M[t]); }
}
// Takes a flat mesh drawn in the XY plane (x right, y up, z out) and lays it on the sleeve so it reads with "up" towards the hand.
void conform(const Sleeve& S, Mesh& out, Mesh f, float a0, float s0, float lift, float rotDeg = 0) {
    tess(f, .0030f); uint32_t b = (uint32_t)out.P.size(); float c = cosf(rotDeg * DEG), q = sinf(rotDeg * DEG), R = S.base(s0) + S.height(a0, s0), mx = S.left ? -1.f : 1.f;
    for (size_t i = 0; i < f.P.size(); i++) { vec3 p = f.P[i], n = f.N[i]; p = v3(p.x * c - p.y * q, p.x * q + p.y * c, p.z); n = v3(n.x * c - n.y * q, n.x * q + n.y * c, n.z); p.x *= mx; n.x *= mx; float a = a0 + p.x / R, s = s0 - p.y; vec3 nn = S.normal(a, s, .004f), x = normalize(cross(-S.F, nn)), y = cross(nn, x);
        out.vert(S.at(a, s) + S.radial(a) * (p.z + lift), normalize(x * n.x + y * n.y + nn * n.z), f.UV[i], f.A[i]); }
    for (size_t t = 0; t < f.M.size(); t++) { uint32_t i = f.I[3 * t] + b, j = f.I[3 * t + 1] + b, k = f.I[3 * t + 2] + b; if (S.left) std::swap(j, k); out.tri(i, j, k, f.M[t]); }
}
// dense flat cloth sheet with thickness, for patches/pockets that must follow the sleeve
// Lifts a flat mesh by a height field; long prints are split first so they bend with it.
void relief(Mesh& m, const std::function<float(float, float)>& f) { tess(m, .0030f); for (auto& p : m.P) p.z += f(p.x, p.y); std::vector<vec3> N(m.P.size(), v3(0)); for (size_t i = 0; i < m.P.size(); i++) { const float e = .0008f; float x = m.P[i].x, y = m.P[i].y, gx = (f(x + e, y) - f(x - e, y)) / (2 * e), gy = (f(x, y + e) - f(x, y - e)) / (2 * e); m.N[i] = normalize(m.N[i] - v3(gx, gy, 0) * fmaxf2(m.N[i].z, 0.f)); } }
void sheet(Mesh& m, float w, float h, float r, float th, int mat, float puff = 0) {
    int nx = std::max(4, (int)(w / .0020f)), ny = std::max(4, (int)(h / .0020f)); Pen g; g.m = &m; g.mat = mat;
    // rows and columns outside the sheet run down the rounded edge to just below the cloth
    g.patch(nx + 6, ny + 6, [&](float u, float v) { const float IN[3] = {0, 0, .0003f}, Z[3] = {-.0008f, .55f, .90f}; auto k = [&](float t, int n, float L, float& z, float& in) { float x = t * (n + 6) - 3; z = 1; in = 0; if (x < 0) { int q = 3 + (int)floorf(x + .5f); q = std::clamp(q, 0, 2); z = Z[q]; in = IN[q]; x = 0; } else if (x > n) { int q = 3 - (int)floorf(x - n + .5f); q = std::clamp(q, 0, 2); z = Z[q]; in = IN[q]; x = (float)n; } else in = .0008f; return (x / n - .5f) * (L - 2 * in); };
        float zu, zv, iu, iv; float x = k(u, nx, w, zu, iu), y = k(v, ny, h, zv, iv); vec2 q = {fabsf(x) - w * .5f + r, fabsf(y) - h * .5f + r}; if (q.x > 0 && q.y > 0) { float l = std::max(q.x, q.y), e = length(q); if (e > 1e-6f) { x = signf(x) * (w * .5f - r + q.x * l / e); y = signf(y) * (h * .5f - r + q.y * l / e); } }
        float edge = fminf2(zu, zv), d = fminf2(w * .5f - fabsf(x), h * .5f - fabsf(y)); float z = edge < 0 ? edge : edge * th; return v3(x, y, z + (edge > .95f ? puff * saturate(d / .012f) * (2 - saturate(d / .012f)) : 0.f)); }, {w, h});
}
void outlineStitch(const Sleeve& S, Mesh& out, float w, float h, float inset, float a0, float s0, float lift, int mat, float rot = 0, const std::function<float(float, float)>& up = nullptr) {
    std::vector<SP> L; float R = S.base(s0) + S.height(a0, s0), mx = S.left ? -1.f : 1.f, c = cosf(rot * DEG), q = sinf(rot * DEG); Poly p = rrect(w - 2 * inset, h - 2 * inset, .003f); Path r = resample(to3(p), .0015f, true); r.push_back(r[0]);
    for (auto& v : r) { vec2 k = {(v.x * c - v.y * q) * mx, v.x * q + v.y * c}; float a = a0 + k.x / R, s = s0 - k.y; vec3 n = S.normal(a, s, .004f); L.push_back({S.at(a, s) + S.radial(a) * (lift + (up ? up(v.x, v.y) : 0.f)), n}); } stitchLine(out, L, mat, .0031f, .0022f, .00033f);
}
void buildSleeve(Sleeve& S, Mesh& out) {
    S.bake(); Pen g; g.m = &out; const int nu = 292, nv = 344; std::vector<vec3> P((nu + 1) * (nv + 1)); auto ang = [&](int i) { return -PI + TAU * (i % nu) / nu; };
    parallelFor(nv + 1, [&](int j) { for (int i = 0; i <= nu; i++) P[j * (nu + 1) + i] = S.at(ang(i), lerp(S.s1, S.s0, (float)j / nv)); }); gridMesh(out, nu, nv, P, M_SUIT, {.36f, S.s1 - S.s0}, true, [&](int i, int j) { float s = lerp(S.s1, S.s0, (float)j / nv), a = ang(i), n = gnoise(v3(cosf(a) * 2.1f, sinf(a) * 2.1f, s * 34)), n2 = gnoise(v3(cosf(a) * 5, sinf(a) * 5, s * 90)); float smear = saturate(.80f + .55f * n + .35f * n2);   // rubbed-in dirt: cuff, underside of the elbow, strap edges, and where the arm rests on things
        return saturate((.62f * bell((s - .043f) / .022f) + 1.35f * bell((s - .325f) / .055f) * (.55f + .45f * cosf(a - 2.4f)) + .55f * sstep(.1f, .9f, cosf(a - 2.6f)) * sstep(.17f, .25f, s)) * smear + .75f * bell((fabsf(s - S.strapS) - .0125f) / .0060f) + .45f * bell((s - S.bandB - .016f) / .006f)); });
    // orange band and grey stripe: separate strips lapped over the sleeve with turned, rounded edges, a constant thickness above the folded cloth
    auto band = [&](float a, float b, float th, int mat) { int m = std::max(6, (int)((b - a) / .0014f)); std::vector<vec3> Q((nu + 1) * (m + 7)); const float Z[3] = {-.8f, .55f, .92f}, in[3] = {0, 0, .0003f}; parallelFor(m + 7, [&](int j) { float x, z = 1; if (j < 3) { x = b - in[j]; z = Z[j]; } else if (j > m + 3) { x = a + in[m + 6 - j]; z = Z[m + 6 - j]; } else x = lerp(b - .0009f, a + .0009f, (float)(j - 3) / m); for (int i = 0; i <= nu; i++) Q[j * (nu + 1) + i] = S.at(ang(i), x, z * th); }); gridMesh(out, nu, m + 6, Q, mat, {.36f, b - a}, true, [&](int i, int j) { float a1 = ang(i), v = (float)j / (m + 6), n = gnoise(v3(cosf(a1) * 2.6f, sinf(a1) * 2.6f, v * 1.6f + 3)), n2 = gnoise(v3(cosf(a1) * 9, sinf(a1) * 9, v * 6)); return saturate(.60f * saturate(.35f + 1.5f * n + .6f * n2) + .55f * (bell(v / .10f) + bell((1 - v) / .10f)) * (.7f + .5f * n2)); }); };
    band(S.bandA, S.bandB, .0013f, M_SUIT_ORANGE); band(S.bandB + .0052f, S.bandB + .0122f, .0010f, M_SUIT_GREY);
    for (float s : {S.bandA + .0056f, S.bandB - .0056f}) { std::vector<SP> L; for (int i = 0; i <= 420; i++) { float a = -PI + TAU * i / 420; L.push_back({S.at(a, s, .0013f), S.normal(a, s)}); } stitchLine(out, L, M_STRAP_ORANGE, .0034f, .0024f, .00036f); }
    // longitudinal seam: double row
    for (float d : {-.0026f, .0026f}) { std::vector<SP> L; for (float s = .046f; s < S.s1 - .012f; s += .002f) { float a = S.aSeam + d / S.base(s); bool on = (s < S.bandA - .001f || s > S.bandB + .013f) && fabsf(s - S.strapC(a)) > .012f; L.push_back({S.at(a, s), S.normal(a, s), on}); } stitchLine(out, L, M_STRAP_GREY, .0034f, .0024f, .00036f); }
    for (float d : {-.0026f, .0026f}) { std::vector<SP> L; for (float s = S.strapS + .018f; s < S.s1 - .012f; s += .002f) { float a = S.aSeam + 2.55f + d / S.base(s); L.push_back({S.at(a, s), S.normal(a, s)}); } stitchLine(out, L, M_STRAP_GREY, .0062f, .0044f, .00062f); }   // outer seam of the upper arm
    for (float d : {-.0026f, .0026f}) { std::vector<SP> L; for (int i = 0; i <= 260; i++) { float a = -PI + TAU * i / 260, s = S.panelS(a) + d; L.push_back({S.at(a, s), S.normal(a, s)}); } stitchLine(out, L, M_STRAP_GREY, .0062f, .0044f, .00062f); }
    // upper-arm bearing: closes the sleeve above the elbow like the wrist ring does at the hand
    { vec3 z = S.F, x = S.U; Pen b = g.at(xf_cols(x, cross(z, x), z, S.centre(S.s1))); const int n = 128; b.mt(M_STEEL).lathe({{.0560f, -.0090f}, {.0628f, -.0090f}, {.0634f, -.0050f}, {.0634f, -.0010f}, {.0560f, -.0010f}}, .0007f, n); b.mt(M_ALU_DARK).lathe({{.0560f, -.0010f}, {.0650f, -.0010f}, {.0662f, .0004f}, {.0662f, .0120f}, {.0650f, .0134f}, {.0560f, .0134f}}, .0006f, n); b.mt(M_ANOD_ORANGE).lathe({{.0600f, .0134f}, {.0652f, .0134f}, {.0656f, .0140f}, {.0656f, .0164f}, {.0650f, .0170f}, {.0600f, .0170f}}, .0004f, n); b.mt(M_ALU_DARK).lathe({{.0560f, .0170f}, {.0650f, .0170f}, {.0650f, .0250f}, {.0632f, .0270f}, {.0600f, .0270f}, {.0590f, .0180f}, {.0560f, .0180f}}, .0006f, n); for (int k = 0; k < 16; k++) screwSocket(b.at(Rz(k * 22.5f + 6)).at(.0661f, 0, .0062f).at(Ry(90)), .0026f, M_STEEL); b.mt(M_SUIT_GREY).lathe({{0, .0020f}, {.0400f, .0040f}, {.0560f, .0100f}, {.0592f, .0182f}}, 0, n); }
    // adjustment strap round the forearm: lies on the cloth, touching its highest points
    { const int N = 220; const float hw = .0100f; std::vector<Station> st(N + 1); for (int i = 0; i < N; i++) { float a = -PI + TAU * i / N; vec3 d = S.radial(a); float ra = 0, rb = 0, up = 0, q[7]; for (int k = 0; k < 7; k++) { float s = S.strapC(a) + hw * (k / 3.f - 1); q[k] = S.base(s) + S.height(a, s); } ra = q[0]; rb = q[6]; for (int k = 0; k < 7; k++) up = fmaxf2(up, q[k] - lerp(ra, rb, k / 6.f)); st[i].a = S.centre(S.strapC(a) - hw) + d * (ra + up + .0002f); st[i].b = S.centre(S.strapC(a) + hw) + d * (rb + up + .0002f); st[i].n = d; }
      for (int pass = 0; pass < 4; pass++) { auto t = st; for (int i = 0; i < N; i++) { int p = (i + N - 1) % N, n = (i + 1) % N; st[i].a = (t[p].a + t[i].a * 2 + t[n].a) * .25f; st[i].b = (t[p].b + t[i].b * 2 + t[n].b) * .25f; } } st[N] = st[0]; webbing(out, st, .0001f, .0017f, M_STRAP_GREY, true); const float top = .0018f;
      auto at = [&](float a) { float x = (Sleeve::wrap(a) + PI) / TAU * N; int i = std::min(N - 1, (int)x); float u = x - i; Station q; q.a = lerp(st[i].a, st[i + 1].a, u); q.b = lerp(st[i].b, st[i + 1].b, u); q.n = S.radial(a); return q; }; const float R = S.base(S.strapS), ab = -.62f; Station q = at(ab); vec3 n = q.n, tb = normalize(at(ab + .03f).a - at(ab - .03f).a); Pen b = g.at(xf_cols(tb, normalize(cross(n, tb)), n, (q.a + q.b) * .5f + n * top));
      fine(b.mt(M_ALU_DARK).at(0, 0, .0015f)).plate(rrect(.0290f, .0290f, .0035f), .0030f, .0008f, {movePoly(rrect(.0062f, .0214f, .0014f), {-.0080f, 0}), movePoly(rrect(.0062f, .0214f, .0014f), {.0080f, 0})}); b.mt(M_ALU_DARK).at(0, 0, .0034f).box(.0068f, .0218f, .0018f, .0007f); for (int k = -3; k <= 3; k++) b.mt(M_ALU_DARK).at(0, k * .0029f, .0045f).box(.0052f, .0012f, .0010f, .0003f);
      std::vector<Station> tail; const float tl = .0620f; for (int i = 0; i <= 56; i++) { float u = i / 56.f, x = lerp(-.0045f, tl, u), z = top + .0002f + .0036f * sstep(.0036f, .0080f, x) * sstep(.0260f, .0160f, x); Station w = at(ab + x / R); tail.push_back({lerp(w.a, w.b, .02f) + w.n * z, lerp(w.a, w.b, .98f) + w.n * z, w.n}); } webbing(out, tail, 0, .0015f, M_STRAP_GREY);
      std::vector<Station> tab; for (int i = 0; i <= 18; i++) { float x = lerp(tl - .0160f, tl + .0015f, i / 18.f), e = fminf2((float)i, 18.f - i); Station w = at(ab + x / R); float z = top + .0001f - .0008f * sstep(1.5f, 0.f, e); tab.push_back({lerp(w.a, w.b, .005f) + w.n * z, lerp(w.a, w.b, .995f) + w.n * z, w.n}); } webbing(out, tab, 0, .0032f, M_STRAP_ORANGE);
      std::vector<SP> L; const vec2 c[5] = {{tl - .0140f, -.0075f}, {tl - .0008f, -.0075f}, {tl - .0008f, .0075f}, {tl - .0140f, .0075f}, {tl - .0140f, -.0075f}}; for (int k = 0; k < 4; k++) for (int j = 0; j < 8; j++) { vec2 w = lerp(c[k], c[k + 1], j / 8.f); Station t = at(ab + w.x / R); L.push_back({lerp(t.a, t.b, .5f + w.y / (2 * hw)) + t.n * (top + .0032f), t.n}); } stitchLine(out, L, M_STRAP_GREY, .0030f, .0021f, .00032f); }
}
void inkBar(const Pen& g, float w, float h) { int n = std::max(1, (int)(w / .003f)); uint32_t b = 0; for (int i = 0; i <= n; i++) { float x = w * ((float)i / n - .5f); uint32_t a = g.v({x, -h * .5f, 0}, {0, 0, 1}, {x, 0}, {0, 0}); uint32_t c = g.v({x, h * .5f, 0}, {0, 0, 1}, {x, h}, {0, 0}); if (i) g.q(b, a, c, b + 1); b = a; } }   // printed bar that can bend
void sleeveBadges(Sleeve& S, Mesh& out, float aPatch, float sPatch) {
    // shoulder-side unit patch: merrowed border, satin letters
    { Mesh f; sheet(f, .0720f, .0440f, .006f, .0012f, M_SUIT_GREY); conform(S, out, f, aPatch, sPatch, 0); Mesh b; Pen g; g.m = &b; Prof c = prof(circle(.0011f, 10), 0, true); Path r = resample(to3(rrect(.0712f, .0432f, .0056f, 8)), .0024f, true); g.mt(M_STRAP_ORANGE).sweep(r, c, true, {0, 0, 1}); conform(S, out, b, aPatch, sPatch, .0011f);
      Mesh t; g.m = &t; g.mt(M_SUIT).at(0, .0075f, 0).text("TUG 9", .0125f, 0, .19f, 1.1f, 0); g.mt(M_SUIT_ORANGE).at(0, -.0098f, 0).text("EVA MAINT", .0070f, 0, .18f, 1.1f, 0); inkBar(g.mt(M_SUIT_ORANGE).at(0, -.0014f, 0), .054f, .0009f); conform(S, out, t, aPatch, sPatch, .0017f); }
}
void armPanel(Sleeve& S, Mesh& out, float a, float s) {   // sewn reinforcement on the outside of the upper arm, two rows of webbing loops for clipping tools
    const float W = .0900f, Hh = .0640f; auto quilt = [](float x, float y) { return .0006f * gnoise(v3(x * 40, y * 40, 6)) + .0005f * sinf(x * TAU / .0130f + 3 * gnoise(v3(x * 40, y * 40, 2))) * bell((.0320f - fabsf(y) - .0045f) / .0040f); }; Mesh f; sheet(f, W, Hh, .006f, .0011f, M_VELCRO); relief(f, quilt); conform(S, out, f, a, s, 0); outlineStitch(S, out, W, Hh, .0024f, a, s, .0012f, M_STRAP_GREY, 0, quilt); outlineStitch(S, out, W, Hh, .0052f, a, s, .0012f, M_STRAP_GREY, 0, quilt);
    for (float y : {-.0130f, .0120f}) { auto loop = [=](float x, float yy) { float u = x / .0190f; float t = fabsf(u - floorf(u + .5f)) * 2; return quilt(x, y + yy) + .0026f * sqrtf(fmaxf2(0.f, 1 - sqr(1 - t))) * sstep(.0385f, .0360f, fabsf(x)); }; Mesh w; sheet(w, .0790f, .0170f, .0012f, .0014f, M_STRAP_BLUE); relief(w, loop); for (auto& p : w.P) p.y += y; conform(S, out, w, a, s, .0009f);
        for (int k = -2; k <= 2; k++) for (float d : {-.0009f, .0009f}) { std::vector<SP> L; float R = S.base(s) + S.height(a, s), mx = S.left ? -1.f : 1.f; for (int i = 0; i <= 10; i++) { float x = k * .0190f + d, yy = y - .0070f + .0014f * i, a1 = a + x * mx / R, s1 = s - yy; L.push_back({S.at(a1, s1) + S.radial(a1) * (.0024f + loop(x, yy - y)), S.normal(a1, s1, .004f)}); } stitchLine(out, L, k == 0 ? M_STRAP_ORANGE : M_STRAP_GREY, .0030f, .0028f, .0008f); } }
    { Mesh t; sheet(t, .0130f, .0230f, .0015f, .0022f, M_STRAP_ORANGE); auto lift = [=](float x, float y) { return .0022f + .0012f * saturate((-y) / .0100f); }; relief(t, lift); for (auto& v : t.P) { v.x += .0355f; v.y -= .0200f; } conform(S, out, t, a, s, .0009f); }   // pull tab hanging from the lower row
}
void cuffChecklist(Sleeve& S, Mesh& out, float a, float s) {   // printed cloth card sewn on the left forearm, read with the hand pointing away
    auto pucker = [](float x, float y) { float dx = .0400f - fabsf(x), dy = .0330f - fabsf(y), e = fminf2(dx, dy); return .00055f * sinf((dx < dy ? y : x) * TAU / .0136f + 3.4f * gnoise(v3(x * 45, y * 45, 1))) * bell((e - .0050f) / .0042f) + .0009f * gnoise(v3(x * 34, y * 34, 5)); };
    // the card itself is only caught along its upper edge and sides: the lower corners have worked loose and curl
    auto curl = [pucker](float x, float y) { float cx = saturate((fabsf(x) - .008f) / .027f), cy = saturate((-y - .004f) / .0245f); return pucker(x, y) + (x > 0 ? .0022f : .0012f) * cx * cx * cy * cy + .0006f * (1 + sinf(x * TAU / .031f + 1.2f)) * cy + .0003f * (1 + gnoise(v3(x * 55, y * 55, 9))); };   // never below the backing
    Mesh f; sheet(f, .0800f, .0660f, .004f, .0010f, M_SUIT_GREY); relief(f, pucker); conform(S, out, f, a, s, 0); outlineStitch(S, out, .0800f, .0660f, .0022f, a, s, .0011f, M_SUIT, 0, pucker); Mesh p; sheet(p, .0700f, .0565f, .003f, .0008f, M_PAPER); relief(p, curl); conform(S, out, p, a, s, .0010f);
    Mesh t; Pen g; g.m = &t; inkBar(g.mt(M_SUIT_ORANGE).at(0, .0228f, 0), .066f, .0076f); g.mt(M_PLASTIC_WHITE).at(-.0310f, .0228f, 0).text("TUG 9  RECOVERY", .0042f, -1, .17f, 1.f, .0002f);
    const char* L[5] = {"HARD DOCK A", "SUIT 29.6 kPa", "RECORDER OUT", "STOW LOCKER 2", "UNDOCK T-6:00"}; for (int i = 0; i < 5; i++) { float y = .0128f - i * .0083f; g.mt(M_PLASTIC_BLACK).at(-.0225f, y, 0).text(L[i], .0045f, -1, .165f, 1.f, 0); g.mt(M_PLASTIC_BLACK).at(-.0285f, y, 0).face(rrect(.0052f, .0052f, .0005f, 2), {rrect(.0042f, .0042f, .0004f, 2)}); if (i < 2) { g.mt(M_PLASTIC_RED).at(-.0285f, y, .0003f).bar({-.0017f, .0003f, 0}, {-.0003f, -.0016f, 0}, .0008f, .0002f, 0); g.mt(M_PLASTIC_RED).at(-.0285f, y, .0003f).bar({-.0003f, -.0016f, 0}, {.0030f, .0032f, 0}, .0008f, .0002f, 0); } }
    g.mt(M_PLASTIC_GREY).at(.0305f, -.0245f, 0).text("REV C", .0022f, 1, .16f, 1.f, 0); relief(t, curl); conform(S, out, t, a, s, .00192f);
}
void sleevePocket(Sleeve& S, Mesh& out, float a, float s) {   // sewn bellows pocket: pleated sides, centre pleat, gathered bottom seam, bound edges, flap, snap and pull loop
    const float W = .0520f, Hh = .0480f; auto bag = [=](float x, float y) {
        float dx = W * .5f - fabsf(x), dy = Hh * .5f - fabsf(y); float side = .0030f * sstep(.0022f, .0042f, dx) - .0011f * bell((dx - .0062f) / .0011f) + .0026f * sstep(.0062f, .0100f, dx), end = sstep(.0015f, .0105f, dy);       // two-step bellows at the sides
        float g = y < 0 ? bell((dy - .0050f) / .0065f) : 0.f; float z = side * end + .0010f * g * sinf(x * TAU / .0062f + 2.6f * gnoise(v3(x * 90, 0, 3))) * sstep(.002f, .006f, dx);                                    // gathers along the bottom seam
        z -= .0019f * bell(x / .0011f) * end * sstep(.004f, .012f, dy); z += .0007f * bell((fabsf(x) - .0026f) / .0013f) * end;                                                                                     // inverted centre pleat
        z += end * sstep(.004f, .012f, dx) * (.0016f * gnoise(v3(x * 52, y * 38, 7)) + .0011f * (powf(1 - fabsf(gnoise(v3(x * 60 + y * 34, y * 44, 2))), 5.f) - .3f)) - .0016f * sstep(-.004f, -.022f, y) * sstep(.010f, .026f, fabsf(x)); return lerp(z, fminf2(z, .0032f), sstep(-.0050f, -.0010f, y)); };   // held down under the flap
    auto lid = [](float x, float y) { float e = saturate((-y - .002f) / .0095f); return .0011f * sinf(x * TAU / .037f + .7f) * e + .0021f * sqr(saturate((fabsf(x) - .013f) / .0145f)) * e + .0004f * gnoise(v3(x * 80, y * 80, 4)); };   // flap lifting a little at its free corners
    Mesh f; sheet(f, W, Hh, .003f, .0010f, M_SUIT); relief(f, bag); conform(S, out, f, a, s, 0); outlineStitch(S, out, W, Hh, .0010f, a, s, .0011f, M_STRAP_GREY);
    { Mesh b; Pen k; k.m = &b; Path r = resample(to3(rrect(W + .0006f, Hh + .0006f, .0032f, 6)), .0024f, true); k.mt(M_SUIT_GREY).sweep(r, prof({{-.0013f, -.0006f}, {.0013f, -.0006f}, {.0011f, .0009f}, {-.0011f, .0009f}}, .0004f, true), true, {0, 0, 1}); conform(S, out, b, a, s, .0003f); }   // binding tape round the edge
    Mesh q; sheet(q, .0550f, .0240f, .004f, .0013f, M_SUIT_GREY, 0); relief(q, lid); conform(S, out, q, a, s - .0125f, .0060f); outlineStitch(S, out, .0550f, .0240f, .0022f, a, s - .0125f, .0075f, M_SUIT, 0, lid);
    Pen g; g.m = &out; Xf X = S.frameAt(a, s - .0062f, .0084f); Pen b = g.at(X); b.mt(M_STEEL_DARK).at(0, 0, 0).ring(.0056f, .0030f, .0018f, .0005f, 32); b.mt(M_STEEL).at(0, 0, -.0002f).cyl(.0034f, .0016f, .0005f, 28);
    { Mesh lp; Pen k; k.m = &lp; Path l{{-.0055f, .0045f, .0056f}, {-.0056f, -.0005f, .0076f}, {-.0050f, -.0070f, .0074f}, {0, -.0110f, .0073f}, {.0050f, -.0070f, .0074f}, {.0056f, -.0005f, .0076f}, {.0055f, .0045f, .0056f}}; k.mt(M_STRAP_ORANGE).tube(spline(l, 8), .0011f, 10); conform(S, out, lp, a, s, 0); }   // cord loop, both ends sewn in under the flap
}

// ------------------------------------------------------------------------------------------------ materials
// Suit variants of the palette: half the thread size on the glove, scuffed anodising and steel on the rings.
void applySuitMats(Scene& sc, Mesh& m) {
    int& base = sc.names["suit_mats#"]; constexpr int NM = 13; const int from[NM] = {M_SUIT, M_SUIT_GREY, M_SUIT_ORANGE, M_STRAP_GREY, M_STRAP_ORANGE, M_ALU_DARK, M_STEEL, M_ANOD_ORANGE, M_GLOVE_PAD, M_PAPER, M_QUILT_WHITE, M_VELCRO, M_STRAP_BLUE};   // M_QUILT_WHITE marks the sleeve canvas
    if (!base) for (int k = 0; k < NM; k++) { Mat q = sc.mats[k == 10 ? (int)M_SUIT : k > 10 ? (int)M_STRAP_GREY : from[k]]; if (k == 11) { q.color = {.370f, .368f, .350f}; q.pat.x = .00150f; q.grime = .55f; } else if (k == 12) { q.color = {.490f, .480f, .445f}; q.pat.x = .00190f; q.grime = .55f; } else if (k == 10) { q.pat.x = .00185f; q.color = {.555f, .540f, .495f}; q.grime = .95f; } else if (k == 9) { q.grime = .95f; q.color = {.66f, .62f, .52f}; } else if (k < 3) { q.pat.x = k ? .00090f : .00064f; q.grime = k ? .80f : .70f; if (k == 0) q.color = {.680f, .665f, .620f}; if (k == 1) q.color = {.235f, .240f, .245f}; } else if (k < 5) { q.pat.x = .00125f; q.grime = .6f; if (k == 3) q.color = {.265f, .270f, .275f}; } else if (k < 8) { q.scratch = 1.f; q.grime = .95f; q.wear = .7f; q.noise = 1.4f; } else { q.color = {.250f, .285f, .320f}; q.scratch = .25f; q.grime = .85f; q.rough = .66f; } int id = sc.mat(q); if (!k) base = id; }
    for (auto& id : m.M) for (int k = 0; k < NM; k++) if (id == from[k]) { id = (uint16_t)(base + k); break; }
}
// ------------------------------------------------------------------------------------------------ whole arm
struct ArmBuild { Hand H; Xf toOut; bool left = false; uint32_t seed = 1; bool lamp = false; bool sleeve = true, patch = true; vec3 seeDir{0, .93f, -.37f}; };
void addRing(const Hand& H, vec3 see, Mesh& out, uint32_t seed, bool left) { vec3 z = H.F, x = normalize(see - z * dot(see, z)); Pen g; g.m = &out; wristRing(g.at(xf_cols(x, cross(z, x), z, H.ring)).at(S(.94f, .94f, 1)), seed, left); }
Sleeve makeSleeve(const Hand& H, vec3 see, uint32_t seed, bool left) {
    Sleeve S; S.o = H.ring; S.F = H.F; S.U = normalize(see - S.F * dot(see, S.F)); S.V = cross(S.U, S.F); S.seed = seed; S.left = left; S.aSeam = -1.75f;
    if (left) S.flats.push_back({.05f, .1985f, .044f, .036f}); else S.flats.push_back({1.42f, .1895f, .030f, .026f}); S.flats.push_back({left ? .55f : .75f, .3640f, .048f, .035f}); if (left) S.flats.push_back({.02f, .3000f, .040f, .026f}); else S.flats.push_back({.06f, .1885f, .040f, .026f}); if (left) S.strapS = .2480f;
    foldSet(S, seed); return S;
}
void lampUnit(const Pen& g) {   // clip-on work light: bracket, finned body, lens and switch. +Y = beam direction (towards the hand)
    g.mt(M_ALU_DARK).at(0, 0, .0020f).plate(rrect(.0260f, .0420f, .004f), .0040f, .001f); for (float y : {-.016f, .016f}) screwSocket(g.at(0, y, .0040f), .0030f, M_STEEL); Pen b = g.at(0, 0, .0148f).at(Rx(-90)); for (float y : {-.0095f, .0070f}) { g.mt(M_STEEL_DARK).at(0, y, .0148f).at(Rx(-90)).ring(.0116f, .0098f, .0052f, .0005f, 48); g.mt(M_STEEL_DARK).at(0, y, .0040f).box(.0150f, .0052f, .0036f, .0008f); g.mt(M_STEEL_DARK).at(.0125f, y, .0148f).box(.0050f, .0052f, .0060f, .0008f); screwSocket(g.at(.0125f, y, .0178f), .0020f, M_STEEL); }
    b.mt(M_ALU_DARK).lathe({{0, -.030f}, {.0088f, -.030f}, {.0100f, -.0285f}, {.0100f, .010f}, {.0118f, .014f}, {.0118f, .030f}, {.0100f, .030f}, {.0092f, .0225f}, {0, .0225f}}, .0004f, 48); for (int i = 0; i < 4; i++) b.mt(M_ALU_DARK).at(0, 0, -.0265f + i * .0034f).ring(.0116f, .0095f, .0016f, .0004f, 48); b.mt(M_CHROME).at(0, 0, .0232f).ring(.0092f, .0050f, .0012f, .0002f, 40); b.mt(M_LAMP_COLD).at(0, 0, .0236f).cyl(.0050f, .0014f, .0004f, 32); b.mt(M_RUBBER_BLACK).at(0, 0, -.0312f).cyl(.0060f, .0030f, .001f, 28);
}
// Saddle patch over the root of the thumb: its own piece of cloth with a turned edge, piped round and sewn down in a double row.
void thumbPatch(const Hand& H, Mesh& T) {
    const Digit& D = H.f[0]; const float W = .0255f, Hh = .0330f, R = .0168f; auto on = [&](float x, float y, vec3& d) { vec3 c, t; D.c.atS(.0235f + x, c, t); float a = y / R; d = cross(t, D.lat) * cosf(a) + D.lat * sinf(a); vec3 h; if (!cast(H, c + d * .040f, -d, .040f, h, true) || length(h - c) > .031f) h = c + d * .0190f; return h; };
    auto lay = [&](Mesh& m, float lift) { for (auto& p : m.P) { vec3 d, h = on(p.x, p.y, d); p = h + d * (p.z + lift); } for (size_t t = 0; t < m.M.size(); t++) { uint32_t* v = &m.I[3 * t]; vec3 d, c = (m.P[v[0]] + m.P[v[1]] + m.P[v[2]]) / 3.f; (void)d; (void)c; } m.renormal(60); T.append(m, Xf{}); };
    Mesh f; sheet(f, W, Hh, .0055f, .0010f, M_SUIT_GREY); lay(f, .0001f); Mesh p; Pen g; g.m = &p; g.mt(M_SUIT_ORANGE).sweep(resample(to3(rrect(W + .0004f, Hh + .0004f, .0057f, 8)), .0012f, true), prof(circle(.00085f, 8), 0, true), true, {0, 0, 1}); lay(p, .0006f);
    for (float in : {.0022f, .0042f}) { Path q = resample(to3(rrect(W - 2 * in, Hh - 2 * in, .0040f)), .0011f, true); q.push_back(q[0]); std::vector<SP> L; for (auto& v : q) { vec3 d, h = on(v.x, v.y, d); L.push_back({h + d * .0011f, d}); } stitchLine(T, L, M_SUIT, .0034f, .0023f, .00034f); }
}
void buildArm(const ArmBuild& A, Mesh& out) {
    GloveOut G; buildGlove(A.H, G); handStrap(A.H, G.trim); wristStrap(A.H, G.trim, .0036f, .0032f, -.0036f); if (A.patch) thumbPatch(A.H, G.trim); addRing(A.H, A.seeDir, G.trim, A.seed, A.left);    if (A.sleeve) {
        Sleeve S = makeSleeve(A.H, A.seeDir, A.seed, A.left); if (A.lamp) S.flats.insert(S.flats.begin() + 2, {.80f, .0790f, .024f, .032f}); Mesh m; buildSleeve(S, m); sleeveBadges(S, m, S.flats.back().a, S.flats.back().s); if (A.left) cuffChecklist(S, m, S.flats[0].a, S.flats[0].s); else sleevePocket(S, m, S.flats[0].a, S.flats[0].s); armPanel(S, m, S.flats[1].a, S.flats[1].s); for (auto& id : m.M) if (id == M_SUIT) id = M_QUILT_WHITE;
        if (A.lamp) { Pen g; g.m = &m; Mesh v; sheet(v, .0340f, .0500f, .004f, .0014f, M_STRAP_GREY); conform(S, m, v, .80f, .0790f, 0); outlineStitch(S, m, .0340f, .0500f, .0018f, .80f, .0790f, .0014f, M_STRAP_ORANGE); Xf X = S.frameAt(.80f, .0790f, .0002f); lampUnit(g.at(X)); } G.trim.append(m, Xf{}); }
    out.append(G.cloth, A.toOut); out.append(G.trim, A.toOut);
}
// Grip frame -> hand pose. All angles for the right hand; the left is mirrored afterwards.
ArmBuild gripArm(const ArmSpec& a) {
    ArmBuild A; A.left = a.left; A.seed = a.seed; A.lamp = a.lamp; vec3 f = normalize(a.forearm); if (a.left) f.y = -f.y; Hand& H = A.H; H.seed = a.seed + (a.left ? 13 : 0);
    float al = atan2f(-f.y, -f.x), el = asinf(clampf(-f.z, -1, 1)); float psi = clampf(al - 27 * DEG, -85 * DEG, 60 * DEG), tau = clampf(el * .85f, -6 * DEG, 22 * DEG);
    vec3 X = v3(cosf(tau) * cosf(psi), cosf(tau) * sinf(psi), sinf(tau)), Zg = v3(0, 0, 1), Y = normalize(Zg - X * dot(X, Zg)), Z = cross(X, Y);
    float R = clampf(a.gripR, .006f, .04f); vec3 C = v3(.0820f, .0090f, -(.0158f + R)), ax = v3(dot(X, Zg), dot(Y, Zg), dot(Z, Zg)); H.F = v3(dot(X, f), dot(Y, f), dot(Z, f));
    { float an = acosf(clampf(-H.F.x, -1, 1)), lim = 38 * DEG; if (an > lim) { vec3 side = normalize(v3(0, H.F.y, H.F.z)); H.F = v3(-cosf(lim), 0, 0) + side * sinf(lim); } }   // a wrist in a pressure glove bends no further than this
    Xf toG = xf_cols(X, Y, Z, -(X * C.x + Y * C.y + Z * C.z)); A.toOut = a.left ? S(1, -1, 1) * toG : toG; const float sp[5] = {0, 1.0f, .4f, -.6f, -1.6f};
    if (a.pose == HP_OPEN) {
        A.patch = false;   // the spread thumb folds the cloth there
        float k = a.curl; const float m[5] = {0, 8, 17, 25, 34}, p[5] = {0, 17, 27, 37, 43}, d[5] = {0, 9, 14, 20, 23}, s[5] = {0, 7.f, 1.2f, -4.0f, -11.f}; const float hook = fmaxf2(0.f, k - 1); k = fminf2(k, 1.f); for (int i = 1; i < 5; i++) finger(H, i, m[i] * k + 6 * hook, p[i] * k + 52 * hook, d[i] * k + 30 * hook, s[i] * (1 - .8f * saturate(hook)));   // curl 1..2: fingertips hook round an edge or a latch
       
        vec3 j1 = v3(.0490f, .0500f, -.0290f), j2 = v3(.0755f, .0670f, -.0420f), j3 = v3(.0920f, .0735f, -.0510f); thumb(H, j1, j2, j3, normalize(v3(-.25f, .55f, .80f)));
    } else {
        for (int i = 1; i < 5; i++) wrapFinger(H, i, C, ax, R, sp[i], a.curl); H.obj = [=](vec3 p) { vec3 q = p - C; return length(q - ax * dot(q, ax)) - R; };
        if (a.pose == HP_POINT_THUMB) { H.obj = [=](vec3 p) { vec3 q = p - C; float t = dot(q, ax); return fmaxf2(length(q - ax * t) - R, t - .034f); }; vec3 j1 = v3(.0470f, .0530f, -.0230f), j2 = v3(.0770f, .0690f, -.0270f), j3 = v3(.0960f, .0750f, -.0300f); thumb(H, j1, j2, j3, normalize(v3(-.2f, .35f, .92f))); } else wrapThumb(H, C, ax, R);
    }
    finishHand(H); return A;
}
}  // namespace

// ------------------------------------------------------------------------------------------------ hands on the tablet (used by tablet.cpp)
// Works in the tablet frame. The hand grips the side edge: fingers flat behind, thumb over the front. Two thumb poses are solved: resting with the
// lowest point of its pulp at `restAt`, raised at `hover`, and touching `press`; the mesh is built in the raised pose.
// `glove` contains only solid materials so its vertex order survives Scene::finalize(); `rest` = 8 control vertices followed by a copy of glove's
// vertices: P[0..2] thumb joints, N[0..2] their rotation vectors (radians) to the press pose, N[4..6] to the pose at ease (apply joint 2, then 1, then 0),
// P[3] centre of the pulp, UV[3].x its radius, UV[7].x number of cloth vertices; per vertex UV = weights of joints 0,1 and A.x = weight of joint 2.
struct SuitTabletHand { Mesh glove, sleeve, rest; };
void suitTabletHand(SuitTabletHand& out, bool left, vec3 press, vec3 hover, vec3 restAt, const std::function<float(vec3)>& body) {
    const vec3 button = press; const float pulp = RAD[0][1] + .0010f;
    // solve for the right hand; the left one is mirrored in x at the end
    ArmBuild A; A.left = left; A.seed = left ? 6 : 5; Hand& H = A.H; H.seed = A.seed; const float bd = left ? 34.f : 47.f, bend = bd * DEG; vec3 u = normalize(left ? v3(-.56f, .83f, 0) : v3(-.52f, .855f, 0)), yh = v3(-u.y * -1.f, -u.x, 0); yh = normalize(v3(u.y, -u.x, 0));
    vec3 X = u * cosf(bend) + v3(0, 0, -sinf(bend)), Y = yh, Z = cross(X, Y);
    vec3 M = left ? v3(.1450f, button.y - .012f, -.0505f) : v3(.1440f, button.y - .008f, -.0495f);                     // middle knuckle: the right hand is wrapped further round, its palm bearing on the edge of the case
    vec3 org = M - X * MCP[2].x - Y * MCP[2].y - Z * MCP[2].z; Xf toT = xf_cols(X, Y, Z, org), inv = inverse(toT); vec3 f = normalize(v3(.40f, -.70f, .60f)); H.F = v3(dot(X, f), dot(Y, f), dot(Z, f));
    const float back = -.0315f; for (int i = 1; i < 5; i++) { float h0 = back - toT.pt(MCP[i]).z, r = RAD[i][0]; float ap = asinf(clampf((h0 - r - .0002f) / LEN[i][0], -.3f, .8f)) / DEG; float m = bd + ap; const float sp[5] = {0, 15.f, 4.f, -2.5f, -6.f}; float mc = clampf(m, 4, 70); finger(H, i, mc, clampf(bd - mc + 3, -4, 60), 7, sp[i]); }
    // thumb: planar inverse kinematics to the rest point and to the key
    const vec3 C0 = MCP[0]; const float l1 = LEN[0][1], l2 = LEN[0][2]; struct Pose { vec3 J1, J2, J3, o2; Xf fr[3]; };
    auto solve = [&](vec3 contact) {
        Pose q; vec3 T = inv.pt(contact + v3(0, 0, pulp)), D = T - C0; float L = length(D); D = D / L; vec3 O = inv.dir(normalize(v3(.25f, .35f, 1.f))); O = normalize(O - D * dot(O, D)); vec3 J1, J2, J3, o2;
        float want = sqrtf(l1 * l1 + l2 * l2 + 2 * l1 * l2 * cosf(34 * DEG)), best = 1e9f, ang = .2f; for (float q = -.1f; q < .9f; q += .01f) { vec3 J = C0 + (D * cosf(q) + O * sinf(q)) * LEN[0][0]; float e = fabsf(length(T - J) - want); if (e < best) { best = e; ang = q; } }   // metacarpal lift that leaves the last joint a natural bend
        J1 = C0 + (D * cosf(ang) + O * sinf(ang)) * LEN[0][0]; vec3 d = T - J1; float dl = length(d); d = d / dl; dl = std::min(dl, (l1 + l2) * .999f); o2 = normalize(O - d * dot(O, d)); float ca = clampf((l1 * l1 + dl * dl - l2 * l2) / (2 * l1 * dl), -1, 1); J2 = J1 + (d * ca + o2 * sqrtf(1 - ca * ca)) * l1; J3 = J2 + normalize(T - J2) * l2;
        q.J1 = J1; q.J2 = J2; q.J3 = J3; q.o2 = o2; vec3 n = normalize(cross(D, O)); const vec3 s[4] = {C0, J1, J2, J3}; for (int k = 0; k < 3; k++) { vec3 t = normalize(s[k + 1] - s[k]); q.fr[k] = xf_cols(t, n, cross(t, n), v3(0)); } return q; };
    const Pose P0 = solve(hover), P1 = solve(press), PH = solve(restAt);   // built with the thumb raised, clear of the palm, so the web is a single clean surface
    const vec3 J1 = P0.J1, J2 = P0.J2, J3 = P0.J3;
    thumb(H, J1, J2, J3, P0.o2); finishHand(H); H.obj = [=](vec3 p) { return body(toT.pt(p)); }; A.seeDir = inv.dir(normalize(v3(-.1f, .45f, .90f)));
    A.toOut = left ? S(-1, 1, 1) * toT : toT; GloveOut G; buildGlove(H, G); handStrap(H, G.trim); wristStrap(H, G.trim, -.0085f, .0010f, -.0010f);   // lower on the cuff: the raised thumb needs the room
    Mesh gl; gl.append(G.cloth, Xf{}); gl.append(G.trim, Xf{}); out.glove.append(gl, A.toOut);
    { Mesh m; addRing(H, A.seeDir, m, A.seed, left); Sleeve S = makeSleeve(H, A.seeDir, A.seed, left); buildSleeve(S, m); sleeveBadges(S, m, S.flats.back().a, S.flats.back().s); if (left) cuffChecklist(S, m, S.flats[0].a, S.flats[0].s); else sleevePocket(S, m, S.flats[0].a, S.flats[0].s); armPanel(S, m, S.flats[1].a, S.flats[1].s); for (auto& id : m.M) if (id == M_SUIT) id = M_QUILT_WHITE; out.sleeve.append(m, A.toOut); }
    // rig: rotation vectors of every thumb bone relative to its parent, from the raised pose it is built in to the press pose (0..2) and to the pose at ease (4..6)
    const vec3 piv[3] = {C0, J1, J2}; const float sgn = left ? -1.f : 1.f;
    for (int t = 0; t < 2; t++) { const Pose& E = t ? PH : P1; Xf parent{}; for (int k = 0; k < 3; k++) { Xf G2 = E.fr[k] * inverse(P0.fr[k]), L = inverse(parent) * G2; parent = G2; float an = acosf(clampf((L.m[0] + L.m[5] + L.m[10] - 1) * .5f, -1, 1)); vec3 ax = v3(L.m[9] - L.m[6], L.m[2] - L.m[8], L.m[4] - L.m[1]); if (length(ax) < 1e-6f) { ax = v3(0, 1, 0); an = 1e-5f; } out.rest.vert(A.toOut.pt(piv[k]), normalize(A.toOut.dir(ax)) * (sgn * an), {0, 0}, {0, 0}); } out.rest.vert(A.toOut.pt(J3), {0, 0, 1}, {pulp, 0}, {0, 0}); }
    out.rest.UV[7].x = (float)G.cloth.P.size();   // the cloth comes first in `glove`; its normals are rebuilt where it stretches
    // skin weights: from the distance along the thumb, then diffused over the cloth so that the web and the palm stretch evenly instead of tearing
    const Digit& Q = H.f[0]; const size_t nc = G.cloth.P.size(); std::vector<vec3> W(gl.P.size()), W2;
    for (size_t i = 0; i < gl.P.size(); i++) { Hit h = axis(Q, gl.P[i]); float pr = 1 - sstep(.0175f, .0300f, h.d); W[i] = v3(sstep(.006f, .040f, h.s), sstep(Q.sj[1] - .008f, Q.sj[1] + .008f, h.s), sstep(Q.sj[2] - .006f, Q.sj[2] + .006f, h.s)) * pr; }
    std::vector<uint32_t> start(nc + 1, 0), adj; { const auto& I = G.cloth.I; for (uint32_t v : I) start[v + 1] += 2; for (size_t i = 0; i < nc; i++) start[i + 1] += start[i]; adj.resize(start[nc]); std::vector<uint32_t> fill(start.begin(), start.end() - 1); for (size_t t = 0; t + 2 < I.size(); t += 3) for (int k = 0; k < 3; k++) { adj[fill[I[t + k]]++] = I[t + (k + 1) % 3]; adj[fill[I[t + k]]++] = I[t + (k + 2) % 3]; } }
    W2 = W; for (int pass = 0; pass < 60; pass++) { parallelFor((int)(nc / 4096 + 1), [&](int b) { size_t e = std::min(nc, (size_t)(b + 1) * 4096); for (size_t i = (size_t)b * 4096; i < e; i++) { vec3 sum = v3(0); uint32_t c = start[i + 1] - start[i]; if (!c) continue; for (uint32_t k = start[i]; k < start[i + 1]; k++) sum += W[adj[k]]; W2[i] = W[i] * .35f + sum * (.65f / c); } }); std::copy(W2.begin(), W2.begin() + nc, W.begin()); }
    { const float cell = .0025f; auto key = [&](int x, int y, int z) { return ((uint64_t)(x + 4096) << 40) | ((uint64_t)(y + 4096) << 20) | (uint64_t)(z + 4096); }; std::unordered_map<uint64_t, std::vector<uint32_t>> grid; for (size_t i = 0; i < nc; i += 2) { vec3 q = gl.P[i] / cell; grid[key((int)floorf(q.x), (int)floorf(q.y), (int)floorf(q.z))].push_back((uint32_t)i); }   // pads, stitches and strap move with the cloth beneath them
      parallelFor((int)((gl.P.size() - nc) / 2048 + 1), [&](int b) { size_t e = std::min(gl.P.size(), nc + (size_t)(b + 1) * 2048); for (size_t i = nc + (size_t)b * 2048; i < e; i++) { vec3 q = gl.P[i] / cell; int x = (int)floorf(q.x), y = (int)floorf(q.y), z = (int)floorf(q.z); vec3 sum = v3(0); float tot = 0; for (int a = -1; a <= 1; a++) for (int c = -1; c <= 1; c++) for (int d = -1; d <= 1; d++) { auto it = grid.find(key(x + a, y + c, z + d)); if (it != grid.end()) for (uint32_t j : it->second) { float w = 1 / (length2(gl.P[j] - gl.P[i]) + 2.5e-7f); w *= w; sum += W[j] * w; tot += w; } } if (tot > 0) W[i] = sum / tot; } }); }
    for (size_t i = 0; i < gl.P.size(); i++) out.rest.vert(out.glove.P[i], out.glove.N[i], {W[i].x, W[i].y}, {W[i].z, 0});
    out.rest.tri(0, 1, 2, M_SUIT);   // keeps the data mesh non-empty; it is never instanced
}

void suitMaterials(Scene& sc, Mesh& m) { applySuitMats(sc, m); }   // for tablet.cpp
// Prints use solid materials (embroidery, filled engraving) on purpose: nothing is split off by Scene::finalize(), so the film can deform the one mesh.
int armMesh(Scene& sc, const ArmSpec& a) { int id = sc.mesh(a.left ? "arm_left" : "arm_right"); ArmBuild A = gripArm(a); buildArm(A, sc.meshes[id]); applySuitMats(sc, sc.meshes[id]); return id; }

// ------------------------------------------------------------------------------------------------ viewable assets
static void dummyGrip(Scene& sc, float r, float len, int mat) { int id = sc.mesh("dummy_grip"); Pen g = sc.pen(id, mat); g.cyl(r - .0003f, len, .003f, 64); sc.add(id, Xf{}, 1); }
static void gloveOnly(Scene& sc, const ArmSpec& a) { int id = sc.mesh("glove"); ArmBuild A = gripArm(a); A.sleeve = false; buildArm(A, sc.meshes[id]); applySuitMats(sc, sc.meshes[id]); sc.add(id, Xf{}, 1); }
static void vGrip(Scene& sc) { ArmSpec a; gloveOnly(sc, a); dummyGrip(sc, .021f, .20f, M_RUBBER_BLACK); }
static void vGripThin(Scene& sc) { ArmSpec a; a.gripR = .0095f; gloveOnly(sc, a); dummyGrip(sc, .0095f, .20f, M_STEEL); }
static void vOpen(Scene& sc) { ArmSpec a; a.pose = HP_OPEN; a.gripR = .0165f; gloveOnly(sc, a); }
static void vPoint(Scene& sc) { ArmSpec a; a.pose = HP_POINT_THUMB; gloveOnly(sc, a); }
static void vRing(Scene& sc) { int id = sc.mesh("wrist_ring"); wristRing(sc.pen(id), 1, false); applySuitMats(sc, sc.meshes[id]); sc.add(id, Xf{}, 1); }
static void vSleeve(Scene& sc) { Hand H; H.F = {-1, 0, 0}; H.ring = {0, 0, 0}; int id = sc.mesh("sleeve"); Sleeve S = makeSleeve(H, {0, .5f, .85f}, 1, false); Mesh& m = sc.meshes[id]; buildSleeve(S, m); sleeveBadges(S, m, S.flats.back().a, S.flats.back().s); sleevePocket(S, m, S.flats[0].a, S.flats[0].s); armPanel(S, m, S.flats[1].a, S.flats[1].s); for (auto& id : m.M) if (id == M_SUIT) id = M_QUILT_WHITE; addRing(H, {0, .5f, .85f}, m, 1, false); applySuitMats(sc, m); sc.add(id, Xf{}, 1); }
static void vArmR(Scene& sc) { ArmSpec a; a.forearm = {-1, -.35f, -.35f}; sc.add(armMesh(sc, a), Xf{}, 1); dummyGrip(sc, .021f, .15f, M_RUBBER_BLACK); }
static void vPoses(Scene& sc) {   // stress test: the forearm coming in from unusual directions, loose grip, wrist lamp
    const vec3 f[4] = {{-.6f, -.3f, -.75f}, {-.5f, 0, .6f}, {-.3f, -.9f, -.2f}, {-.7f, .7f, -.1f}}; for (int i = 0; i < 4; i++) { ArmSpec a; a.forearm = f[i]; a.gripR = i == 1 ? .012f : .0165f; a.seed = 3 + i; a.curl = i == 3 ? .7f : 1.f; a.lamp = i == 0; a.left = i == 2; Xf X = T((i % 2) * .9f, (i / 2) * .9f, 0); sc.add(armMesh(sc, a), X, (float)i); int id = sc.mesh("dummy"); sc.pen(id, M_YELLOW_RAIL).cyl(a.gripR - .0003f, .22f, .002f, 48); sc.add(id, X, 1); } }
static void vLamp(Scene& sc) { ArmSpec a; a.lamp = true; a.forearm = {-1, -.2f, -.2f}; sc.add(armMesh(sc, a), Xf{}, 1); }
REGISTER_ASSET("suit/arm_lamp", vLamp)
REGISTER_ASSET("suit/pose_test", vPoses)
static void vArmL(Scene& sc) { ArmSpec a; a.left = true; a.seed = 2; a.forearm = {-1, .35f, -.35f}; sc.add(armMesh(sc, a), Xf{}, 1); dummyGrip(sc, .021f, .15f, M_RUBBER_BLACK); }
REGISTER_ASSET("suit/glove_grip", vGrip)
REGISTER_ASSET("suit/glove_grip_thin", vGripThin)
REGISTER_ASSET("suit/glove_open", vOpen)
REGISTER_ASSET("suit/glove_thumb", vPoint)
REGISTER_ASSET("suit/wrist_ring", vRing)
REGISTER_ASSET("suit/sleeve", vSleeve)
REGISTER_ASSET("suit/arm_right", vArmR)
REGISTER_ASSET("suit/arm_left", vArmL)
