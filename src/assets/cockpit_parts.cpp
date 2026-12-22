// Tug cockpit: controls, instruments and small fittings.
#include "cockpit_parts.h"
namespace ck {
void Bld::lamp(const Xf& at, const std::function<void(const Pen&)>& draw, int mat, float emit, const std::string& name) {
    int id = sc.mesh("cp_lit"); draw(sc.pen(id, mat)); std::string n = name; if (n.empty()) do n = "cp_lit_" + std::to_string(litNo++); while (sc.find(n) >= 0);
    int i = sc.add(id, root * at, -1, n); sc.inst[i].emit = emit;
}
Xf eyeXf(float az, float el, float d, float roll, float yaw, float pitch) {
    vec3 p = v3(cosf(el * DEG) * cosf(az * DEG), cosf(el * DEG) * sinf(az * DEG), sinf(el * DEG)) * d;
    return frame(p, -p) * Rz(roll) * Ry(yaw) * Rx(pitch);
}
Xf planeXf(vec3 a, vec3 b, vec3 c, vec3 o) { return frame(o, cross(b - a, c - a)); }
Poly filletPoly(const Poly& p, float r, int seg) { Poly o; for (auto q : fillet(to3(p), r, seg, true)) if (o.empty() || length(o.back() - v2(q.x, q.y)) > 1e-5f) o.push_back({q.x, q.y}); if (length(o.front() - o.back()) < 1e-5f) o.pop_back(); return o; }
Poly mirrorPoly(Poly p) { for (auto& q : p) q.x = -q.x; std::reverse(p.begin(), p.end()); return p; }
Poly arcBand(float r0, float r1, float a0, float a1, int n) {
    Poly p; for (int i = 0; i <= n; i++) { float a = lerp(a0, a1, (float)i / n) * DEG; p.push_back({r1 * sinf(a), r1 * cosf(a)}); }
    for (int i = n; i >= 0; i--) { float a = lerp(a0, a1, (float)i / n) * DEG; p.push_back({r0 * sinf(a), r0 * cosf(a)}); }
    std::reverse(p.begin(), p.end()); return p;
}
void ringPlate(const Pen& g, const Poly& mid, float out, float in, float th, float bev) { float w = out + in; ew(g, w * .18f).plate(offsetPoly(mid, out), th, std::min(bev, w * .25f), {offsetPoly(mid, -in)}); }
void boltsAlong(const Pen& g, const Poly& loop, float pitch, float d, Fast f, uint32_t seed, float missing, int mat) {
    Path p = resample(to3(loop), pitch, true); Rng R(seed);
    for (auto q : p) { Pen k = g.at(q.x, q.y, 0); if (R.p(missing)) { k.mt(M_PLASTIC_BLACK).at(0, 0, .0003f).face(circle(d * .55f, 14)); k.mt(M_ALU).ring(d * .85f, d * .55f, .0008f, .0002f, 16); continue; } fastener(k, R.p(.06f) ? F_HEX : f, d, R.p(.12f) ? M_STEEL : mat); }
}
// ------------------------------------------------------------------------------------------------ panels
void moduleBox(const Pen& g, const Poly& o, float depth, float wall, int sm, int bm) {
    Poly in = offsetPoly(o, -wall); ew(g.mt(sm), wall * .16f).at(0, 0, -depth * .5f).plate(o, depth, wall * .28f, {in}); g.mt(bm).at(0, 0, -depth + .0045f).plate(offsetPoly(o, -wall * .6f), .003f, .0006f);
}
void label(const Pen& g, const std::string& s, float cap, int ink, int al) { g.mt(ink).text(s, cap, al, .17f, 1.05f, .0003f); }
void modulePlate(const Pen& g, float w, float h, const std::string& title, int mat, int ink, float cap, uint32_t seed) {
    float th = .0032f; Pen k = g.mt(mat); Poly o = rrect(w, h, .005f); std::vector<Poly> notch;
    k.at(0, 0, th * .5f).plate(o, th, .0008f); Pen t = g.at(0, 0, th); float in = .0065f;
    for (int i = 0; i < 4; i++) { Pen q = t.at((i & 1 ? 1 : -1) * (w * .5f - in), (i & 2 ? 1 : -1) * (h * .5f - in), 0); if (hashf(seed, 31u + i) < .1f) screwPan(q, .0042f); else quarterTurn(q, .0033f); }
    if (w > .05f && h > .03f) { std::vector<vec4> S; int n = 3 + (int)(w * h / .0045f); for (int i = 0; i < n; i++) S.push_back({(hashf(seed, 61u + i * 3) - .5f) * w * .80f, (hashf(seed, 62u + i * 3) - .62f) * h * .70f, .010f + .020f * hashf(seed, 63u + i * 3), .45f + .55f * hashf(seed, 64u + i * 5)}); usePatch(k.at(0, 0, th), w - .016f, h - .012f, S, .80f, .26f, seed); }   // where fingers land
    if (!title.empty()) { float W = textWidth(title, 1.05f) * cap; float y = h * .5f - .0068f; label(t.at(0, y, 0), title, cap, ink); Pen l = t.mt(ink); float x0 = W * .5f + .004f, x1 = w * .5f - .0145f; if (x1 > x0 + .002f) for (int s = -1; s <= 1; s += 2) l.at(s * (x0 + x1) * .5f, y, .0003f).face(rrect(x1 - x0, .0006f, 0)); }
}
void sw(const Pen& g, const std::string& lab, bool up, float s, int ink, const char* hi, const char* lo) {
    g.mt(M_ALU_DARK).at(0, 0, .0005f).plate(rrect(s * 1.9f, s * 2.5f, s * .3f), .001f, .0003f); toggle(g.at(0, 0, .001f), s, up);
    if (hi) label(g.at(0, s * 2.15f, 0), hi, .0030f, ink); if (lo) label(g.at(0, -s * 1.75f, 0), lo, .0030f, ink);
    if (!lab.empty()) label(g.at(0, -s * (lo ? 2.5f : 1.88f), 0), lab, .0037f, ink);
}
void swGuard(const Pen& g, const std::string& lab, bool open, float s, int ink) {
    g.mt(M_ALU_DARK).at(0, 0, .0007f).plate(rrect(s * 2.0f, s * 3.4f, s * .2f), .0014f, .0003f); toggle(g.at(0, -s * .15f, .0014f), s, true);
    {   // red flip guard: two cheeks, roof and slanted lip, on a hinge pin between two lugs
        Pen q = g.mt(M_PLASTIC_RED).at(T(0, s * 1.5f, s * .32f) * Rx(open ? -104.f : 0.f)); Poly side = filletPoly({{s * .22f, -s * .18f}, {s * .22f, s * .30f}, {-s * .5f, s * 1.9f}, {-s * 2.2f, s * 1.9f}, {-s * 2.85f, s * 1.0f}, {-s * 2.85f, -s * .10f}, {-s * 2.3f, -s * .10f}, {-s * 1.9f, s * .45f}, {-s * .9f, s * .45f}, {-s * .5f, -s * .18f}}, s * .10f, 3);
        for (int k = -1; k <= 1; k += 2) { q.at(xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {k * s * .78f, 0, 0})).plate(side, s * .12f, s * .03f); g.mt(M_STEEL).at(k * s * .94f, s * 1.5f, s * .26f).box(s * .10f, s * .42f, s * .52f, s * .03f); }
        q.at(0, -s * 1.35f, s * 1.86f).box(s * 1.66f, s * 1.76f, s * .12f, s * .03f); q.at(T(0, -s * 2.53f, s * 1.45f) * Rx(54)).box(s * 1.66f, s * 1.14f, s * .12f, s * .03f); for (int i = -1; i <= 1; i++) q.at(i * s * .42f, -s * 1.35f, s * 1.95f).box(s * .10f, s * 1.2f, s * .09f, s * .02f); g.mt(M_STEEL).at(T(0, s * 1.5f, s * .32f) * Ry(90)).cyl(s * .10f, s * 2.1f, s * .02f, 14);
    }
    if (!lab.empty()) label(g.at(0, -s * 2.30f, 0), lab, .0032f, ink);
    // safety wire twisted from the guard to an anchor lug
    if (!open) { Path p; for (int i = 0; i <= 18; i++) { float t = i / 18.f; p.push_back(v3(s * (.95f + .35f * t) + .0004f * sinf(t * 40), s * (-1.1f + 1.7f * t), s * (1.0f - .85f * t) + .0004f * cosf(t * 40))); } g.mt(M_COPPER).tube(p, .00035f, 5); g.mt(M_STEEL).at(s * 1.32f, s * .6f, .0006f).ring(s * .16f, s * .07f, .0012f, .0002f, 12); }
}
void breaker(const Pen& g, const std::string& amps, bool pop, float r) {
    g.mt(M_STEEL).at(0, 0, r * .16f).plate(ngon(r * 1.42f, 6, 13), r * .32f, r * .06f); g.mt(M_ALU).lathe({{r * 1.12f, r * .3f}, {r * 1.12f, r * .8f}, {r * .98f, r * .8f}}, r * .06f, 22);
    float z = pop ? r * 1.7f : r * .75f; if (pop) g.mt(M_PLASTIC_WHITE).at(0, 0, r * 1.1f).cyl(r * .78f, r * 1.4f, .0001f, 20);
    g.mt(M_PLASTIC_BLACK).lathe({{r * .92f, z}, {r * .92f, z + r * .85f}, {r * .80f, z + r * 1.02f}, {r * .5f, z + r * 1.0f}, {0, z + r * .98f}}, r * .08f, 22); g.mt(M_INK_WHITE).at(0, 0, z + r * 1.0f).text(amps, r * .72f, 0, .17f, 1, .0003f);
}
// lens lit by two small bulbs: hot over the filaments, falling off to the corners; a see-through halo lies over the bezel and the panel around it
static int glowStep(Bld& b, int base, int k) { int id = base * 64 + k; auto f = b.glowMat.find(id); if (f != b.glowMat.end()) return f->second; Mat m = b.sc.mats[base]; m.emit = m.emit * (.17f * powf(1.138f, (float)k)); return b.glowMat[id] = b.sc.mat(m); }
// lamp surfaces seen by the camera: f = brightness against the stock lamp, from .02 to 8 in steps of 7 %; dim parts are ambers, the hottest nearly white
static int lampStep(Bld& b, int base, float f) { const int k = std::clamp((int)lroundf(logf(fmaxf2(f, .02f) / .02f) / logf(1.07f)), 0, 90), id = 100000 + base * 128 + k; auto it = b.glowMat.find(id); if (it != b.glowMat.end()) return it->second; const float q = .02f * powf(1.07f, (float)k), hot = smoothstep(.8f, 4.f, q), dim = 1 - smoothstep(.10f, .9f, q); const bool cold = base == M_LAMP_COLD; Mat m = b.sc.mats[base]; m.emit = m.emit * q * lerp(v3(1), cold ? v3(1.15f, 1.04f, 1.f) : v3(1.f, 1.22f, 1.75f), hot) * lerp(v3(1), cold ? v3(1.05f, 1.f, .90f) : v3(1.f, .86f, .62f), dim); return b.glowMat[id] = b.sc.mat(m); }
static void halo(Bld& b, const Xf& world, const Poly& in, float reach, float z, int base, float emit, const std::string& name) {
    int id = base * 64 + 60; auto f = b.glowMat.find(id); int mt; if (f != b.glowMat.end()) mt = f->second; else { Mat m; m.kind = MK_GLOW; m.emit = b.sc.mats[base].emit * .085f; m.rough = .002f; m.aux = 2.2f; mt = b.glowMat[id] = b.sc.mat(m); }
    int n = (int)in.size(), nv = 7; int me = b.sc.mesh("cp_halo"); Pen p = b.sc.pen(me, mt); Poly o = offsetPoly(in, reach); std::vector<uint32_t> v; for (int j = 0; j <= nv; j++) for (int i = 0; i <= n; i++) { float t = powf((float)j / nv, 1.5f); vec2 q = lerp(in[i % n], o[i % n], t); v.push_back(p.v({q.x, q.y, z}, {0, 0, 1}, {(float)i / n, t}, {0, 0})); }
    for (int j = 0; j < nv; j++) for (int i = 0; i < n; i++) { int a = j * (n + 1) + i; p.q(v[a], v[a + n + 1], v[a + n + 2], v[a + 1]); } int q = b.sc.add(me, b.root * world, 1.f, name + "_halo"); b.sc.inst[q].emit = emit; b.sc.inst[q].tint = 0; b.sc.inst[q].mask = MASK_CAMONLY;
}
static void litLens(Bld& b, const Pen& p, float w, float h, int base, uint32_t seed) {
    const int nx = 26, ny = 13; float ax = w * (.20f + .03f * hashf(seed)), oy = h * .06f * (hashf(seed, 3u) - .5f), g0 = .85f + .3f * hashf(seed, 1u), g1 = .85f + .3f * hashf(seed, 2u); for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { float x0 = (-.5f + (float)i / nx) * w, x1 = (-.5f + (i + 1.f) / nx) * w, y0 = (-.5f + (float)j / ny) * h, y1 = (-.5f + (j + 1.f) / ny) * h, x = (x0 + x1) * .5f, y = (y0 + y1) * .5f - oy; float s2 = sqr(h * .46f), I = g0 * expf(-(sqr(x + ax) + y * y) / s2) + g1 * expf(-(sqr(x - ax) + y * y) / s2); float v = .26f + 2.3f * powf(I, 1.25f);
        Pen q = p.mt(glowStep(b, base, std::clamp((int)(logf(v / .17f) / logf(1.138f) + .5f), 0, 24))); uint32_t v0 = q.v({x0, y0, 0}, {0, 0, 1}, {x0, y0}, {0, 0}), v1 = q.v({x1, y0, 0}, {0, 0, 1}, {x1, y0}, {0, 0}), v2_ = q.v({x1, y1, 0}, {0, 0, 1}, {x1, y1}, {0, 0}), v3_ = q.v({x0, y1, 0}, {0, 0, 1}, {x0, y1}, {0, 0}); q.q(v0, v1, v2_, v3_); }
}
void key(Bld& b, const Pen& g, float w, float h, const std::string& lab, int lm, float emit, const Xf& world, const std::string& name) {
    float bz = .0026f, hz = .0072f, zc = .0062f; ew(g.mt(M_PLASTIC_BLACK), .0002f).at(0, 0, hz * .5f).plate(rrect(w + 2 * bz, h + 2 * bz, .0030f, 4), hz, .0006f, {rrect(w + .0005f, h + .0005f, .0014f, 3)});
    float cap = std::min(h * .27f, (w * .84f) / std::max(.5f, textWidth(lab, 1.05f))); size_t sp = lab.find('|'); std::string l0 = lab.substr(0, sp), l1 = sp == std::string::npos ? "" : lab.substr(sp + 1);
    if (!l1.empty()) cap = std::min(h * .25f, (w * .84f) / std::max(textWidth(l0, 1.05f), textWidth(l1, 1.05f)));
    auto txt = [&](const Pen& p, int ink) { if (l1.empty()) p.mt(ink).text(l0, cap, 0, .18f, 1.05f, .0003f); else { p.mt(ink).at(0, cap * .85f, 0).text(l0, cap, 0, .18f, 1.05f, .0003f); p.mt(ink).at(0, -cap * .85f, 0).text(l1, cap, 0, .18f, 1.05f, .0003f); } };
    float in = .0016f; Poly win = rrect(w - 2 * in, h - 2 * in, .0009f, 3); ew(g.mt(M_PLASTIC_BLACK), .0002f).at(0, 0, .0010f + zc * .5f).plate(rrect(w, h, .0012f, 3), zc, .0005f, {win});   // rims stay black: colour only comes from a lamp that is on
    if (lm < 0) { int off = M_LED_OFF; if (emit < 0) { Mat q = b.sc.mats[M_LED_OFF]; q.color = q.color * -emit; off = b.sc.mat(q); } g.mt(off).at(0, 0, zc + .0002f).face(win); txt(g.at(0, 0, zc + .0002f), markMat(b, MK_DIM_INK)); return; }
    bool sw = name.rfind("cp_lamp_", 0) == 0; int base = lm; if (sw) { int id = lm * 64 + 61; auto f = b.glowMat.find(id); if (f != b.glowMat.end()) base = f->second; else { Mat q = b.sc.mats[lm]; q.color = lm == M_LAMP_AMBER ? v3(.045f, .032f, .016f) : v3(.018f, .034f, .023f); base = b.glowMat[id] = b.sc.mat(q); } }
    vec3 wp = world.pos(); std::string nm = name; if (nm.empty()) do nm = "cp_lit_" + std::to_string(b.litNo++); while (b.sc.find(nm) >= 0);
    b.lamp(world, [&](const Pen& p) { litLens(b, p.at(0, 0, zc + .0002f), w - 2 * in, h - 2 * in, base, hash3((int)floorf(wp.x * 997), (int)floorf(wp.y * 991), (int)floorf(wp.z * 983))); txt(p.at(0, 0, zc + .0002f), M_INK_BLACK); }, base, emit, nm);
    if (sw) b.lamp(world, [&](const Pen& p) { txt(p.at(0, 0, zc + .0005f), markMat(b, MK_DIM_INK)); }, M_INK_GREY, 1, nm + "_off");
    halo(b, world, rrect(w - 2 * in, h - 2 * in, .0020f, 4), .0105f, hz + .0007f, lm, emit, nm);
}
void breakerX(const Pen& g, int style, const std::string& amps) {   // 0 in, 1 popped, 2 blanked hole, 3 large main, 4 toggle breaker, 5 locked out with a red clip, 6 white (emergency) cap
    if (style <= 1) { breaker(g, amps, style == 1); return; }
    if (style == 2) { g.mt(M_ALU_DARK).lathe({{.0072f, 0}, {.0072f, .0012f}, {.005f, .0022f}, {0, .0022f}}, .0003f, 22); return; }
    if (style == 3) { breaker(g, amps, false, .0078f); g.mt(M_INK_YELLOW).at(0, 0, .0004f).face(circle(.0142f, 40), {circle(.0128f, 40)}); return; }
    if (style == 4) { g.mt(M_PLASTIC_BLACK).at(0, 0, .0035f).box(.0120f, .0200f, .0070f, .0012f, 2); Pen t = g.at(T(0, .0010f, .0065f) * Rx(-20)); ew(t.mt(M_PLASTIC_GREY), .0006f).at(0, .0012f, .0040f).box(.0052f, .0046f, .0095f, .0010f, 2); g.mt(M_INK_WHITE).at(0, -.0066f, .0070f).text(amps, .0034f, 0, .17f, 1, .0002f); for (int q = -1; q <= 1; q += 2) screwPan(g.at(0, q * .0118f, 0), .0022f); return; }
    if (style == 5) { breaker(g, amps, true); Pen c = ew(g.mt(M_PLASTIC_RED), .0008f); c.at(0, .0010f, .0072f).plate(rrect(.0170f, .0180f, .0030f), .0018f, .0004f, {movePoly(circle(.0046f, 24), {0, -.0010f})}); c.at(0, .0140f, .0072f).plate(rrect(.0090f, .0120f, .0020f), .0014f, .0004f, {movePoly(circle(.0018f, 14), {0, .0024f})}); g.mt(M_INK_WHITE).at(0, .0072f, .0082f).text("LOCK", .0022f, 0, .18f, 1, .0002f); return; }
    breaker(g, amps, false); g.mt(M_PLASTIC_WHITE).at(0, 0, .0092f).lathe({{.0050f, -.004f}, {.0050f, .0006f}, {.0044f, .0012f}, {0, .0012f}}, .0003f, 24); g.mt(M_INK_RED).at(0, 0, .0105f).text(amps, .0038f, 0, .18f, 1, .0002f);
}
void breakerSet(const Pen& g, float w, const std::vector<std::string>& L, const std::vector<int>& A, const std::vector<int>& st) {
    int n = (int)L.size(); float p = w / n; for (int i = 0; i < n; i++) { Pen k = g.at(-w * .5f + p * (i + .5f), 0, 0); int q = i < (int)st.size() ? st[i] : 0; breakerX(k, q, std::to_string(A[i % A.size()])); label(k.at(0, q == 4 ? -.0180f : q == 3 ? -.0175f : -.0130f, 0), L[i], std::min(.0036f, p * .86f / std::max(1.f, textWidth(L[i], 1.05f)))); }
}
void breakerRow(const Pen& g, float w, const std::vector<std::string>& L, const std::vector<int>& A, int pop, int blank) {
    int n = (int)L.size(); float p = w / n; for (int i = 0; i < n; i++) { Pen k = g.at(-w * .5f + p * (i + .5f), 0, 0); if (i == blank) { k.mt(M_ALU_DARK).lathe({{.0072f, 0}, {.0072f, .0012f}, {.005f, .0022f}, {0, .0022f}}, .0003f, 22); } else breaker(k, std::to_string(A[i % A.size()]), i == pop); label(k.at(0, -.0125f, 0), L[i], .0028f); }
}
void dial(const Pen& g, float r, const std::string& title, const std::string& unit, float lo, float hi, float step, float val, vec2 ok, vec2 bad, bool sq) {
    if (sq) { g.mt(M_ALU_DARK).at(0, 0, .0012f).plate(chamferRect(r * 2.44f, r * 2.44f, r * .55f), .0024f, .0007f); for (int i = 0; i < 4; i++) screwPan(g.at((i & 1 ? 1 : -1) * r * .93f, (i & 2 ? 1 : -1) * r * .93f, .0024f), .0032f); }
    float zf = .0040f, zt = .0105f; Pen B = g.mt(M_STEEL_DARK); B.lathe({{r * 1.13f, .002f}, {r * 1.13f, zt * .8f}, {r * 1.05f, zt}, {r * 1.0f, zt}, {r * .955f, zf}}, .0006f, 72);
    { Mesh t; const int na = 60, nr = 9; for (int j = 0; j <= nr; j++) for (int i = 0; i < na; i++) { float q = r * .965f * fmaxf2(j / (float)nr, .002f), a2 = TAU * i / na; vec3 p0 = {q * cosf(a2), q * sinf(a2), 0}; t.vert(p0, normalize(v3(p0.x, p0.y, r * 2.1f)), {p0.x, p0.y}, {0, 0}); } for (int j = 0; j < nr; j++) for (int i = 0; i < na; i++) { uint32_t a0 = j * na + i, a1 = j * na + (i + 1) % na; t.quad(a0, a0 + na, a1 + na, a1, M_BOT_WHITE); } g.at(0, 0, zf).mesh(t); }   // flat face shaded like the dome of its glass (M_BOT_WHITE stands for the gloss black that weather() puts in)
    Pen k = g.at(0, 0, zf + .0003f); auto ang = [&](float v) { return lerp(-132.f, 132.f, (v - lo) / (hi - lo)); };
    if (ok.y > ok.x) k.mt(M_PLASTIC_GREEN).face(arcBand(r * .86f, r * .93f, ang(ok.x), ang(ok.y), 30)); if (bad.y > bad.x) k.mt(M_INK_RED).face(arcBand(r * .86f, r * .93f, ang(bad.x), ang(bad.y), 18));
    int n = (int)((hi - lo) / step + .5f); for (int i = 0; i <= n * 5; i++) { bool big = i % 5 == 0; float a = ang(lo + step * i / 5); Pen q = k.mt(M_INK_WHITE).at(Rz(-a) * T(0, r * (big ? .79f : .82f), .0002f)); q.face(rrect(r * (big ? .034f : .016f), r * (big ? .15f : .085f), 0)); }
    for (int i = 0; i <= n; i++) { float a = ang(lo + step * i) * DEG; char s[16]; float v = lo + step * i; snprintf(s, 16, step < 1 ? "%.1f" : "%.0f", v); k.mt(M_INK_WHITE).at(sinf(a) * r * .55f, cosf(a) * r * .55f, 0).text(s, r * .145f, 0, .17f, 1, .0002f); }
    { float tc = std::min(r * .125f, r * .92f / textWidth(title)), uc = std::min(r * .105f, r * .62f / textWidth(unit)); k.mt(M_INK_WHITE).at(0, -r * .615f, 0).text(title, tc, 0, .17f, 1, .0002f); k.mt(M_INK_YELLOW).at(0, -r * .795f, 0).text(unit, uc, 0, .16f, 1, .0002f); }
    float a = ang(val); Pen nd = g.at(T(0, 0, zf + .0022f) * Rz(-a)); nd.mt(M_PLASTIC_WHITE).plate({{-r * .035f, -r * .02f}, {r * .035f, -r * .02f}, {r * .010f, r * .80f}, {-r * .010f, r * .80f}}, .0007f, .0001f); nd.mt(M_PLASTIC_BLACK).plate({{-r * .045f, -r * .26f}, {r * .045f, -r * .26f}, {r * .035f, r * .16f}, {-r * .035f, r * .16f}}, .0009f, .0002f);
    g.mt(M_STEEL_DARK).at(0, 0, zf + .0016f).cyl(r * .09f, .0040f, .0004f, 24); float R = r * 3.2f; g.mt(M_GLASS_LENS).patch(40, 8, [=](float u, float v) { float q = r * 1.0f * (1 - v) + 1e-5f, t = u * TAU; return v3(q * cosf(t), q * sinf(t), zt - .0012f + sqrtf(R * R - q * q) - sqrtf(R * R - r * r)); }, {1, 1}, true);
}
void rotary(const Pen& g, float r, const std::vector<std::string>& pos, int sel, const std::string& title, int ink) {
    int n = (int)pos.size(); float a0 = -60.f * .5f * (n - 1), da = 60.f; if (n > 5) { da = 270.f / (n - 1); a0 = -135; }
    g.mt(M_ALU_DARK).at(0, 0, .0006f).ring(r * 1.32f, r * .4f, .0012f, .0003f, 48);
    for (int i = 0; i < n; i++) { float a = a0 + da * i; Pen q = g.mt(ink).at(Rz(-a) * T(0, r * 1.52f, .0004f)); q.face(rrect(r * .07f, r * .22f, 0)); float b = a * DEG, R = r * 1.92f; int al = sinf(b) > .35f ? -1 : (sinf(b) < -.35f ? 1 : 0); label(g.at(sinf(b) * R + (al == 0 ? 0 : -al * -.0f), cosf(b) * R, 0), pos[i], .0030f, ink, al); }
    // bar knob: turned skirt with a cast pointer bar
    float a = a0 + da * sel; Pen k = g.mt(M_PLASTIC_BLACK).at(T(0, 0, .0012f) * Rz(-a)); k.lathe({{r * 1.12f, 0}, {r * 1.12f, r * .22f}, {r * .9f, r * .42f}, {0, r * .42f}}, r * .06f, 48); Poly bar = filletPoly({{-r * .26f, -r * .98f}, {r * .26f, -r * .98f}, {r * .30f, r * .5f}, {r * .10f, r * 1.08f}, {-r * .10f, r * 1.08f}, {-r * .30f, r * .5f}}, r * .16f, 5); k.at(0, 0, r * .75f).plate(bar, r * .82f, r * .10f);
    k.mt(M_INK_WHITE).at(0, r * .62f, r * 1.16f + .0003f).face(rrect(r * .11f, r * .74f, 0)); if (!title.empty()) label(g.at(0, -r * 1.75f, 0), title, .0036f, ink);
}
void rheostat(const Pen& g, float r, float v, const std::string& title, int ink) {
    for (int i = 0; i <= 20; i++) { float a = lerp(-135, 135, i / 20.f); bool big = i % 2 == 0; g.mt(ink).at(Rz(-a) * T(0, r * (big ? 1.50f : 1.45f), .0004f)).face(rrect(r * (big ? .07f : .04f), r * (big ? .24f : .14f), 0)); if (i % 4 == 0) { float b = a * DEG; label(g.at(sinf(b) * r * 1.88f, cosf(b) * r * 1.88f, 0), std::to_string(i / 2), .0028f, ink); } }
    knob(g, r, lerp(-135, 135, v)); if (!title.empty()) label(g.at(0, -r * 2.0f, 0), title, .0034f, ink);
}
void eyeball(const Pen& g, float r, float tx, float ty) {
    g.mt(M_ALU_DARK).lathe({{r * 1.42f, 0}, {r * 1.42f, r * .10f}, {r * 1.28f, r * .26f}, {r * 1.10f, r * .26f}, {r * 1.0f, -r * .1f}}, r * .05f, 56); for (int i = 0; i < 3; i++) screwPan(g.at(Rz(120.f * i + 20) * T(r * 1.27f, 0, r * .22f)), .0028f);
    g.mt(M_PLASTIC_BLACK).at(0, 0, -r * .18f).lathe({{r * 1.02f, -r * .1f}, {r * 1.02f, 0}, {r * .4f, -r * .1f}, {0, -r * .1f}}, 0, 40);
    Pen s = g.mt(M_PLASTIC_GREY).at(Rx(tx) * Ry(ty)); std::vector<vec2> p; for (int i = 0; i <= 10; i++) { float a = lerp(-10, 48, i / 10.f) * DEG; p.push_back({r * cosf(a), r * sinf(a) - r * .16f}); } float ri = p.back().x, zi = p.back().y; p.push_back({ri * .90f, zi}); p.push_back({ri * .84f, zi - r * .4f}); p.push_back({0, zi - r * .4f}); s.lathe(p, r * .02f, 56);
    for (int i = -2; i <= 2; i++) { float x = ri * .30f * i, L = 2 * sqrtf(fmaxf2(.0001f * r * r, sqr(ri * .87f) - x * x)); s.mt(M_ALU_DARK).at(T(0, x, zi - r * .10f) * Rx(-20)).box(L, r * .045f, r * .20f, .0003f); } s.mt(M_ALU).at(0, 0, zi - r * .02f).cyl(r * .10f, r * .14f, .0006f, 20);
}
void speaker(const Pen& g, float r) {
    std::vector<Poly> hs; float p = std::max(r * .185f, .0021f), rh = p * .34f; int n = (int)(r / p) + 2; for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) { vec2 c = {(i + (j & 1) * .5f) * p, j * p * .866f}; if (length(c) + rh < r * .90f) hs.push_back(circle(rh, 10, c)); }
    ew(g.mt(M_STEEL_DARK), .00004f).at(0, 0, .0013f).plate(circle(r * 1.02f, 56), .0010f, 0, hs); g.mt(M_PLASTIC_BLACK).at(0, 0, .0003f).face(circle(r * 1.02f, 40));
    ew(g.mt(M_ALU_DARK), .0006f).lathe({{r * 1.20f, 0}, {r * 1.20f, .0022f}, {r * 1.13f, .0032f}, {r * .98f, .0032f}, {r * .935f, .0018f}}, .0003f, 64); for (int i = 0; i < 3; i++) screwPan(g.at(Rz(30.f + 120 * i) * T(r * 1.075f, 0, .0031f)), std::min(.0030f, r * .075f + .0008f));
}
void tHandle(const Pen& g, float w, const std::string& lab) {
    float h = w * .66f; Poly o = rrect(w, h, .006f), i = rrect(w * .74f, h * .56f, .005f); ew(g.mt(M_ALU_DARK), .002f).at(0, 0, .001f).plate(o, .002f, .0005f, {i}); Pen t = g.at(0, 0, .002f);
    hazardBar(t.at(0, h * .39f, 0), w * .90f, h * .14f, w * .16f); hazardBar(t.at(0, -h * .39f, 0), w * .90f, h * .14f, w * .16f); for (int s = -1; s <= 1; s += 2) screwPan(t.at(s * w * .435f, 0, 0), .0036f);
    g.mt(M_PLASTIC_BLACK).at(0, 0, .0003f).face(i); g.mt(M_STEEL).at(0, 0, .008f).cyl(w * .035f, .016f, .0006f, 20); g.mt(M_STEEL_DARK).at(0, 0, .0022f).ring(w * .07f, w * .036f, .004f, .0006f, 24);
    Pen k = ew(g.mt(M_YELLOW_RAIL), .0010f).at(0, 0, .021f); const float a = w * .30f, rr = w * .058f;   // turned bar: plain barrel for the word, two grooves, waisted finger grips, bulbous ends; the stem ends inside it
    { std::vector<vec2> q; auto P = [&](float r2, float x) { q.push_back({rr * r2, a * x}); }; q.push_back({0, -a * 1.10f}); P(.55f, -1.10f); P(.92f, -1.045f); P(1.10f, -.96f); P(1.12f, -.88f); P(1.02f, -.79f); P(.90f, -.70f); P(.88f, -.62f); P(.95f, -.545f); P(1.08f, -.510f); P(1.08f, -.480f); P(.93f, -.470f); P(.93f, -.445f); P(1.0f, -.435f); size_t m = q.size(); P(1.0f, 0); for (size_t i = m; i-- > 0;) q.push_back({q[i].x, -q[i].y}); k.at(Ry(90)).lathe(q, .0004f, 48); }
    ew(g.mt(M_STEEL), .0006f).at(0, 0, .0105f).lathe({{w * .048f, -.0085f}, {w * .040f, -.0070f}, {w * .032f, -.0040f}, {w * .032f, .0085f}, {0, .0085f}}, .0004f, 28);
    { Mesh t; Pen{&t, {}, M_INK_BLACK}.text("PULL", rr * .92f, 0, .18f, 1.25f, 0);
      for (int it = 0; it < 7; it++) { size_t nt = t.M.size(); for (size_t q = 0; q < nt; q++) { uint32_t v[3] = {t.I[3 * q], t.I[3 * q + 1], t.I[3 * q + 2]}; int e = 0; float best = 0; for (int j = 0; j < 3; j++) { float d = fabsf(t.P[v[j]].y - t.P[v[(j + 1) % 3]].y); if (d > best) { best = d; e = j; } } if (best < rr * .16f) continue; uint32_t a = v[e], c = v[(e + 1) % 3], d = v[(e + 2) % 3], mm = t.vert((t.P[a] + t.P[c]) * .5f, {0, 0, 1}, {0, 0}, (t.A[a] + t.A[c]) * .5f); t.I[3 * q] = a; t.I[3 * q + 1] = mm; t.I[3 * q + 2] = d; t.tri(mm, c, d, t.M[q]); } }   // split so the letters follow the bar
      for (size_t i = 0; i < t.P.size(); i++) { float a = t.P[i].y / rr, R = rr + .0003f; t.N[i] = {0, sinf(a), cosf(a)}; t.P[i] = {t.P[i].x, R * sinf(a), R * cosf(a)}; } k.at(Rx(25)).mesh(t); } if (!lab.empty()) label(g.at(0, -h * .5f - .0055f, 0), lab, .0036f);
}
void grabBar(const Pen& g, float L, float h, float r, int gm) {
    float l = L * .5f; Pen k = g.mt(M_ALU); k.tube(fillet({{-l, 0, .002f}, {-l, 0, h}, {l, 0, h}, {l, 0, .002f}}, h * .72f, 10), r * .82f, 24);
    float gl = L * .60f; g.mt(gm).at(T(0, 0, h) * Ry(90)).lathe([&] { std::vector<vec2> p = {{r * .8f, -gl * .5f}, {r * 1.22f, -gl * .5f}}; int n = 14; for (int i = 0; i < n; i++) { float a = -gl * .5f + .006f + (gl - .012f) * i / n, d = (gl - .012f) / n; p.push_back({r * 1.12f, a}); p.push_back({r * 1.12f, a + d * .62f}); p.push_back({r * 1.01f, a + d * .70f}); p.push_back({r * 1.01f, a + d * .94f}); } p.push_back({r * 1.22f, gl * .5f - .004f}); p.push_back({r * 1.22f, gl * .5f}); p.push_back({r * .8f, gl * .5f}); return p; }(), .0004f, 28);
    for (int s = -1; s <= 1; s += 2) { Pen f = g.mt(M_ALU_DARK).at(s * l, 0, 0); f.at(0, 0, .003f).plate(filletPoly({{-r * 2.1f, -r * 1.5f}, {r * 2.1f, -r * 1.5f}, {r * 2.1f, r * 1.5f}, {-r * 2.1f, r * 1.5f}}, r * .7f), .006f, .0012f); f.lathe({{r * 1.35f, .006f}, {r * 1.15f, .012f}, {r * 1.10f, .018f}, {r * .84f, .018f}}, .0008f, 28); for (int q = -1; q <= 1; q += 2) screwSocket(f.at(q * r * 1.62f, 0, .006f), r * .28f); }
}
void flood(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name) {
    float r = .013f; g.mt(M_ALU_DARK).lathe({{0, -.034f}, {r * .72f, -.034f}, {r * .72f, -.028f}, {r * .95f, -.022f}, {r * 1.0f, 0}, {r * 1.25f, .010f}, {r * 1.25f, .016f}, {r * 1.16f, .016f}, {r * .95f, .004f}}, .0006f, 40); for (int i = 0; i < 4; i++) g.mt(M_ALU_DARK).at(0, 0, -.021f + i * .0042f).ring(r * 1.14f, r * .8f, .0014f, .0003f, 36);
    g.mt(M_CHROME).lathe({{r * 1.0f, .005f}, {r * .7f, -.002f}, {r * .4f, -.004f}}, 0, 32); g.mt(M_GLASS_LENS).at(0, 0, .0105f).face(circle(r * 1.17f, 36));
    b.lamp(world, [&](const Pen& p) { p.at(0, 0, .001f).lathe({{r * .62f, -.004f}, {r * .60f, .0005f}, {r * .35f, .003f}, {0, .0038f}}, 0, 24); }, M_LAMP_WARM, emit, name);
}
void cardClip(const Pen& g, float w, float h, const std::string& title, const std::vector<std::string>& L, int ticked) {
    g.mt(M_ALU_BRUSHED).at(0, 0, .0010f).plate(rrect(w + .010f, h + .016f, .006f), .0020f, .0005f, {movePoly(slot(.026f, .008f), {0, -h * .5f - .0025f})});
    Pen c = g.mt(M_PAPER); auto bend = [=](float x, float y) { float u = saturate((y * -1.f + h * .5f) / h), s = saturate((x + w * .5f) / w); return .0026f + .0045f * u * u * u * (.35f + .65f * s); };   // card lifts at the free lower corner
    c.patch(12, 20, [=](float u, float v) { float x = (u - .5f) * w, y = (v - .5f) * h; return v3(x, y, bend(x, y)); }, {w, h}); c.patch(12, 20, [=](float u, float v) { float x = (.5f - u) * w, y = (v - .5f) * h; return v3(x, y, bend(x, y) - .0004f); }, {w, h});
    Mesh t; Pen p{&t, {}, M_INK_BLACK}; float m = w * .07f, y = h * .5f - .021f; p.at(-w * .5f + m, y, 0).text(title, .0066f, -1, .20f, 1.05f, .0005f); y -= .0095f; p.at(-w * .5f + m, y, 0).text("REV 14  TUG 9", .0036f, -1, .15f, 1.05f, .0005f); y -= .0058f; p.mt(M_INK_RED).at(0, y, .0005f).face(rrect(w - 2 * m, .0011f, 0)); y -= .0105f;
    float st = std::min(.0150f, (y + h * .5f - .005f) / (L.size() - .3f)); for (size_t i = 0; i < L.size(); i++) { if (L[i][0] == '=') { p.mt(M_INK_RED).at(-w * .5f + m, y, 0).text(L[i].substr(1), .0040f, -1, .18f, 1.05f, .0005f); p.mt(M_INK_RED).at(0, y - .0050f, .0005f).face(rrect(w - 2 * m, .0006f, 0)); y -= st; continue; } p.at(-w * .5f + m, y, .0005f).face(rrect(.0062f, .0062f, .0006f), {rrect(.0050f, .0050f, .0004f)}); p.at(-w * .5f + m + .0095f, y, 0).text(L[i], .0043f, -1, .17f, 1.05f, .0005f);
        if ((int)i < ticked) { Pen q = p.mt(M_INK_BLUE).at(-w * .5f + m, y, .0009f); q.face({{-.0030f, .0004f}, {-.0008f, -.0030f}, {.0052f, .0052f}, {.0044f, .0056f}, {-.0007f, -.0013f}, {-.0024f, .0012f}}); } y -= st; }
    for (auto& q : t.P) q.z += bend(q.x, q.y); g.mesh(t);
    // spring clip: pressed plate, coil, lever ears
    Pen s = g.mt(M_STEEL).at(0, h * .5f + .001f, 0); s.at(T(0, -.001f, .0062f) * Rx(6)).plate(filletPoly({{-w * .34f, -.009f}, {w * .34f, -.009f}, {w * .30f, .010f}, {-w * .30f, .010f}}, .003f), .0012f, .0004f); s.at(T(0, .010f, .0065f) * Ry(90)).cyl(.0030f, w * .52f, .0004f, 18); springCoil(g.at(T(-w * .12f, h * .5f + .011f, .0065f) * Ry(90)), .0038f, .0006f, w * .24f, 9, M_STEEL_DARK); s.at(T(0, .017f, .0105f) * Rx(38)).plate(filletPoly({{-w * .20f, -.007f}, {w * .20f, -.007f}, {w * .14f, .008f}, {-w * .14f, .008f}}, .003f), .0012f, .0004f);
}
static float handWidth(const std::string& s) { return textWidth(s) * .97f + .25f; }
void note(const Pen& g, float w, float h, const std::vector<std::string>& L, uint32_t seed, int paper, int ink, float weight) {
    auto bend = [=](float x, float y) { float v = saturate((-y - x * .5f) / (h * .5f + w * .25f) - .4f); return .0008f + .013f * v * v + .0005f * gnoise(v3(x * 70, y * 70, seed * 1.3f)) + .0006f; };
    Pen c = g.mt(paper < 0 ? (int)M_PAPER : paper); c.patch(20, 20, [=](float u, float v) { float x = (u - .5f) * w, y = (v - .5f) * h; return v3(x, y, bend(x, y)); }, {w, h}); c.patch(20, 20, [=](float u, float v) { float x = (.5f - u) * w, y = (v - .5f) * h; return v3(x, y, bend(x, y) - .0003f); }, {w, h});
    Mesh t; Pen p{&t, {}, ink < 0 ? (int)M_INK_BLUE : ink}; float st = h * .70f / L.size(), y = h * .5f - h * .20f - st * .3f; Rng R(seed); int li = 0; for (auto& s : L) { float cap = std::min(st * .66f, w * .82f / handWidth(s)); hand(p.at(T(-w * .43f + R.r(0, w * .05f), y, .0001f) * Rz(R.r(-1.f, 4.f))), s, cap, seed * 5 + li++, weight); y -= st; } for (auto& q : t.P) q.z += bend(q.x, q.y); g.mesh(t);
    tape(g.at(T(-w * .04f, h * .47f, .0011f) * Rz(-4)), w * .62f, h * .20f, M_TAPE_YELLOW, seed);
}
void catSticker(const Pen& g, float r) {
    g.mt(M_PLASTIC_WHITE).at(0, 0, .0002f).plate(circle(r, 56), .0004f, .0001f); Pen k = g.at(0, 0, .0004f); k.mt(M_INK_ORANGE).at(0, 0, .0004f).face(circle(r * .92f, 56), {circle(r * .60f, 48)});
    // curved lettering on the ring
    auto arcText = [&](const std::string& s, float R, float a0, float cap, bool bottom) { float W = textWidth(s, 1.3f) * cap, x = 0; for (size_t i = 0; i < s.size(); i++) { std::string c(1, s[i]); float w = textWidth(c) * cap, a = a0 + (bottom ? -1 : 1) * ((x + w * .5f - W * .5f) / R) / DEG; Pen q = k.mt(M_INK_WHITE).at(Rz(-a) * T(0, R, 0) * Rz(bottom ? 180 : 0)); q.text(c, cap, 0, .19f, 1, .0008f); x += w + .30f * cap; } };
    arcText("NINE LIVES", r * .76f, 0, r * .19f, false); arcText("TUG 9", r * .76f, 180, r * .19f, true);
    // cat face
    Poly head = filletPoly({{-.40f, -.05f}, {-.24f, -.36f}, {.24f, -.36f}, {.40f, -.05f}, {.40f, .46f}, {.20f, .24f}, {-.20f, .24f}, {-.40f, .46f}}, .07f, 4); for (auto& q : head) q = q * r; k.mt(M_INK_BLACK).at(0, 0, .0004f).face(head);
    for (int s = -1; s <= 1; s += 2) { Poly e; for (int i = 0; i < 16; i++) { float a = TAU * i / 16; e.push_back(v2(s * .17f + .085f * cosf(a), .03f + .055f * sinf(a)) * r); } k.mt(M_INK_YELLOW).at(0, 0, .0007f).face(e); k.mt(M_INK_BLACK).at(s * .17f * r, .03f * r, .0010f).face(rrect(r * .03f, r * .09f, r * .014f));
        for (int j = -1; j <= 1; j++) k.mt(M_INK_WHITE).at(T(s * .27f * r, (-.14f + j * .035f) * r, .0008f) * Rz(s * j * 12.f)).face(rrect(r * .20f, r * .012f, 0)); }
    k.mt(M_INK_ORANGE).at(0, -.10f * r, .0008f).face({{0, -.035f * r}, {.045f * r, .025f * r}, {-.045f * r, .025f * r}});
}
void ribbonClip(const Pen& g, float w) { g.mt(M_PLASTIC_BLACK).at(0, 0, .0012f).plate(rrect(w * 1.5f, w * .9f, .002f), .0024f, .0006f); g.mt(M_PLASTIC_BLACK).at(0, 0, w * .32f).box(w * 1.1f, w * .32f, .0018f, .0006f); }
static void stroke(const Pen& g, float L, float t, float bow, float ph, int n = 9) { Poly p; for (int j = 0; j <= n; j++) { float u = (float)j / n; p.push_back({(u - .5f) * L, bow * sinf(u * PI) - t * powf(sinf(u * PI), .6f) * (.7f + .4f * gnoise(v3(u * 5, ph, 0)))}); } for (int j = n - 1; j > 0; j--) { float u = (float)j / n; p.push_back({(u - .5f) * L, bow * sinf(u * PI) + t * powf(sinf(u * PI), .6f)}); } g.face(p); }
void worn(const Pen& g, float w, float h, uint32_t seed, float amount) {   // handled zone: hairlines left by rings, tools and glove cuffs, crossing at shallow angles and crowding the middle
    Rng R(seed); int n = std::max(10, (int)(amount * 30)); float base = w > h ? 0.f : 90.f; for (int i = 0; i < n; i++) { float a = R.r(0, TAU), q = R.f(); vec2 c = v2(cosf(a) * w * .5f, sinf(a) * h * .5f) * q; float L = std::min(R.r(.003f, .011f), std::max(w, h) * .45f) * (1.2f - q * .6f); stroke(g.mt(i % 4 ? M_TITANIUM : M_INK_GREY).at(T(c.x, c.y, .00016f + (i % 3) * .00004f) * Rz(base + R.r(-34, 34))), L, R.r(.00004f, .00010f), R.r(-.0006f, .0006f), i, 5); }
}
void scuffs(const Pen& g, float w, float h, uint32_t seed, float amount) {   // boots: families of parallel, slightly curved rubber streaks
    Rng R(seed); int n = 2 + (int)(amount * w * 14); for (int i = 0; i < n; i++) { float L = std::min(w * .7f, R.r(.025f, .070f)), an = R.r(-26, 26); vec2 c = {R.r(-.5f, .5f) * (w - L), -h * .5f + .004f + std::max(0.f, h - .010f - L * .22f) * powf(R.f(), 1.6f)}; int m = 2 + R.i(4); for (int j = 0; j < m; j++) stroke(g.mt(M_INK_GREY).at(T(c.x + R.r(-.004f, .004f), std::min(h * .5f - .002f, c.y + j * R.r(.0011f, .0026f)), .00016f + j * .00003f) * Rz(an + R.r(-2, 2))), L * R.r(.45f, 1.f), R.r(.0002f, .0007f), L * .05f, i * 7 + j); }
}
void hand(const Pen& g, const std::string& s, float cap, uint32_t seed, float wt) {
    Rng R(seed * 13 + 5); float x = 0; for (char ch : s) { if (ch == ' ') { x += .44f; continue; } std::string c(1, ch); float sc = R.r(.90f, 1.12f), by = R.r(-.06f, .05f), sl = .20f + R.r(-.05f, .05f), rt = R.r(-.05f, .05f); for (auto& st : textStrokes(c)) { Path p; for (auto q : st) p.push_back({x + q.x * sc * .90f + sl * q.y, q.y * sc + by + rt * q.x, 0}); if (p.size() == 1) { g.at(p[0].x * cap, (p[0].y - .5f) * cap, .0004f).face(circle(wt * cap * 1.1f, 8)); continue; } if (p.size() > 2 && p.size() < 6) p = fillet(p, .09f, 3); p = resample(p, .055f); int n = (int)p.size(); if (n < 2) continue; for (auto& q : p) q = q + v3(gnoise(v3(q.x * 2.3f, q.y * 2.3f, seed * .7f)), gnoise(v3(q.x * 2.3f + 9, q.y * 2.3f, seed * .7f)), 0) * .055f;
            std::vector<uint32_t> v; for (int i = 0; i < n; i++) { vec3 d = normalize(p[std::min(n - 1, i + 1)] - p[std::max(0, i - 1)]); float w = wt * (.72f + .35f * gnoise(v3(p[i].x * 3, p[i].y * 3, 4.f)) + .28f * sinf(PI * i / (n - 1.f))); vec3 o = v3(-d.y, d.x, 0) * w; for (int k = 0; k < 2; k++) { vec3 q = p[i] + o * (k ? 1.f : -1.f); v.push_back(g.v({q.x * cap, (q.y - .5f) * cap, .0004f}, {0, 0, 1}, {q.x, q.y}, {0, 0})); } } for (int i = 0; i + 1 < n; i++) g.q(v[2 * i], v[2 * i + 2], v[2 * i + 3], v[2 * i + 1]); }
        x += textWidth(c) * sc * .90f + R.r(.17f, .27f); }
}
void oddRivet(const Pen& g, float d, uint32_t seed) { float q = hashf(seed, 91u); if (q < .80f) rivet(g, d * (1 + .08f * (hashf(seed, 7u) - .5f))); else if (q < .91f) screwPan(g, d * .95f, q < .86f ? M_STEEL : M_STEEL_DARK); else if (q < .96f) hexBolt(g, d * .85f); else { g.mt(M_PLASTIC_BLACK).at(0, 0, .0002f).face(circle(d * .5f, 12)); g.mt(M_ALU).ring(d * .72f, d * .5f, .0006f, .0001f, 14); } }
Xf& ballBase(const Scene* sc) { static std::map<const Scene*, Xf> m; return m[sc]; }
void tapeLabel(const Pen& g, float w, float h, const std::string& s, uint32_t seed) {
    tape(g, w, h, M_TAPE_YELLOW, seed); (void)g.at(-std::min(h * .56f, w * .84f / handWidth(s)) * handWidth(s) * .5f, 0, .0003f); hand(g.mt(M_INK_BLACK).at(T(0, 0, .0018f) * Rz(hashf(seed) * 3 - 1.5f) * T(-std::min(h * .56f, w * .84f / handWidth(s)) * handWidth(s) * .5f, 0, 0)), s, std::min(h * .56f, w * .84f / handWidth(s)), seed, .075f);
}
void buckle(const Pen& g, float w) { Pen k = ew(g.mt(M_STEEL), w * .02f); k.at(0, 0, .0016f).plate(rrect(w * .95f, w * 1.32f, w * .12f), .0030f, .0008f, {movePoly(rrect(w * .24f, w * 1.04f, w * .03f), {-w * .23f, 0}), movePoly(rrect(w * .24f, w * 1.04f, w * .03f), {w * .23f, 0})}); }
int markMat(Bld& b, Mark k, int) { int id = -1 - (int)k * 8; auto f = b.glowMat.find(id); if (f != b.glowMat.end()) return f->second; Mat m; m.kind = MK_DECAL; m.rough = .6f; m.wear = .1f; m.noise = 1.5f; m.color = k == MK_DIM_INK ? v3(.30f, .295f, .27f) : v3(.060f, .056f, .050f); return b.glowMat[id] = b.sc.mat(m); }
void blob(Bld& b, const Pen& g, float w, float h, Mark k, uint32_t seed, float lift, int) { if (k != MK_BOOT) return; int n = 2 + (int)(hashf(seed) * 3); for (int j = 0; j < n; j++) stroke(g.mt(markMat(b, MK_BOOT)).at(0, (j - (n - 1) * .5f) * h * .34f, lift + j * .00003f), w * (.55f + .4f * hashf(seed, 3u + j)), std::min(.0011f, h * .09f), w * .045f, seed * .37f + j); }
void rub(Bld&, const Pen&, float, float, uint32_t) {}            // paint rubbed to metal: left to the paint shader (edge attribute)
void rubTube(Bld&, const Pen&, const Path&, float, uint32_t) {}
void bootMarks(Bld& b, const Pen& g, float w, float h, uint32_t seed, bool) { Rng R(seed); int n = 2 + (int)(w * 15); for (int i = 0; i < n; i++) { float L = std::min(w * .7f, R.r(.028f, .080f)), an = R.r(-22, 22), H = R.r(.006f, .013f); blob(b, g.at(T(R.r(-.5f, .5f) * (w - L), -h * .5f + H * .6f + std::max(0.f, h - 1.3f * H - L * .38f) * powf(R.f(), 1.5f), 0) * Rz(an)), L, H, MK_BOOT, seed * 31 + i, .00026f); } }
void cornerAngle(const Pen& g, vec3 lo, vec3 hi, int sx, int sy, float L, float t, float bend) {
    const float m = (float)(-sx * sy); std::vector<vec2> q = {{0, 0}, {L, 0}, {L, t}, {t, t}, {t, L}, {0, L}}, p; float ar = 0; for (auto v : q) p.push_back({-m * v.x, -v.y}); for (size_t i = 0; i < p.size(); i++) ar += cross(p[i], p[(i + 1) % p.size()]); if (ar < 0) std::reverse(p.begin(), p.end());
    g.sweep({lo, lerp(lo, hi, .5f), hi}, prof(p, bend, true, 28, 3, .0020f), false, {0, (float)sy, 0});
}
void hoodLamp(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name) {
    const float r = .0160f; Pen k = g; k.mt(M_ALU_DARK).lathe({{0, -.030f}, {r * .62f, -.030f}, {r * .70f, -.027f}, {r * 1.05f, -.016f}, {r * 1.14f, -.004f}, {r * 1.14f, .0035f}, {r * 1.02f, .0035f}, {r * 1.0f, -.002f}}, .0006f, 48); for (int i = 0; i < 4; i++) k.mt(M_ALU_DARK).at(0, 0, -.0255f + i * .0038f).ring(r * (.92f + .07f * i), r * .55f, .0013f, .0003f, 40);
    k.mt(M_ALU).lathe({{r * 1.10f, -.0020f}, {r * 1.30f, -.0020f}, {r * 1.32f, .0010f}, {r * 1.28f, .0052f}, {r * 1.16f, .0062f}, {r * 1.02f, .0040f}, {r * 1.00f, .0010f}}, .0005f, 64); for (int i = 0; i < 6; i++) screwPan(k.at(Rz(30.f + 60 * i) * T(r * 1.18f, 0, .0056f)), .0019f);
    k.mt(M_CHROME).lathe({{r * 1.0f, .0015f}, {r * .75f, -.0060f}, {r * .30f, -.0085f}, {0, -.0085f}}, 0, 40);
    b.lamp(world, [&](const Pen& p) { const int n = 104; auto z = [&](float q) { return .0004f + .0036f * sqrtf(fmaxf2(0.f, 1 - q * q)); };   // pressed lens: frosted bulb in the middle, its dark collar, the bowl behind with the bulb's ring-shaped reflection, fine concentric ribs over all of it
        auto f = [](float q) { const float bulb = 6.5f * (1 - smoothstep(.145f, .215f, q)), glow = .75f * expf(-sqr(fmaxf2(0.f, q - .19f) / .10f)), bowl = .13f + .30f * expf(-sqr((q - .66f) / .15f)) - .07f * smoothstep(.86f, .96f, q), s = (q - .235f) / .0800f, rib = q > .235f ? .66f + .68f * powf(.5f + .5f * cosf(s * TAU), 1.4f) : 1.f, collar = 1 - .62f * expf(-sqr((q - .232f) / .014f)); return (bulb + (glow + bowl) * rib) * collar; };
        for (int i = 0; i < n; i++) { const float a = .96f * i / n, c = .96f * (i + 1) / n; p.mt(lampStep(b, M_LAMP_WARM, f((a + c) * .5f))).lathe({{r * c, z(c)}, {std::max(1e-6f, r * a), z(a)}}, 0, 60); } }, M_LAMP_WARM, emit, name);
    for (int i = 0; i < 2; i++) k.mt(M_STEEL_DARK).at(Rz(45.f + 90 * i)).tube({{-r * 1.12f, 0, .0050f}, {-r * .6f, 0, .0066f}, {0, 0, .0070f}, {r * .6f, 0, .0066f}, {r * 1.12f, 0, .0050f}}, .00055f, 8); k.mt(M_STEEL_DARK).at(0, 0, .0067f).torus(r * .46f, .00055f, 40, 8);
    halo(b, world, circle(r * 1.0f, 40), .020f, .0060f, M_LAMP_WARM, emit, name);
}
void stripLamp(Bld& b, const Pen& g, const Xf& world, float L, float emit, const std::string& name, bool lit) {   // shallow reflector under a bare tube; the low side faces -y (the pilot), so the lit tube shows above it
    g.mt(M_ALU).sweep({{-L * .5f - .006f, 0, 0}, {0, 0, 0}, {L * .5f + .006f, 0, 0}}, pf({{-.0058f, -.0088f}, {.0058f, -.0088f}, {.0080f, -.0056f}, {.0082f, -.0036f}, {.0071f, -.0036f}, {.0048f, -.0070f}, {-.0050f, -.0070f}, {-.0074f, -.0036f}, {-.0080f, .0064f}, {-.0092f, .0064f}, {-.0086f, -.0050f}}, .0012f, true, 24, 3), false, {0, 0, 1});
    for (int q = -1; q <= 1; q += 2) { Pen k = g.at(T(q * (L * .5f + .0040f), 0, .0010f) * Ry(90.f * q)); ew(k.mt(lit ? M_BOT_WHITE : M_PLASTIC_BLACK), .0008f).lathe({{0, -.0060f}, {.0066f, -.0060f}, {.0066f, .0040f}, {.0052f, .0062f}, {0, .0062f}}, .0010f, 32); k.mt(M_ALU).at(0, 0, -.0070f).ring(.0062f, .0044f, .0030f, .0004f, 32); screwPan(k.at(0, 0, .0062f), .0026f); }
    auto tube = [&](const Pen& p, bool on) { const int n = 24; for (int i = 0; i < n; i++) { float x0 = (-.5f + (float)i / n) * (L - .008f), x1 = (-.5f + (i + 1.f) / n) * (L - .008f), m = fabsf((x0 + x1) / L); (on ? p.mt(glowStep(b, M_LAMP_WARM, std::clamp((int)(20 - 12 * m * m * m * m), 0, 24))) : p.mt(m > .86f ? M_PLASTIC_BLACK : M_PLASTIC_WHITE)).tube({{x0, 0, .0014f}, {x1, 0, .0014f}}, .0044f, 18, false, false); } };
    if (!lit) { tube(g, false); return; }
    // burning tube: white-hot along the side turned to the pilot, amber at the limbs, blackened glass at the ends; its glow lies over the holder
    const vec3 eye = inverse(world).pt({0, 0, 0}); const float a0 = atan2f(eye.z - .0014f, eye.y);
    b.lamp(world, [&](const Pen& p) { const int nx = 56, na = 40; const float R = .0044f, l = L - .008f; for (int i = 0; i < nx; i++) for (int j = 0; j < na; j++) { const float x0 = (-.5f + (float)i / nx) * l, x1 = (-.5f + (i + 1.f) / nx) * l, b0 = a0 + TAU * j / na, b1 = a0 + TAU * (j + 1) / na, am = TAU * (j + .5f) / na, c = fmaxf2(0.f, cosf(am)), end = (l * .5f - fabsf((x0 + x1) * .5f)) / l; const float f = (.16f + 5.6f * powf(c, 5.f) + .55f * c) * (.05f + .95f * smoothstep(.004f, .085f, end)); Pen q = p.mt(lampStep(b, M_LAMP_WARM, f)); auto V = [&](float x, float a) { vec3 nn = {0, cosf(a), sinf(a)}; return q.v(v3(x, 0, .0014f) + nn * R, nn, {x, a}, {0, 0}); }; uint32_t v0 = V(x0, b0), v1 = V(x1, b0), v2_ = V(x1, b1), v3_ = V(x0, b1); q.q(v0, v1, v2_, v3_); } }, M_LAMP_WARM, emit, name);
    { const vec3 c = world.pt({0, 0, .0014f}), n = normalize(-c); halo(b, frame(c + n * .0052f, n, normalize(cross(n, world.col(0)))), rrect(L - .014f, .0070f, .0034f, 6), .0200f, 0, M_LAMP_WARM, emit * 2.6f, name); }
}
void clipLamp(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name) {
    const float r = .0165f; g.mt(M_YELLOW_RAIL).lathe({{.0050f, -.0330f}, {.0072f, -.0320f}, {.0078f, -.0240f}, {.0110f, -.0190f}, {r * .98f, -.0050f}, {r * 1.10f, .0060f}, {r * 1.14f, .0066f}, {r * 1.10f, .0076f}, {r * 1.04f, .0062f}, {r * .90f, -.0050f}, {.0080f, -.0160f}}, .0006f, 56); for (int i = 0; i < 8; i++) g.mt(M_PLASTIC_BLACK).at(Rz(45.f * i) * T(.0089f, 0, -.0215f) * Ry(52)).face(slot(.0052f, .0013f, 3)); g.mt(M_PLASTIC_BLACK).lathe({{0, -.0390f}, {.0044f, -.0390f}, {.0052f, -.0370f}, {.0052f, -.0325f}}, .0006f, 28); g.mt(M_PLASTIC_RED).at(T(0, .0060f, -.0360f) * Rx(-90)).cyl(.0016f, .0034f, .0004f, 14);
    b.lamp(world, [&](const Pen& p) { const int n = 72; const float R = r * 1.035f; auto z = [&](float q) { return -.0105f + .0166f * powf(q, 2.4f) + .0060f * sqrtf(fmaxf2(0.f, 1 - sqr(fminf2(1.f, q / .34f)))); };   // white enamel bowl with a round frosted bulb standing in it
        auto f = [](float q) { return 4.6f * (1 - smoothstep(.25f, .33f, q)) + (.10f + .55f * expf(-sqr(fmaxf2(0.f, q - .34f) / .16f)) + .14f * smoothstep(.55f, .85f, q)) * (1 - .55f * expf(-sqr((q - .365f) / .020f))) * (1 - .55f * smoothstep(.72f, 1.f, q)); };
        for (int i = 0; i < n; i++) { const float a = (float)i / n, c = (i + 1.f) / n; p.mt(lampStep(b, M_LAMP_COLD, f((a + c) * .5f))).lathe({{R * c, z(c)}, {std::max(1e-6f, R * a), z(a)}}, 0, 52); } }, M_LAMP_COLD, emit, name);
    halo(b, world, circle(r * .95f, 40), .0150f, .0085f, M_LAMP_COLD, emit * .7f, name);
}
void hexBolt(const Pen& g0, float d, int mat) {
    vec3 p = g0.xf.pos(); Pen g = g0.mt(mat).at(Rz(hashf(hash3((int)floorf(p.x * 997), (int)floorf(p.y * 991), (int)floorf(p.z * 983))) * 360.f)); const float R = d * .92f, h = d * .62f, z = d * .12f; Prof w = prof({{d * 1.05f, 0}, {d * 1.05f, d * .09f}, {d * 1.0f, z}, {d * .70f, z}}, 0, false, 20); g.latheP(w, 20);
    Poly hx = ngon(R, 6), tp = ngon(R * .84f, 18); for (int i = 0; i < 6; i++) { vec2 a = hx[i], b = hx[(i + 1) % 6]; vec3 n = normalize(v3(a.x + b.x, a.y + b.y, 0)); uint32_t v0 = g.v({a.x, a.y, z}, n, {0, 0}, {0, 0}), v1 = g.v({b.x, b.y, z}, n, {0, 0}, {0, 0}), v2_ = g.v({b.x, b.y, z + h * .86f}, n, {0, 0}, {1, 0}), v3_ = g.v({a.x, a.y, z + h * .86f}, n, {0, 0}, {1, 0}); g.q(v0, v1, v2_, v3_);
        vec3 c = normalize(n * .55f + v3(0, 0, 1)); uint32_t e0 = g.v({a.x, a.y, z + h * .86f}, c, {0, 0}, {1, 0}), e1 = g.v({b.x, b.y, z + h * .86f}, c, {0, 0}, {1, 0}); uint32_t t[4]; for (int k = 0; k < 4; k++) { vec2 q = tp[(i * 3 + k) % 18]; t[k] = g.v({q.x, q.y, z + h}, c, {0, 0}, {.4f, 0}); } g.t(e0, e1, t[3]); for (int k = 2; k >= 0; k--) g.t(e0, t[k + 1], t[k]); }
    g.at(0, 0, z + h).face(tp);
}
void gland(const Pen& g, float r) {   // cable gland on a bulkhead plate, cable leaves along +Z
    g.mt(M_ALU_DARK).at(0, 0, .0018f).plate(rrect(r * 5.2f, r * 5.2f, r * .8f), .0036f, .0009f); for (int i = 0; i < 4; i++) screwPan(g.at((i & 1 ? 1 : -1) * r * 2.0f, (i & 2 ? 1 : -1) * r * 2.0f, .0036f), std::max(.0028f, r * .32f));
    g.mt(M_BRASS).at(0, 0, .0036f + r * .5f).plate(ngon(r * 1.75f, 6, 11), r, r * .12f); g.mt(M_RUBBER_BLACK).at(0, 0, .0036f + r).lathe({{r * 1.45f, 0}, {r * 1.40f, r * .5f}, {r * 1.12f, r * 1.3f}, {r * 1.05f, r * 2.0f}, {r * .9f, r * 2.0f}}, r * .08f, 28);
}
void dog(const Pen& g, float s) {   // hatch dog: pivot block, swinging hook, over-centre link
    g.mt(M_ALU_DARK).at(0, 0, s * .10f).plate(rrect(s * .9f, s * 1.1f, s * .12f), s * .20f, s * .03f); for (int i = 0; i < 4; i++) screwSocket(g.at((i & 1 ? 1 : -1) * s * .32f, (i & 2 ? 1 : -1) * s * .42f, s * .2f), s * .10f);
    for (int k = -1; k <= 1; k += 2) g.mt(M_ALU).at(xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {k * s * .22f, 0, s * .2f})).plate(filletPoly({{-s * .30f, 0}, {s * .30f, 0}, {s * .16f, s * .46f}, {-s * .16f, s * .46f}}, s * .10f), s * .08f, s * .015f);
    g.mt(M_STEEL).at(T(0, 0, s * .50f) * Ry(90)).cyl(s * .085f, s * .62f, s * .015f, 20); g.mt(M_STEEL).at(xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, s * .2f})).plate(filletPoly({{-s * .18f, s * .16f}, {s * .62f, s * .10f}, {s * 1.02f, s * -.04f}, {s * 1.08f, s * .14f}, {s * .70f, s * .36f}, {s * .16f, s * .48f}, {-s * .18f, s * .44f}}, s * .06f), s * .26f, s * .03f);
}
// ---- round 5: wheels, rails, canvas, dirt that lives in the paint
void handWheel(const Pen& g, float R, int n, int mat, bool taped) {
    const bool big = R > .08f; const float r = R * .085f; const int nu = big ? 216 : 80, nv = big ? 24 : 12; Pen k = ew(g.mt(mat), R * .006f);
    k.patch(nu, nv, [=](float u, float v) { float a = u * TAU, q = v * TAU; return v3((R + r * cosf(q)) * cosf(a), (R + r * cosf(q)) * sinf(a), r * .94f * sinf(q)); }, {TAU * R, TAU * r}, true, true, [=](float u, float v) { if (!big) return v2(0, 0); const float a = u * TAU, q = v * TAU; return v2(.80f * smoothstep(-.15f, .8f, cosf(q) * .6f + sinf(q) * .6f) * smoothstep(-.05f, .40f, gnoise(v3(cosf(a) * 3.1f, sinf(a) * 3.1f, 1.7f))), 0); });
    k.lathe({{0, -R * .19f}, {R * .200f, -R * .19f}, {R * .215f, -R * .160f}, {R * .200f, -R * .050f}, {R * .160f, R * .020f}, {R * .155f, R * .050f}, {R * .120f, R * .072f}, {0, R * .072f}}, R * .010f, big ? 64 : 32); g.mt(M_STEEL).at(0, 0, R * .078f).ring(R * .115f, R * .05f, R * .016f, R * .004f, big ? 40 : 24); hexBolt(g.at(0, 0, R * .086f), R * .125f);
    std::vector<vec2> el; const int ne = big ? 20 : 12; for (int i = 0; i < ne; i++) { float t = TAU * i / ne; el.push_back({R * .052f * cosf(t), R * .036f * sinf(t)}); }
    for (int i = 0; i < n; i++) { Pen s = k.at(Rz(360.f * i / n + 90)); Path p; const int m = big ? 18 : 8; for (int j = 0; j <= m; j++) { float t = (float)j / m; p.push_back({lerp(R * .13f, R - r * .30f, t), 0, -R * (.085f * (1 - smoothstep(.45f, 1.f, t)))}); }
        s.sweep(p, prof(el, 0, true, 60), false, {0, 0, 1}, false, [](float t) { return .82f + .62f * powf(1 - t, 3.f) + .55f * powf(t, 7.f); }); }
    if (taped) for (int i = 0; i < n; i++) if (i != 1 && i != 3) { const float a0 = (360.f * (i + .5f) / n + 90) * DEG, half = PI / n * (.50f + .10f * hashf(i, 5u)); Pen t = g.mt(M_STRAP_GREY); t.patch(120, 26, [=](float u, float v) { float a = a0 + (u - .5f) * 2 * half, q = v * TAU, w = fractf(u * 9.f + v * 1.f), end = smoothstep(0.f, 1.f, saturate(fminf2(u + .012f * sinf(q), 1 - u + .012f * cosf(q)) * 16.f)), rr = r * lerp(.985f, 1.085f + .040f * w + .012f * gnoise(v3(u * 40, v * 9, i * 3.f)), end); return v3((R + rr * cosf(q)) * cosf(a), (R + rr * cosf(q)) * sinf(a), rr * .95f * sinf(q)); }, {.3f, .06f}, false, true); }   // cloth tape wound over the hand grips, each turn lapping the last
}
void grabRail(const Pen& g, float len, float so, float r, int mat) {
    const float L = len * .5f; Pen k = ew(g.mt(mat), .0016f); k.tube(fillet({{-L, 0, so * .30f}, {-L, 0, so}, {L, 0, so}, {L, 0, so * .30f}}, r * 2.5f, 12), r, 30, false, true);
    for (int s = -1; s <= 1; s += 2) { Pen f = ew(g.mt(M_ALU_DARK), .0014f).at(s * L, 0, 0); f.at(0, 0, .0045f).plate(filletPoly({{-r * 2.9f, -r * .95f}, {-r * 1.2f, -r * 1.75f}, {r * 1.2f, -r * 1.75f}, {r * 2.9f, -r * .95f}, {r * 2.9f, r * .95f}, {r * 1.2f, r * 1.75f}, {-r * 1.2f, r * 1.75f}, {-r * 2.9f, r * .95f}}, r * .45f, 5), .009f, .0022f); f.lathe({{r * 1.62f, .009f}, {r * 1.42f, .0125f}, {r * 1.30f, so * .34f}, {r * 1.30f, so * .40f}}, .0010f, 40);
        for (int q = -1; q <= 1; q += 2) { g.mt(M_STEEL).at(s * L + q * r * 2.15f, 0, .0095f).ring(r * .52f, r * .28f, .0016f, .0004f, 24); screwSocket(g.at(s * L + q * r * 2.15f, 0, .0100f), r * .34f); }
        ew(g.mt(M_ALU), .0010f).at(s * L, 0, so * .44f).ring(r * 1.34f, r * .99f, r * .70f, .0012f, 40); ew(g.mt(M_ALU), .0010f).at(s * L, r * 1.42f, so * .44f).box(r * .62f, r * .60f, r * .66f, .0012f); g.mt(M_PLASTIC_BLACK).at(s * L, r * 1.52f, so * .44f).box(r * .10f, r * .46f, r * .70f, .0002f); screwSocket(g.at(T(s * L + r * .32f, r * 1.45f, so * .44f) * Ry(90)), r * .20f); }   // split clamp with its pinch screw
    const float gl = len * .56f, pit = .0092f; const int n = std::max(4, (int)(gl / pit)); std::vector<vec2> p = {{r * .98f, -gl * .5f}, {r * 1.24f, -gl * .5f}, {r * 1.24f, -gl * .5f + .005f}}; for (int i = 0; i < n; i++) { float a = -gl * .5f + .006f + (gl - .012f) * i / n, d = (gl - .012f) / n; for (vec2 q : {v2(1.150f, .06f), v2(1.175f, .30f), v2(1.150f, .56f), v2(1.075f, .64f), v2(1.075f, .92f)}) p.push_back({r * q.x, a + d * q.y}); } p.push_back({r * 1.24f, gl * .5f - .005f}); p.push_back({r * 1.24f, gl * .5f}); p.push_back({r * .98f, gl * .5f});
    g.mt(M_RUBBER_BLACK).at(T(0, 0, so) * Ry(90)).lathe(p, 0, 30); for (int s = -1; s <= 1; s += 2) { Pen q = g.at(T(s * (gl * .5f + .0045f), 0, so) * Ry(90)); ew(q.mt(M_ALU), .0006f).ring(r * 1.16f, r * .99f, .0080f, .0010f, 40); }
    int mids = (int)(len / .75f); for (int i = 1; i <= mids; i++) { float x = -L + len * i / (mids + 1); Pen f = ew(g.mt(M_ALU_DARK), .0014f).at(x, 0, 0); f.at(0, 0, .0045f).plate(rrect(r * 5.2f, r * 3.0f, r), .009f, .0022f); f.at(0, 0, so * .5f).cyl(r * .60f, so - r, .001f, 24); f.at(T(0, 0, so) * Ry(90)).ring(r * 1.34f, r * .98f, r * 1.5f, .0014f, 36); for (int q = -1; q <= 1; q += 2) screwSocket(g.at(x + q * r * 1.9f, 0, .009f), r * .30f); }
}
int coat(Bld& b, int base, vec3 tone, float rough, float wear, float grime, float bump, float bumpScale) { Mat m = b.sc.mats[base]; m.color = m.color * tone; m.rough = rough; m.wear = wear; m.grime = grime; m.scratch = .40f; m.noise = 1.7f; m.flags |= MF_MASKDIRT; if (bump > 0) { m.bump = bump; m.bumpScale = bumpScale; } return b.sc.mat(m); }
void toolRoll(Bld& b, const Pen& g, float R, float L) {
    Mat m = b.sc.mats[M_STRAP_GREY]; m.color = {.235f, .205f, .135f}; m.grime = .8f; const int CAN = b.sc.mat(m); m.color = {.075f, .070f, .055f}; const int IN = b.sc.mat(m); const float flap = 58 * DEG;   // the free edge ends on the upper front
    auto rad = [=](float a, float x) { float d = fractf((a - flap) / TAU) * TAU, e = saturate(fabsf(x) / (L * .5f)); float st = 0; for (float q : {-.27f, .27f}) st += expf(-sqr((x / L - q) / .055f)); return R * (.955f + .070f * (1 - d / TAU)) * (1 - .055f * st) * (1 - .10f * powf(e, 9.f)) + .0016f * gnoise(v3(x * 22, a * 2.1f, 3.f)) + .0009f * gnoise(v3(x * 70, a * 5.f, 9.f)); };
    const Xf A = xf_cols({0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 0});   // local x -> wall normal, y -> up, z -> -X
    Pen k = g.at(A); k.mt(CAN).patch(110, 60, [=](float u, float v) { float a = flap + .002f + u * (TAU - .004f), x = (v - .5f) * L, r = rad(a, x); return v3(r * cosf(a), r * sinf(a), x); }, {TAU * R, L});
    { Path e; for (int i = 0; i <= 30; i++) { float x = (i / 30.f - .5f) * L * .985f, r = rad(flap + .004f, x) + .0002f; e.push_back({r * cosf(flap), r * sinf(flap), x}); } k.mt(CAN).tube(e, .0015f, 8); Path s2; for (auto q : e) { float r = length(v2(q.x, q.y)) + .0010f, a = flap + .20f; s2.push_back({r * cosf(a), r * sinf(a), q.z}); } vec3 un = {cosf(flap + .2f), sinf(flap + .2f), 0}; for (int i = 0; i + 1 < (int)s2.size(); i++) for (int j = 0; j < 2; j++) { vec3 a0 = lerp(s2[i], s2[i + 1], j * .5f + .08f), a1 = lerp(s2[i], s2[i + 1], j * .5f + .38f); k.mt(M_CABLE_WHITE).tube({a0 - un * .0004f, a1 - un * .0004f}, .00050f, 5); } }   // hemmed flap edge with its stitching
    for (int s = -1; s <= 1; s += 2) { Pen q = k.at(0, 0, s * L * .472f); q.mt(IN).at(s > 0 ? T(0, 0, 0) : Ry(180)).face(circle(R * .90f, 40)); Path sp; for (int i = 0; i <= 150; i++) { float t = i / 150.f, a = flap + t * TAU * 3.6f * (float)1, r = R * lerp(.90f, .16f, t); sp.push_back({r * cosf(a), r * sinf(a), s * (.0030f + .0012f * gnoise(v3(t * 9, s, 0)))}); } q.mt(CAN).tube(sp, .0017f, 8); }
    { const float x0 = -L * .5f; struct Tl { float y, z, r, l; int m; }; for (Tl t : {Tl{.010f, .012f, .0088f, .040f, M_PLASTIC_RED}, Tl{-.018f, .004f, .0070f, .030f, M_PLASTIC_YELLOW}, Tl{.004f, -.020f, .0050f, .022f, M_STEEL}}) { Pen q = k.at(t.y, t.z, -x0); q.mt(t.m).lathe({{t.r * .8f, -.020f}, {t.r * .86f, t.l * .20f}, {t.r, t.l * .45f}, {t.r, t.l * .82f}, {t.r * .72f, t.l}, {0, t.l}}, t.r * .10f, 28); if (t.m != M_STEEL) for (int i = 0; i < 6; i++) q.mt(M_PLASTIC_BLACK).at(Rz(60.f * i) * T(t.r * .97f, 0, t.l * .62f)).box(t.r * .16f, t.r * .24f, t.l * .42f, .0004f); } }   // driver and scraper handles, a drift
    for (float x : {-.27f * L, .27f * L}) { Path st; for (int i = 0; i <= 72; i++) { float a = -PI + TAU * i / 72.f + .02f; float r = rad(a, x) + .0014f; st.push_back({r * cosf(a), r * sinf(a), x}); } for (int i = 0; i < 72; i++) { (void)i; } std::vector<vec2> sec = {{-.0120f, -.0009f}, {.0120f, -.0009f}, {.0120f, .0009f}, {-.0120f, .0009f}}; { const int nn = (int)st.size(); k.mt(M_STRAP_ORANGE).patch(nn - 1, 4, [&](float u, float v) { int i = std::min(nn - 1, (int)(u * (nn - 1) + .5f)); vec3 p = st[i]; float r = length(v2(p.x, p.y)), a = atan2f(p.y, p.x); float e = fabsf(v * 2 - 1); r += .0012f - .0014f * (e > .9f ? 1.f : 0.f); return v3(r * cosf(a), r * sinf(a), p.z + (v - .5f) * .0240f); }, {TAU * R, .024f}); } (void)sec;
        float rb = rad(.02f, x) + .0032f; Pen q = k.at(xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {rb, 0, x})); buckle(q.at(0, 0, .0004f), .0240f); k.mt(M_STRAP_ORANGE).patch(16, 4, [&](float u, float v) { float a = .10f - u * 1.05f, r = rad(a, x) + .0040f + .0090f * powf(u, 5.f); return v3(r * cosf(a), r * sinf(a), x + (.5f - v) * .0225f + .0040f * u); }, {.06f, .0225f}); k.mt(M_STRAP_ORANGE).patch(16, 4, [&](float u, float v) { float a = .10f - u * 1.05f, r = rad(a, x) + .0030f + .0090f * powf(u, 5.f); return v3(r * cosf(a), r * sinf(a), x + (v - .5f) * .0225f + .0040f * u); }, {.06f, .0225f});   // free tail lying on the roll, its end lifting off
    }
}
void usePatch(const Pen& g, float w, float h, const std::vector<vec4>& S, float edge, float dirt, uint32_t seed, float cell) {
    const int nx = std::clamp((int)(w / cell), 6, 72), ny = std::clamp((int)(h / cell), 6, 72);
    g.patch(nx, ny, [=](float u, float v) { return v3((u - .5f) * w, (v - .5f) * h, .00010f); }, {w, h}, false, false, [=](float u, float v) { float x = (u - .5f) * w, y = (v - .5f) * h, f = 0; for (auto& s : S) { float q = length(v2(x - s.x, y - s.y)) / s.z; q *= 1 + .45f * gnoise(v3(x * 60, y * 60, seed * 1.7f + s.x * 90)); f = fmaxf2(f, s.w * expf(-q * q * 1.5f)); } float bd = saturate(fminf2(fminf2(u, 1 - u) * nx, fminf2(v, 1 - v) * ny) / 3.f); f *= bd; return v2(edge * f * f, dirt * f * (.65f + .35f * gnoise(v3(x * 130, y * 130, seed * 2.3f)))); });
}
void rimDirt(const Pen& g, const Poly& L, float d0, float d1, float k) {
    Poly o; for (size_t i = 0; i < L.size(); i++) { vec2 a = L[i], b = L[(i + 1) % L.size()]; int m = std::max(1, (int)(length(b - a) / .0085f)); for (int j = 0; j < m; j++) o.push_back(lerp(a, b, (float)j / m)); }
    const int n = (int)o.size(); std::vector<vec2> nn(n); for (int i = 0; i < n; i++) { vec2 t = normalize(o[(i + 1) % n] - o[(i + n - 1) % n]); nn[i] = v2(t.y, -t.x); } const bool out = d1 > d0;
    g.patch(n, 12, [&](float u, float v) { int i = (int)(u * n + .5f) % n; float d = lerp(d0, d1, out ? 1 - v : v); vec2 p = o[i] + nn[i] * d; return v3(p.x, p.y, .00012f); }, {1, .1f}, true, false, [&](float u, float v) { int i = (int)(u * n + .5f) % n; float t = out ? 1 - v : v; float q = powf(1 - t, 1.5f) * saturate(.72f + .55f * gnoise(v3(o[i].x * 9, o[i].y * 9, 4.f)) + .30f * gnoise(v3(o[i].x * 31, o[i].y * 31, 8.f))); return v2(0, t > .97f ? 0.f : q * k); });
}
void floorDirt(const Pen& g, vec3 p, vec3 q, vec3 n, float h, float k) {
    vec3 x = q - p, up = {0, 0, 1}; const float L = length(x); if (dot(cross(x, up), n) < 0) { std::swap(p, q); x = q - p; } const int nu = std::max(6, (int)(L / .012f)); up = normalize(cross(n, normalize(x))); if (up.z < 0) up = -up;
    g.patch(nu, 20, [=](float u, float v) { return p + x * u + up * (v * h) + n * .00015f; }, {L, h}, false, false, [=](float u, float v) { float s = u * L, w = .62f + .30f * gnoise(v3(s * 5.f, 0, L * 7)) + .16f * gnoise(v3(s * 19.f, 2, L * 3)); return v2(0, v > .98f ? 0.f : k * powf(saturate(1 - v / fmaxf2(.25f, w * 1.25f)), 1.3f)); });
}
void paintChips(Bld& b, const Pen& g, float w, float h, int n, uint32_t seed, float size, float stretch) {
    auto mk = [&](int key, vec3 c, float rough, float metallic) { auto f = b.glowMat.find(key); if (f != b.glowMat.end()) return f->second; Mat m = b.sc.mats[M_PAPER]; m.color = c; m.rough = rough; m.metallic = metallic; m.grime = .5f; m.wear = 0; m.scratch = .4f; return b.glowMat[key] = b.sc.mat(m); };
    const int PRIM[2] = {mk(900001, {.215f, .120f, .070f}, .80f, 0), mk(900002, {.300f, .270f, .190f}, .80f, 0)}, BARE = mk(900003, {.330f, .325f, .310f}, .46f, .75f); Rng R(seed * 7 + 3);
    for (int i = 0; i < n; i++) { const float x = (R.r(0, 1) + R.r(0, 1) - 1) * w * .5f, y = (R.r(0, 1) + R.r(0, 1) - 1) * h * .5f, u = R.r(0, 1), r = size * (.16f + .95f * u * u * u), st = 1 + (stretch - 1) * R.r(.4f, 1.f) + .5f * R.r(0, 1), sd = R.r(0, 90); Pen q = g.at(T(x, y, .0002f + i * .0000012f) * Rz(stretch > 1.5f ? R.r(-16, 16) : R.r(0, 360))); const int m = r > .0022f ? 20 : 11;
        auto blobP = [&](float k, float off) { Poly o; for (int a = 0; a < m; a++) { const float t = TAU * a / m, rr = r * k * (1 + .42f * gnoise(v3(cosf(t) * 1.6f, sinf(t) * 1.6f, sd)) + .24f * gnoise(v3(cosf(t) * 4.1f, sinf(t) * 4.1f, sd + off))); o.push_back({rr * cosf(t) * st, rr * sinf(t) / sqrtf(st)}); } return o; };
        q.mt(PRIM[i % 3 == 0]).face(blobP(1.f, 5.f)); if (u > .35f) q.mt(BARE).at(r * .06f * st, -r * .05f, .00012f).face(blobP(.52f + .20f * hashf(i, seed), 11.f)); }
}
}
