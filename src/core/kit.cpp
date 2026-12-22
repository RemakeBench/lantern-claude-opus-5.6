#include "kit.h"
#include <algorithm>
#include "font.h"
static uint32_t posSeed(const Pen& g) { vec3 p = g.xf.pos(); return hash3((int)floorf(p.x * 997), (int)floorf(p.y * 991), (int)floorf(p.z * 983)); }
static float rndTurn(const Pen& g, float t) { return t >= 0 ? t : hashf(posSeed(g)) * 360.f; }

void boltHex(const Pen& g0, float d, int mat, float turn) {
    Pen g = g0.mt(mat).at(Rz(rndTurn(g0, turn))); g.edgeW = d * .2f;
    g.at(0, 0, d * .06f).ring(d * 1.05f, d * .4f, d * .12f, d * .03f, 16);
    float R = d * .92f, h = d * .62f, z0 = d * .12f;
    // hex prism whose top edge is turned to a cone (chamfer circle)
    Poly hx = ngon(R, 6); int n = 24; Pen c = g.at(0, 0, z0);
    std::vector<uint32_t> a, b, t;
    c.at(0, 0, h * .45f).plate(hx, h * .9f, d * .05f, {}, false);
    c.at(0, 0, h * .9f).lathe({{R * .84f, 0}, {R * .74f, h * .10f}, {0, h * .10f}}, d * .02f, n);
}
void screwSocket(const Pen& g0, float d, int mat) {
    Pen g = g0.mt(mat); g.edgeW = d * .15f; float R = d * .8f, h = d * .9f;
    g.lathe({{R, 0}, {R, h}, {d * .5f, h}}, d * .08f, 20);
    Poly o = circle(d * .5f, 24), hx = ngon(d * .46f, 6, posSeed(g0) % 60); g.at(0, 0, h).face(o, {hx});
    Pen w = g.mt(M_STEEL_DARK); int n = 6; for (int i = 0; i < n; i++) { vec2 a = hx[i], b = hx[(i + 1) % n]; vec3 nn = normalize(v3(-(a.x + b.x), -(a.y + b.y), 0)); uint32_t v0 = w.v({a.x, a.y, h}, nn, {0, 0}, {0, 0}), v1 = w.v({b.x, b.y, h}, nn, {0, 0}, {0, 0}), v2_ = w.v({b.x, b.y, h * .4f}, nn, {0, 0}, {0, 0}), v3_ = w.v({a.x, a.y, h * .4f}, nn, {0, 0}, {0, 0}); w.q(v0, v1, v2_, v3_); }
    w.at(0, 0, h * .4f).face(hx);
}
void screwPan(const Pen& g0, float d, int mat, float turn) {
    Pen g = g0.mt(mat).at(Rz(rndTurn(g0, turn))); float R = d * .95f, h = d * .55f; g.edgeW = d * .1f;
    float w = R * .16f, L = R * .62f;   // cross recess cut as a hole in the dome's flattened top
    Poly cr = {{L, -w}, {L, w}, {w, w}, {w, L}, {-w, L}, {-w, w}, {-L, w}, {-L, -w}, {-w, -w}, {-w, -L}, {w, -L}, {w, -w}};
    g.lathe({{R, 0}, {R * .985f, h * .35f}, {R * .88f, h * .75f}, {R * .70f, h}}, 0, 20);
    g.at(0, 0, h).face(circle(R * .70f, 20), {cr});
    Pen k = g.mt(M_STEEL_DARK); int n = (int)cr.size(); float zb = h * .3f;
    for (int i = 0; i < n; i++) { vec2 a = cr[i], b = cr[(i + 1) % n]; vec2 dd = normalize(b - a); vec3 nn = {-dd.y, dd.x, 0}; uint32_t p = k.v({a.x, a.y, h}, nn, {0, 0}, {0, 0}), q = k.v({b.x, b.y, h}, nn, {0, 0}, {0, 0}), r = k.v({b.x * .7f, b.y * .7f, zb}, nn, {0, 0}, {0, 0}), s = k.v({a.x * .7f, a.y * .7f, zb}, nn, {0, 0}, {0, 0}); k.q(p, q, r, s); }
    Poly in = cr; for (auto& q : in) q = q * .7f; k.at(0, 0, zb).face(in);
}
void rivet(const Pen& g0, float d, int mat) { Pen g = g0.mt(mat); float R = d * .9f; g.lathe({{R, 0}, {R * .93f, d * .18f}, {R * .7f, d * .34f}, {R * .38f, d * .43f}, {0, d * .46f}}, 0, 12); }
void quarterTurn(const Pen& g0, float d, int mat) {
    Pen g = g0.mt(mat); g.ring(d * 1.5f, d * .98f, d * .22f, d * .05f, 20); float t = (posSeed(g0) % 5) ? 45.f : 80.f;
    Pen s = g.at(Rz(t)); float w = d * .14f, L = d * .7f; s.at(0, 0, d * .06f).face(circle(d * .95f, 20), {{{L, -w}, {L, w}, {-L, w}, {-L, -w}}}); s.mt(M_STEEL_DARK).at(0, 0, -d * .02f).face(rrect(2 * L, 2 * w, 0));
}
void fastener(const Pen& g, Fast f, float d, int mat) {
    switch (f) { case F_HEX: boltHex(g, d, mat < 0 ? M_STEEL_DARK : mat); break; case F_SOCKET: screwSocket(g, d, mat < 0 ? M_STEEL_DARK : mat); break; case F_PAN: screwPan(g, d, mat < 0 ? M_STEEL : mat); break; case F_RIVET: rivet(g, d, mat < 0 ? M_ALU : mat); break; case F_QUARTER: quarterTurn(g, d, mat < 0 ? M_STEEL : mat); break; }
}
void boltsRect(const Pen& g, float w, float h, float in, float pitch, float d, Fast f, int mat) {
    float W = w - 2 * in, H = h - 2 * in; int nx = std::max(1, (int)(W / pitch + .5f)), ny = std::max(1, (int)(H / pitch + .5f));
    for (int i = 0; i <= nx; i++) for (int s = -1; s <= 1; s += 2) fastener(g.at(-W / 2 + W * i / nx, s * H / 2, 0), f, d, mat);
    for (int i = 1; i < ny; i++) for (int s = -1; s <= 1; s += 2) fastener(g.at(s * W / 2, -H / 2 + H * i / ny, 0), f, d, mat);
}
void boltsCircle(const Pen& g, float R, int n, float d, Fast f, int mat, float a0) { for (int i = 0; i < n; i++) { float a = a0 + 360.f * i / n; fastener(g.at(Rz(a) * T(R, 0, 0)), f, d, mat); } }

void panel(const Pen& g, float w, float h, float th, float r, float pitch, Fast f, float fd) {
    g.at(0, 0, th * .5f).plate(rrect(w, h, r), th, std::min(.0012f, th * .4f)); if (pitch > 0) boltsRect(g.at(0, 0, th), w, h, std::max(r * .9f, fd * 2.2f), pitch, fd, f);
}
void ventGrille(const Pen& g0, float w, float h, int n, int fm, int sm) {
    Pen g = g0.mt(fm); float b = std::min(w, h) * .09f + .004f, d = .008f;
    g.at(0, 0, d * .5f).plate(rrect(w, h, b * .8f), d, .0012f, {rrect(w - 2 * b, h - 2 * b, b * .4f)});
    g0.mt(M_PLASTIC_BLACK).at(0, 0, .0004f).face(rrect(w - 1.6f * b, h - 1.6f * b, 0));
    float H = h - 2 * b, p = H / n; for (int i = 0; i < n; i++) g0.mt(sm).at(T(0, -H / 2 + p * (i + .5f), d * .5f) * Rx(-38)).box(w - 1.9f * b, p * 1.02f, .0012f, .0004f);
    for (int s = -1; s <= 1; s += 2) for (int k = -1; k <= 1; k += 2) screwPan(g0.at(s * (w - b) * .5f, k * (h - b) * .5f, d), std::min(.005f, b * .28f));
}
void ventSlots(const Pen& g, float w, float h, int n) {
    std::vector<Poly> hs; float p = h * .82f / n; for (int i = 0; i < n; i++) hs.push_back(movePoly(slot(w * .8f, p * .5f, 4), {0, -h * .41f + p * (i + .5f)}));
    g.at(0, 0, .003f).plate(rrect(w, h, .008f), .003f, .0006f, hs); g.mt(M_PLASTIC_BLACK).at(0, 0, .0005f).face(rrect(w * .9f, h * .9f, 0));
}
void meshGrille(const Pen& g, float w, float h, float pitch, int mat) {
    Pen k = g.mt(mat); float r = pitch * .09f; int nx = (int)(w / pitch), ny = (int)(h / pitch);
    for (int i = 0; i <= nx; i++) { Path p; float x = -w / 2 + w * i / nx; for (int j = 0; j <= ny * 2; j++) p.push_back({x, -h / 2 + h * j / (2.f * ny), r * 2 + (j & 1 ? 0 : ((i + j / 2) & 1 ? r : -r))}); k.tube(p, r, 6); }
    for (int i = 0; i <= ny; i++) { Path p; float y = -h / 2 + h * i / ny; for (int j = 0; j <= nx * 2; j++) p.push_back({-w / 2 + w * j / (2.f * nx), y, r * 2 + (j & 1 ? 0 : ((i + j / 2) & 1 ? -r : r))}); k.tube(p, r, 6); }
    k.at(0, 0, r * 2).plate(rrect(w + pitch, h + pitch, pitch), r * 6, r, {rrect(w - pitch * .2f, h - pitch * .2f, pitch * .6f)});
}
void hatchSeal(const Pen& g, float w, float h, float r, float t) {
    std::vector<vec2> d; for (int i = 0; i <= 10; i++) { float a = PI * i / 10; d.push_back({t * .5f * cosf(a), t * .15f + t * .62f * sinf(a)}); } d.push_back({-t * .5f, 0}); d.push_back({t * .5f, 0});
    g.mt(M_GASKET).sweep(to3(rrect(w, h, r, 10)), prof(d, 0, true, 50), true, {0, 0, 1});
}
void handrail(const Pen& g, float len, float so, float r, int rm, int fm) {
    Pen k = g.mt(rm); float L = len * .5f; 
    k.tube(fillet({{-L, 0, so * .35f}, {-L, 0, so}, {L, 0, so}, {L, 0, so * .35f}}, r * 2.4f, 8), r, 18);
    for (int s = -1; s <= 1; s += 2) {
        Pen f = g.mt(fm).at(s * L, 0, 0); f.at(0, 0, .004f).plate(rrect(r * 5.2f, r * 3.4f, r * 1.1f), .008f, .0015f);
        f.lathe({{r * 1.75f, .008f}, {r * 1.45f, .012f}, {r * 1.3f, so * .42f}, {r * 1.32f, so * .5f}, {r * .95f, so * .5f}}, .0012f, 24); for (int q = -1; q <= 1; q += 2) screwSocket(g.at(s * L + q * r * 1.95f, 0, .008f), r * .30f);
    }
    int mids = (int)(len / .75f); for (int i = 1; i <= mids; i++) { float x = -L + len * i / (mids + 1); Pen f = g.mt(fm).at(x, 0, 0); f.at(0, 0, .004f).plate(rrect(r * 5.2f, r * 3.0f, r), .008f, .0015f); f.at(0, 0, so * .5f).cyl(r * .55f, so - r, .001f, 16); f.at(T(0, 0, so) * Ry(90)).ring(r * 1.28f, r * .98f, r * 1.6f, .001f, 24); for (int q = -1; q <= 1; q += 2) screwSocket(g.at(x + q * r * 1.9f, 0, .008f), r * .30f); }
}
void handleU(const Pen& g, float len, float h, float r, int mat) {
    float L = len * .5f; g.mt(mat).tube(fillet({{-L, 0, 0}, {-L, 0, h}, {L, 0, h}, {L, 0, 0}}, r * 3.f, 7), r, 14); for (int s = -1; s <= 1; s += 2) g.mt(M_STEEL_DARK).at(s * L, 0, r * .5f).ring(r * 1.9f, r * .98f, r, r * .15f, 18);
}
void footRestraint(const Pen& g) {
    g.mt(M_ALU).at(0, 0, .003f).plate(rrect(.42f, .26f, .025f), .006f, .0012f); g.mt(M_RUBBER_BLACK).at(0, -.01f, .0075f).plate(rrect(.36f, .19f, .015f), .003f, .001f); boltsRect(g.at(0, 0, .006f), .42f, .26f, .018f, .19f, .007f, F_HEX);
    for (int i = 0; i < 9; i++) g.mt(M_RUBBER_BLACK).at(-.16f + .04f * i, -.01f, .0098f).box(.016f, .16f, .0025f, .0008f);
    for (int s = -1; s <= 1; s += 2) { Path p; for (int i = 0; i <= 14; i++) { float a = PI * i / 14; p.push_back({s * .095f - .068f * cosf(a), .015f, .008f + .062f * powf(fmaxf2(0.f, sinf(a)), .8f)}); }
        strap(g, p, .042f, M_STRAP_GREY, {0, 0, 1}); for (int q = -1; q <= 1; q += 2) { g.mt(M_ALU_DARK).at(s * .095f + q * .076f, .015f, .009f).box(.020f, .05f, .005f, .001f); screwPan(g.at(s * .095f + q * .076f, .030f, .0115f), .004f); screwPan(g.at(s * .095f + q * .076f, 0, .0115f), .004f); } }
}
void toggle(const Pen& g, float s, bool up, int lm) {
    Pen k = g.mt(M_STEEL); k.at(0, 0, s * .08f).ring(s * .75f, s * .4f, s * .16f, s * .03f, 20); k.at(0, 0, s * .30f).plate(ngon(s * .62f, 6, 13), s * .30f, s * .04f); k.lathe({{s * .42f, s * .45f}, {s * .42f, s * .75f}, {s * .22f, s * .86f}, {0, s * .86f}}, s * .03f, 18);
    Pen b = g.mt(lm).at(T(0, 0, s * .7f) * Rx(up ? -24.f : 24.f)); b.lathe({{s * .13f, 0}, {s * .15f, s * .3f}, {s * .24f, s * 1.35f}, {s * .22f, s * 1.5f}, {s * .12f, s * 1.58f}, {0, s * 1.6f}}, s * .02f, 14);
}
void toggleGuarded(const Pen& g, float s, bool open) {
    toggle(g, s, true); Pen r = g.mt(M_PLASTIC_RED); g.mt(M_ALU_DARK).at(0, 0, .0007f).plate(rrect(s * 2.0f, s * 3.4f, s * .2f), .0014f, .0003f);
    Pen q = r.at(T(0, s * 1.5f, s * .3f) * Rx(open ? -105.f : 0.f)); Poly side = {{0, -s * .2f}, {0, s * .3f}, {-s * .5f, s * 1.9f}, {-s * 2.2f, s * 1.9f}, {-s * 2.9f, s * 1.0f}, {-s * 2.9f, -s * .2f}};
    for (int k = -1; k <= 1; k += 2) q.at(T(k * s * .78f, 0, 0) * xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, 0})).plate(side, s * .12f, s * .03f);
    q.at(0, -s * 1.35f, s * 1.9f).box(s * 1.68f, s * 1.75f, s * .12f, s * .03f); q.at(T(0, -s * 2.55f, s * 1.45f) * Rx(52)).box(s * 1.68f, s * 1.15f, s * .12f, s * .03f); g.mt(M_STEEL).at(T(0, s * 1.5f, s * .3f) * Ry(90)).cyl(s * .1f, s * 1.9f, s * .02f, 10);
}
void pushButton(const Pen& g, float w, float h, int cm, const std::string& lb, int im, float press) {
    float b = std::min(w, h) * .13f, r = std::min(w, h) * .14f, t = std::min(w, h) * .28f; g.mt(M_PLASTIC_BLACK).at(0, 0, t * .5f).plate(rrect(w + 2 * b, h + 2 * b, r + b), t, t * .22f, {rrect(w + b * .3f, h + b * .3f, r)});
    float z = t * 1.18f - press * t * .6f; Pen c = g.mt(cm); c.at(0, 0, z * .5f).plate(rrect(w, h, r), z, t * .24f); if (!lb.empty()) { float cap = std::min(h * .42f, w * .8f / std::max(.6f, textWidth(lb))); g.mt(im).at(0, 0, z).text(lb, cap, 0, .16f, 1, .0002f); }
}
void roundButton(const Pen& g, float r, int cm, int bm) { g.mt(bm).lathe({{r * 1.45f, 0}, {r * 1.45f, r * .35f}, {r * 1.2f, r * .5f}, {r * 1.06f, r * .5f}, {r * 1.06f, r * .15f}}, r * .06f, 32); g.mt(cm).lathe({{r, 0}, {r, r * .62f}, {r * .85f, r * .74f}, {r * .4f, r * .70f}, {0, r * .68f}}, r * .08f, 32); }
void knob(const Pen& g, float r, float turn, int mat) {
    Pen k = g.mt(mat).at(Rz(-turn)); k.lathe({{r * 1.18f, 0}, {r * 1.18f, r * .16f}, {r * .98f, r * .30f}}, r * .04f, 40);
    int n = 20; float h = r * 1.05f; Poly fl; for (int i = 0; i < n * 6; i++) { float a = TAU * i / (n * 6), s = powf(fabsf(sinf(a * n * .5f)), .7f); fl.push_back(v2(cosf(a), sinf(a)) * (r * (.90f + .07f * s))); } k.at(0, 0, r * .28f + h * .5f).plate(fl, h, r * .06f); 
    g.mt(M_ALU_BRUSHED).at(0, 0, r * .28f + h).lathe({{r * .62f, 0}, {r * .60f, r * .03f}, {0, r * .03f}}, r * .01f, 28); g.mt(M_INK_WHITE).at(Rz(-turn) * T(0, r * .62f, r * .29f + h)).at(0, r * .06f, .0003f).face(rrect(r * .10f, r * .42f, 0)); g.mt(M_INK_WHITE).at(Rz(-turn) * T(0, r * 1.09f, r * .24f) * Rx(35)).face(rrect(r * .1f, r * .16f, 0));
}
void knobRing(const Pen& g, float r, int n, float a0, float a1) { for (int i = 0; i < n; i++) { float a = lerp(a0, a1, n > 1 ? (float)i / (n - 1) : 0); bool big = i % 5 == 0 || n < 8; g.mt(M_INK_WHITE).at(Rz(-a) * T(0, r * (big ? 1.42f : 1.38f), .0004f)).face(rrect(r * .06f, r * (big ? .24f : .15f), 0)); } }
void led(const Pen& g, float r, int lm, int bm) { g.mt(bm).lathe({{r * 1.75f, 0}, {r * 1.75f, r * .35f}, {r * 1.45f, r * .62f}, {r * 1.08f, r * .62f}, {r * 1.08f, r * .2f}}, r * .08f, 20); g.mt(lm).lathe({{r, r * .1f}, {r, r * .75f}, {r * .87f, r * 1.2f}, {r * .5f, r * 1.52f}, {0, r * 1.62f}}, 0, 20); }
void gauge(const Pen& g, float r, float val, const std::string& unit, int n) {
    g.mt(M_ALU_DARK).lathe({{r * 1.2f, 0}, {r * 1.2f, r * .30f}, {r * 1.1f, r * .40f}, {r * 1.0f, r * .40f}, {r * .97f, r * .16f}}, r * .03f, 48); g.mt(M_PLASTIC_WHITE).at(0, 0, r * .12f).face(circle(r * .98f, 48)); Pen k = g.mt(M_INK_BLACK).at(0, 0, r * .122f);
    for (int i = 0; i <= n * 5; i++) { float a = lerp(-130, 130, i / (n * 5.f)); bool big = i % 5 == 0; k.at(Rz(-a) * T(0, r * (big ? .80f : .85f), .0002f)).face(rrect(r * (big ? .028f : .014f), r * (big ? .20f : .10f), 0)); if (big && i % 10 == 0) { float b = (90 - a) * DEG; k.at(cosf(b) * r * .58f, sinf(b) * r * .58f, 0).text(std::to_string(i / 5), r * .13f, 0); } }
    k.at(0, -r * .42f, 0).text(unit, r * .14f, 0); g.mt(M_INK_RED).at(Rz(-lerp(-130, 130, val)) * T(0, r * .30f, r * .17f)).plate({{-r * .03f, -r * .5f}, {r * .03f, -r * .5f}, {r * .008f, r * .5f}, {-r * .008f, r * .5f}}, r * .012f, 0); g.mt(M_STEEL_DARK).at(0, 0, r * .17f).cyl(r * .08f, r * .08f, r * .01f, 16);
}
void keypad(const Pen& g, int nx, int ny, float p, int cm) { g.mt(M_PLASTIC_BLACK).at(0, 0, .001f).plate(rrect(nx * p + p * .4f, ny * p + p * .4f, p * .3f), .002f, .0005f); int k = 0; for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++, k++) { Pen c = g.at((i - (nx - 1) * .5f) * p, ((ny - 1) * .5f - j) * p, .002f); c.mt(cm).at(0, 0, p * .1f).plate(rrect(p * .76f, p * .7f, p * .12f), p * .2f, p * .05f); static const char* L[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"}; if (nx == 3 && k < 12) c.mt(M_INK_WHITE).at(0, 0, p * .2f).text(L[k], p * .34f, 0, .16f, 1, .0002f); } }

void hinge(const Pen& g, float len, float leaf, int mat) {
    float r = leaf * .16f; int n = std::max(3, (int)(len / (leaf * .8f)) | 1); Pen k = g.mt(mat); for (int s = -1; s <= 1; s += 2) { k.at(0, s * (leaf * .5f + r * .6f), r * .35f).plate(rrect(len, leaf, r), r * .7f, r * .15f); int m = std::max(2, (int)(len / .05f)); for (int i = 0; i < m; i++) screwPan(g.at(-len / 2 + len * (i + .5f) / m, s * (leaf * .55f + r), r * .7f), leaf * .11f); }
    for (int i = 0; i < n; i++) k.at(T(-len / 2 + len * (i + .5f) / n, 0, r) * Ry(90)).cyl(r, len / n * .94f, r * .12f, 16); g.mt(M_STEEL).at(T(0, 0, r) * Ry(90)).cyl(r * .5f, len + r * 1.2f, r * .1f, 10);
}
void drawLatch(const Pen& g, float s, bool open, int mat) {
    Pen k = g.mt(mat); k.at(0, -s * .30f, s * .02f).plate(rrect(s * .42f, s * .60f, s * .05f), s * .04f, s * .008f); for (int q = -1; q <= 1; q += 2) { k.at(q * s * .19f, -s * .22f, s * .10f).box(s * .03f, s * .34f, s * .18f, s * .006f); screwPan(g.at(q * s * .11f, -s * .53f, s * .04f), s * .05f); }
    k.at(T(0, -s * .12f, s * .13f) * Ry(90)).cyl(s * .035f, s * .42f, s * .005f, 12); Pen l = k.at(T(0, -s * .12f, s * .13f) * Rx(open ? 70.f : 4.f)); l.at(0, -s * .30f, s * .05f).plate(rrect(s * .34f, s * .62f, s * .06f), s * .03f, s * .008f); l.at(T(0, -s * .62f, s * .075f) * Rx(-28)).plate(rrect(s * .34f, s * .14f, s * .03f), s * .03f, s * .008f);
    for (int q = -1; q <= 1; q += 2) k.at(q * s * .14f, s * .15f, s * .12f).at(Rx(90)).cyl(s * .022f, s * .55f, s * .004f, 10); k.at(T(0, s * .42f, s * .12f) * Ry(90)).cyl(s * .026f, s * .32f, s * .004f, 10); k.at(0, s * .50f, s * .02f).plate(rrect(s * .36f, s * .26f, s * .04f), s * .04f, s * .008f); k.at(T(0, s * .44f, s * .08f) * Rx(-14)).box(s * .20f, s * .035f, s * .15f, s * .008f); for (int q = -1; q <= 1; q += 2) screwPan(g.at(q * s * .11f, s * .56f, s * .04f), s * .045f);
}
void camLatch(const Pen& g, float s, float turn, int mat) { Pen k = g.mt(mat); k.lathe({{s * .5f, 0}, {s * .5f, s * .06f}, {s * .44f, s * .11f}, {s * .40f, s * .11f}, {s * .38f, s * .02f}, {0, s * .02f}}, s * .01f, 32); Pen p = k.at(Rz(turn)); p.at(0, 0, s * .08f).box(s * .15f, s * .74f, s * .14f, s * .025f); p.at(0, 0, s * .15f).lathe({{s * .12f, 0}, {s * .12f, s * .03f}, {0, s * .03f}}, s * .01f, 16); g.mt(M_INK_RED).at(Rz(turn)).at(0, s * .29f, s * .1505f).face(circle(s * .035f, 12)); }
void clampP(const Pen& g, float r, int mat) {
    Pen k = g.mt(mat); std::vector<vec2> p; float t = std::max(.0008f, r * .12f), w = std::max(.006f, r * 1.1f); Path q; for (int i = 0; i <= 18; i++) { float a = (-35 + 250.f * i / 18) * DEG; q.push_back({0, (r + t) * cosf(a), r + (r + t) * sinf(a)}); } Path full = {{0, r * 3.4f, t * .5f}, {0, r * 1.35f, t * .5f}}; full.insert(full.end(), q.begin() + 2, q.end()); k.sweep(full, prof({{-w * .5f, -t * .5f}, {w * .5f, -t * .5f}, {w * .5f, t * .5f}, {-w * .5f, t * .5f}}, t * .2f, true)); screwPan(g.at(0, r * 2.5f, t), std::max(.002f, r * .42f));
}
void zipTie(const Pen& g, float r, int mat) { float w = .0035f; g.mt(mat).latheP(prof({{r, -w * .5f}, {r + .0012f, -w * .5f}, {r + .0012f, w * .5f}, {r, w * .5f}}, .0003f, true), 24); float a = (posSeed(g) % 360); g.mt(mat).at(Rz(a) * T(r + .0018f, 0, 0)).box(.0035f, .006f, .005f, .0006f); g.mt(mat).at(Rz(a) * T(r + .0045f, .001f, 0) * Rz(12)).box(.007f, .001f, .0028f, .0002f); }
void connector(const Pen& g, float r, int sm, int bm, bool plug) {
    Pen k = g.mt(sm); float s = r * 2.9f; k.at(0, 0, r * .10f).plate(rrect(s, s, r * .35f), r * .2f, r * .04f); for (int i = 0; i < 4; i++) screwPan(g.at((i & 1 ? 1 : -1) * s * .39f, (i & 2 ? 1 : -1) * s * .39f, r * .2f), r * .16f); k.lathe({{r * 1.02f, r * .2f}, {r * 1.02f, r * .7f}, {r * .9f, r * .7f}}, r * .04f, 28);
    if (!plug) { k.lathe({{r * .9f, r * 1.3f}, {r * .84f, r * 1.3f}, {r * .84f, r * .3f}, {0, r * .3f}}, r * .03f, 28); k.lathe({{r * .9f, r * .7f}, {r * .9f, r * 1.3f}}, 0, 28); g.mt(M_PLASTIC_BLACK).at(0, 0, r * .5f).cyl(r * .83f, r * .4f, r * .02f, 28); for (int i = 0; i < 7; i++) { float a = i * 60.f * DEG, R = i < 6 ? r * .5f : 0; g.mt(M_GOLD_CONTACT).at(R * cosf(a), R * sinf(a), r * .85f).cyl(r * .06f, r * .4f, r * .02f, 8); } return; }
    int n = 28; Poly kn; for (int i = 0; i < n * 2; i++) kn.push_back(v2(cosf(TAU * i / (2 * n)), sinf(TAU * i / (2 * n))) * (r * (i & 1 ? 1.24f : 1.17f))); k.at(0, 0, r * 1.15f).plate(kn, r * .85f, r * .05f); k.lathe({{r * 1.05f, r * 1.5f}, {r * 1.05f, r * 1.9f}, {r * .92f, r * 2.05f}, {r * .92f, r * 2.6f}, {r * .8f, r * 2.75f}, {r * .6f, r * 2.75f}}, r * .04f, 28); g.mt(bm).lathe({{r * .82f, r * 2.7f}, {r * .80f, r * 3.1f}, {r * .66f, r * 3.3f}, {r * .62f, r * 4.2f}, {r * .5f, r * 4.45f}, {0, r * 4.45f}}, r * .06f, 24); g.mt(M_INK_RED).at(T(0, -r * 1.245f, r * 1.15f) * Rx(90)).face(rrect(r * .2f, r * .5f, 0));
}
void valveWheel(const Pen& g, float R, int n, int mat) {
    Pen k = g.mt(mat); float r = R * .085f; k.patch(96, 14, [=](float u, float v) { float a = u * TAU, b = v * TAU, q = r * (1 + .10f * cosf(a * 24)); return v3((R + q * cosf(b)) * cosf(a), (R + q * cosf(b)) * sinf(a), q * sinf(b)); }, {TAU * R, TAU * r}, true, true); k.at(0, 0, -R * .06f).cyl(R * .2f, R * .26f, R * .03f, 32); boltHex(g.at(0, 0, R * .07f), R * .10f);
    for (int i = 0; i < n; i++) { Pen s = k.at(Rz(360.f * i / n + 90)); s.sweep(Path{{R * .15f, 0, -R * .06f}, {R * .4f, 0, -R * .07f}, {R * .7f, 0, -R * .035f}, {R * .96f, 0, 0}}, prof({{-R * .055f, -R * .03f}, {R * .055f, -R * .03f}, {R * .055f, R * .03f}, {-R * .055f, R * .03f}}, R * .015f, true), false, {0, 0, 1}); }
}
void hoseCorrugated(const Pen& g, const Path& p0, float r, int mat) { Path p = resample(spline(p0, 14), r * .22f); std::vector<vec2> c; for (int i = 0; i < 20; i++) c.push_back(v2(cosf(TAU * i / 20), sinf(TAU * i / 20)) * r); int n = (int)p.size(); g.mt(mat).sweep(p, prof(c, 0, true, 60), false, {0, 0, 0}, true, [n](float t) { int i = (int)(t * (n - 1) + .5f); return (i % 4 < 2) ? 1.f : .86f; }); }
void carabiner(const Pen& g, float L, int mat) { float w = L * .5f, r = L * .055f; Path p; for (auto q : rrect(L, w, w * .42f, 8)) p.push_back({q.x, q.y * (1 - .25f * (q.x / L + .5f)), 0}); g.mt(mat).tube(p, r, 12, true); g.mt(M_STEEL_DARK).rod({-L * .22f, -w * .47f, 0}, {L * .25f, -w * .40f, 0}, r * 1.35f, 14, r * .3f); }
void springCoil(const Pen& g, float R, float r, float len, float turns, int mat) { Path p; int n = (int)(turns * 24); for (int i = 0; i <= n; i++) { float a = TAU * turns * i / n; p.push_back({R * cosf(a), R * sinf(a), r + (len - 2 * r) * i / n}); } g.mt(mat).tube(p, r, 8); }

void cable(const Pen& g, const Path& c, float r, int mat) { Path p = c.size() > 2 ? spline(c, 12) : c; g.mt(mat).tube(p, r, r > .004f ? 14 : 9); }
void loom(const Pen& g, const Path& c, int n, float r, const std::vector<int>& ms, float tie, uint32_t seed) {
    Path p = resample(c.size() > 2 ? spline(c, 16) : c, std::max(.012f, r * 3)); if (p.size() < 3) return; Rng R(seed); int m = (int)p.size(); std::vector<vec3> T_(m), U(m), V(m); vec3 u = v3(0);
    for (int i = 0; i < m; i++) { T_[i] = normalize(p[std::min(m - 1, i + 1)] - p[std::max(0, i - 1)]); if (!i) { vec3 b; onb(T_[0], u, b); } u = normalize(u - T_[i] * dot(u, T_[i])); U[i] = u; V[i] = cross(T_[i], u); }
    float step = length(p[1] - p[0]); std::vector<vec2> pack; pack.push_back({0, 0}); for (int ring = 1; (int)pack.size() < n; ring++) for (int k = 0; k < 6 * ring && (int)pack.size() < n; k++) { float a = TAU * k / (6 * ring); pack.push_back(v2(cosf(a), sinf(a)) * (2.02f * r * ring)); }
    float Rb = 0; for (auto q : pack) Rb = std::max(Rb, length(q) + r);
    for (int k = 0; k < n; k++) { Path q; float ph = R.r(0, 6), tw = 1.1f; for (int i = 0; i < m; i++) { float s = i * step, slack = tie > 0 ? sqr(sinf(PI * s / tie)) : 0.f; float a = s * tw + .12f * gnoise(v3(s * 6, k * 3.1f, seed * .7f)); vec2 o = pack[k]; float l = 1.f + slack * (.12f + .22f * (gnoise(v3(s * 4, k * 7.7f, seed * 1.3f)) + .3f)); vec2 w = v2(o.x * cosf(a) - o.y * sinf(a), o.x * sinf(a) + o.y * cosf(a)) * l; q.push_back(p[i] + U[i] * w.x + V[i] * w.y); } g.mt(ms[k % ms.size()]).tube(q, r * (k % 5 == 3 ? .8f : 1.f), 8); }
    if (tie > 0) { int e = std::max(1, (int)(tie / step + .5f)); for (int i = e; i < m - 1; i += e) zipTie(g.at(xf_cols(U[i], V[i], T_[i], p[i])), Rb * .99f, M_PLASTIC_BLACK); }
}
void pipe(const Pen& g, const Path& c, float r, float bend, int mat, bool fit) {
    g.mt(mat).tube(c.size() > 2 ? fillet(c, bend, 8) : c, r, 18); if (!fit) return; int n = (int)c.size(); for (int e = 0; e < 2; e++) { vec3 a = e ? c[n - 1] : c[0], b = e ? c[n - 2] : c[1]; Pen f = g.at(frame(a, b - a)); f.mt(M_STEEL).at(0, 0, r * .5f).cyl(r * 1.7f, r * 1.0f, r * .1f, 24); f.mt(M_BRASS).at(0, 0, r * 1.7f).plate(ngon(r * 1.75f, 6), r * 1.5f, r * .15f); f.mt(M_STEEL).at(0, 0, r * 2.7f).ring(r * 1.35f, r * .98f, r * .6f, r * .08f, 24); }
}
void placard(const Pen& g, float w, float h, const std::vector<std::string>& L, PlacardStyle st, float fs, int al) {
    float th = .0014f; g.mt(st.plate).at(0, 0, th * .5f).plate(rrect(w, h, st.r), th, .0004f); Pen k = g.mt(st.ink).at(0, 0, th); float m = std::min(w, h) * .07f;
    if (st.border) { Poly o = rrect(w - 1.4f * m, h - 1.4f * m, st.r * .7f), i = rrect(w - 1.9f * m, h - 1.9f * m, st.r * .6f); k.at(0, 0, .0003f).face(o, {i}); }
    float mx = m * 2.6f, my = m * 2.2f, fd = std::min(.0035f, m * .55f); if (st.fast != F_PAN || true) for (int s = -1; s <= 1; s += 2) if (w > .03f) { if (h > w * .35f) { for (int q = -1; q <= 1; q += 2) fastener(g.at(s * (w * .5f - m * 1.9f), q * (h * .5f - m * 1.9f), th), st.fast, fd); mx = m * 3.2f; } else { fastener(g.at(s * (w * .5f - m * 1.9f), 0, th), st.fast, fd); mx = m * 4.2f; } }
    float tot = 0; for (size_t i = 0; i < L.size(); i++) tot += (i ? 1.f : fs) * 1.f; tot += (L.size() - 1) * .62f; float cap = (h - 2 * my) / tot; for (size_t i = 0; i < L.size(); i++) if (!L[i].empty()) cap = std::min(cap, (w - 2 * mx) / (textWidth(L[i]) * (i ? 1.f : fs)));
    float H = cap * tot, y = H * .5f; for (size_t i = 0; i < L.size(); i++) { float c = cap * (i ? 1.f : fs); k.at(al < 0 ? -w * .5f + mx : 0, y - c * .5f, 0).text(L[i], c, al, i ? .14f : .17f, 1, .0003f); y -= c + cap * .62f; }
}
void warnTriangle(const Pen& g, float s, int ink) { Poly o = ngon(s * .58f, 3, 90), i = ngon(s * .42f, 3, 90); g.mt(ink).at(0, 0, .0004f).face(o, {i}); g.mt(ink).at(0, -s * .02f, 0).text("!", s * .34f, 0, .22f); }
void arrow(const Pen& g, float L, float w, int ink) { g.mt(ink).at(0, 0, .0004f).face({{-L / 2, -w / 2}, {L * .12f, -w / 2}, {L * .12f, -w * 1.25f}, {L / 2, 0}, {L * .12f, w * 1.25f}, {L * .12f, w / 2}, {-L / 2, w / 2}}); }
void hazardBar(const Pen& g, float w, float h, float p, int a, int b) {
    g.mt(a).at(0, 0, .0003f).face(rrect(w, h, 0)); for (float x = -w / 2 - h; x < w / 2 + h; x += p) { // clip parallelogram to the bar
        Poly q = {{x, -h / 2}, {x + p * .5f, -h / 2}, {x + p * .5f + h, h / 2}, {x + h, h / 2}}; auto clip = [](const Poly& in, float X, float s) { Poly o; for (size_t i = 0; i < in.size(); i++) { vec2 a = in[i], c = in[(i + 1) % in.size()]; float da = s * (a.x - X), dc = s * (c.x - X); if (da <= 0) o.push_back(a); if ((da < 0) != (dc < 0) && da != dc) o.push_back(lerp(a, c, da / (da - dc))); } return o; }; q = clip(q, w / 2, 1); if (q.size() > 2) q = clip(q, -w / 2, -1); if (q.size() > 2) g.mt(b).at(0, 0, .0006f).face(q); }
}
void tape(const Pen& g, float L, float w, int mat, uint32_t seed) { g.mt(mat).patch(28, 6, [=](float u, float v) { float e = (u < .04f || u > .96f) ? .0025f * gnoise(v3(v * 9, seed * 3.3f, u > .5f ? 5.f : 0.f)) * 2 : 0; float z = .0005f + .0011f * fmaxf2(0, gnoise(v3(u * L * 60, v * 3, seed * 1.7f))) ; return v3((u - .5f) * L + e, (v - .5f) * w, z); }, {L, w}); }
void strap(const Pen& g, const Path& c, float w, int mat, vec3 up, bool bk) {
    float t = .0016f; Path p = c.size() > 2 && c.size() < 9 ? spline(c, 10) : c; Prof pr = prof({{-w / 2, -t / 2}, {w / 2, -t / 2}, {w / 2, t / 2}, {-w / 2, t / 2}}, t * .4f, true); int n = (int)p.size(); if (n < 2) return; uint32_t b0 = (uint32_t)g.m->P.size(); 
    // strap width runs across the path: use the binormal of the path plane as "side"
    vec3 u = up; g.mt(mat).sweep(p, pr, false, u); (void)b0; if (bk) { int i = n / 2; vec3 d = normalize(p[std::min(n - 1, i + 1)] - p[std::max(0, i - 1)]); vec3 s = normalize(cross(d, u)); Pen q = g.at(xf_cols(d, s, cross(d, s), p[i])); if (dot(q.xf.col(2), g.xf.dir(u)) < 0) q = q.at(Rx(180)); q.mt(M_STEEL).at(0, 0, .002f).plate(rrect(w * .8f, w * 1.3f, w * .1f), .003f, .0008f, {movePoly(rrect(w * .22f, w * 1.04f, w * .03f), {-w * .2f, 0}), movePoly(rrect(w * .22f, w * 1.04f, w * .03f), {w * .2f, 0})}); }
}
