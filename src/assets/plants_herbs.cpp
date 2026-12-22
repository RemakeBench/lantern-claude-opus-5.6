// Basil and the kitchen herbs: dill, thyme, chives, coriander, fennel, oregano.
#include "plants_kit.h"
namespace plants {
static const Outline& basilO() { static const Outline o = outline({{.03f, 0}, {.23f, .035f}, {.395f, .155f}, {.445f, .34f}, {.400f, .55f}, {.275f, .765f}, {.145f, .905f}, {.055f, .972f}, {0, 1.f}}); return o; }
static const Outline& ovateO() { static const Outline o = outline({{.03f, 0}, {.20f, .06f}, {.31f, .24f}, {.31f, .42f}, {.23f, .68f}, {.12f, .88f}, {0, 1.f}}); return o; }
static const Outline& thymeO() { static const Outline o = [] { Outline q = outline({{.06f, 0}, {.22f, .10f}, {.335f, .34f}, {.33f, .58f}, {.21f, .85f}, {.09f, .97f}, {0, 1.f}}); q.veins = {.5f}; q.vs = {0}; return q; }(); return o; }
static const Outline& petalO() { static const Outline o = outline({{.10f, 0}, {.16f, .15f}, {.30f, .45f}, {.34f, .72f}, {.22f, .95f}, {0, 1.f}}); return o; }

static Leaf basilLeaf(const PM& m, float L, uint32_t seed, float young, Rng& r) {
    Leaf l; l.o = &basilO(); l.L = L; l.W = r.r(.86f, 1.02f); l.seed = seed; l.mat = young > .55f ? m.basilNew : m.basilLf; l.ribMat = m.ribGreen; l.pet = L * lerp(.34f, .12f, young) * r.r(.8f, 1.25f); l.petBend = lerp(-34, -4, young) + r.r(-22, 10);
    bool big = L > .030f; l.nv = big ? 6 : L > .018f ? 5 : 3; l.fill = big ? 2 : 1; l.nw = big ? 6 : 4; l.vw = .010f; l.v0 = .06f; l.v1 = .93f; l.lift = .80f; l.gap = 0; l.arc = .52f; l.ribw = .04f; l.rp = .0009f; l.r0 = .00050f; l.r1 = .00006f; l.ribN = 6; l.chan = .5f;
    l.b1 = lerp(-14, 6, young) + r.r(-14, 8); l.b2 = lerp(-64, -26, young) + r.r(-24, 20); l.keel = lerp(-3, 12, young) + r.r(-7, 9); { const float cup = r.p(.24f) ? -.55f : r.r(.55f, 1.15f); l.arch0 = lerp(-44, -24, young) * cup + r.r(-9, 9); l.arch1 = lerp(-62, -32, young) * cup + r.r(-14, 14); } l.sway = r.r(-18, 18); l.twist = r.r(-26, 26); l.irr = .045f;      // a dome: arched down both ways, margins and tip curled under
    l.puff = .060f; l.groove = .0030f; l.bump = .034f; l.bumpN = 6.5f; l.veinM = .42f; l.und = .034f; l.undN = 2.2f; l.roll = -r.r(.02f, .075f); l.rA = .026f; l.rN = 2.6f; if (big && young < .45f) { if (r.p(.10f)) l.holes = {{r.r(-.22f, .22f), r.r(.35f, .70f), r.r(.035f, .060f)}}; else if (r.p(.07f)) l.holes = {{(r.p(.5f) ? 1 : -1) * r.r(.36f, .42f), r.r(.35f, .62f), r.r(.07f, .11f)}}; } return l;
}
// Leafy shoot: decussate pairs that shrink towards the tip, an apical cluster, side shoots in the axils, sometimes a flower spike.
static Crowd* crowd = nullptr; static int basilTone = -1;
// tries a few directions round the node until the blade clears its neighbours; a hopeless one stays small or is left out
static void placeLeaf(const Pen& g, vec3 c, vec3 d, float a, float el, float off, Leaf l, Rng& r) {
    Xf best{}; vec3 bc = c; float bh = 1e9f; const float R = .37f * l.L; for (int t = 0; t < 8; t++) { Xf x = nodeAt(c, d, a + (t ? r.r(-34, 34) : 0), el + (t ? r.r(-34, 18) : 0)) * T(0, off, 0); vec3 q = x.pt({0, l.pet + .50f * l.L, -.05f * l.L}); float h = crowd ? crowd->hit(q, R) : 0; if (h < bh) { bh = h; best = x; bc = q; } if (h <= 0) break; }
    if (bh > .85f) return; if (bh > .22f) l.L *= .74f; if (crowd) crowd->put(bc, R); leaf(g.at(best), l);
}
static void basilShoot(const Pen& g, const PM& m, const Path& p, float r0, float Lb, int nodes, float az, int depth, bool flower, Rng& r) {
    std::vector<float> nd; for (int k = 0; k < nodes; k++) nd.push_back(lerp(depth ? .22f : .20f, .97f, powf((k + .5f) / nodes, .88f)));
    stem(g.mt(m.basilStem), p, r0, r0 * .42f, 12, .55f, nd, .50f); for (int k = 0; k < nodes; k++) { vec3 nd2, nc = pathAt(p, nd[k], &nd2); g.mt(m.barkGreen).at(frame(nc + nd2 * (r0 * .9f), nd2)).torus(r0 * lerp(1.0f, .45f, nd[k]), r0 * .12f, 12, 4); } if (!depth) { Path lo(p.begin(), p.begin() + 6); stem(g.mt(m.barkGreen), lo, r0 * 1.05f, r0 * .93f, 12, .55f); }
    for (int k = 0; k < nodes; k++) {
        vec3 d, c = pathAt(p, nd[k], &d); float yng = (float)k / nodes, a = az + 90.f * k + r.r(-10, 10); float L = Lb * (1 - .55f * powf(yng, 1.5f)) * (k == 0 ? .82f : 1.f) * r.r(.76f, 1.12f);
        for (int s = 0; s < 2; s++) {
            if (depth == 0 && k == 0 && s == 0 && r.p(.5f)) continue;                                                     // a picked leaf
            float el = lerp(20, 42, yng) + r.r(-24, 14); Leaf l = basilLeaf(m, L * r.r(.70f, 1.10f), r.u(), yng * .7f, r); if (l.mat == m.basilLf && (basilTone >= 0 ? r.p(.72f) : r.p(.18f))) l.mat = basilTone >= 0 ? basilTone : m.basilLt; if (depth == 0 && k == 0 && r.p(.30f)) { l.mat = m.basilYel; l.b2 -= 22; l.dry = .8f; l.puff = .012f; l.bump = .010f; l.W *= .82f; l.L *= .86f; l.roll = -.10f; l.arch1 = -96; l.und = .11f; l.r0 *= .5f; l.rp *= .7f; } else if (r.p(.05f)) l.dry = .40f; l.shade = depth ? .15f * r.f() : .62f * powf(1 - yng, 1.5f) * r.r(.6f, 1.1f);
            placeLeaf(g, c, d, a + 180 * s, el, r0 * lerp(.8f, .4f, nd[k]), l, r);
            if (depth == 0 && k > 0 && k < nodes - 1) {                                                                    // axillary shoots
                bool big = k < nodes - 1 && r.p(.50f); Xf q = nodeAt(c, d, a + 180 * s, 52); Path sp = wander(q.pos(), q.col(1), Lb * (big ? r.r(.6f, .95f) : .22f), 10, .05f, {0, 0, 1}, .10f, r);
                if (big) basilShoot(g, m, sp, r0 * .55f, Lb * .60f, 2, r.r(0, 360), 1, false, r); else for (int e = 0; e < 2; e++) { Leaf t = basilLeaf(m, L * .30f, r.u(), .8f, r); t.fill = 1; t.nw = 4; leaf(g.at(nodeAt(c, q.col(1), a + 90 + 180 * e, 48)), t); }
            }
        }
    }
    vec3 d, c = pathAt(p, 1, &d);
    if (!flower) { for (int k = 0; k < 8; k++) { int pr = k / 2; Leaf l = basilLeaf(m, Lb * lerp(.62f, .17f, powf(pr / 3.f, .8f)), r.u(), .52f + .14f * pr, r); l.L *= r.r(.86f, 1.12f); l.nw = 4; l.fill = 1; leaf(g.at(nodeAt(c - d * (.0034f * (3 - pr)), d, az + 90.f * nodes + pr * 90.f + (k & 1) * 180.f + r.r(-9, 9), lerp(24, 70, pr / 3.f) + r.r(-10, 8))), l); } return; }
    Path sp = wander(c, d, Lb * 1.9f, 12, .03f, {0, 0, 1}, .06f, r); stem(g.mt(m.basilStem), sp, r0 * .45f, r0 * .2f, 8, .5f);              // raceme: whorls of six two-lipped calyces
    for (int k = 0; k < 9; k++) {
        float t = lerp(.10f, .98f, powf(k / 8.f, .85f)); vec3 e, q = pathAt(sp, t, &e); float sz = lerp(.0062f, .0026f, t);
        for (int s = 0; s < 2; s++) { Leaf b = basilLeaf(m, sz * 1.5f, r.u(), .7f, r); b.nv = 2; b.fill = 1; b.nw = 3; b.rib = false; b.pet = 0; leaf(g.at(nodeAt(q, e, 90.f * k + 180 * s, 5)), b); }
        for (int s = 0; s < 6; s++) {
            Xf x = nodeAt(q, e, 90.f * k + 60 * s + 30, 28 + r.r(-8, 8)); Pen f = g.at(x * Rx(-90)); 
            f.mt(k < 6 ? m.sepal : m.budGreen).patch(8, 4, [&](float u, float w) { float a = u * TAU, rr = sz * (.16f + .30f * sinf(w * 2.2f)) * (1 + .12f * cosf(5 * a) * w); return v3(rr * cosf(a), rr * sinf(a), sz * (.25f + 1.f * w)); }, {1, 1}, true);
            if (k > 1 && k < 6 && r.p(.55f)) petals5(f.at(T(0, 0, sz * 1.05f) * Rx(r.r(-15, 15))), m.petalW, sz * .85f, 34, 4, r.u(), petalO(), .7f);
        }
    }
}
void basil(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(7100 + v * 91); struct B { float h, Lb; int nodes, stems; bool fl; float lean; };
    static const B S[6] = {{.150f, .074f, 4, 3, false, .20f}, {.098f, .060f, 3, 4, false, .42f}, {.170f, .056f, 5, 3, true, .20f}, {.066f, .044f, 2, 3, false, .24f}, {.185f, .082f, 5, 2, false, .14f}, {.150f, .058f, 4, 3, true, .30f}}; const B& b = S[v]; basilTone = v == 1 || v == 3 ? m.basilLt : v == 4 ? m.basilDk : -1;
    for (int k = 0; k < b.stems; k++) { float a = v * 1.3f + k * TAU / b.stems + r.r(-.3f, .3f); vec3 o = {cosf(a), sinf(a), 0}; if (!k) { static Crowd cr; cr.s.clear(); crowd = &cr; } Path p = wander(o * (b.stems > 1 ? .008f : 0.f) + v3(0, 0, -.012f), v3(0, 0, 1) + o * b.lean * r.r(.7f, 1.2f), b.h * r.r(.58f, 1.10f) + .012f, 18, .035f, {0, 0, 1}, .035f, r); basilShoot(g, m, p, .0019f, b.Lb * .82f * r.r(.86f, 1.12f), b.nodes + (k & 1), r.r(0, 360), 0, b.fl && k < 2, r); }
}

// ------------------------------------------------------------------------------------------------ herbs
// Feathery umbellifer frond, four times divided: axis, pinnae, pinnules, and a haze of thread segments (each a tapering three-triangle strip)
static void strand(const Pen& g, vec3 a, vec3 d, float len, float w, vec3 bend, Rng& r) {
    vec3 m = a + d * (len * .5f), e = m + normalize(d + bend) * (len * .5f), s = normalize(cross(d, r.sph())), n = cross(s, d); if (n.z < 0) { s = -s; n = -n; } n = normalize(n + v3(0, 0, .8f));
    uint32_t v0 = g.v(a - s * w, n - s * .8f, {0, 0}, {0, 0}), v1 = g.v(a + s * w, n + s * .8f, {0, 0}, {0, 0}), v2 = g.v(m - s * (w * .85f), n - s * .8f, {0, 0}, {0, 0}), v3_ = g.v(m + s * (w * .85f), n + s * .8f, {0, 0}, {0, 0}), v4_ = g.v(e, n, {0, 0}, {0, 0});
    g.t(v0, v1, v3_); g.t(v0, v3_, v2); g.t(v2, v3_, v4_);
}
static void feather(const Pen& g, const PM& m, int mat, float len, float el, float az, float rad, bool young, vec2 base, Rng& r) {
    Leaf l; static const Outline o = outline({{.01f, 0}, {.01f, .5f}, {0, 1}}); l.o = &o; l.L = len; l.pet = len * (young ? .22f : .52f); l.petBend = r.r(-26, 12); l.b1 = r.r(-46, 4); l.b2 = r.r(-58, -8); l.sway = r.r(-40, 40); l.twist = r.r(-40, 40);
    Frames F = leafFrames(l); Pen q = g.at(Rz(az) * T(0, base.x, base.y) * Rx(el)), th = q.mt(mat); Path ax; for (int i = 0; i <= 18; i++) ax.push_back(F.at(lerp(F.t0, .97f, i / 18.f)).pos()); stem(th, ax, .0017f, .0004f, 7);
    { Path sh; for (int i = 0; i <= 5; i++) sh.push_back(F.at(lerp(F.t0, F.t0 * .72f, i / 5.f)).pos()); stem(q.mt(m.ribPale), sh, .0032f, .0018f, 9); }                        // sheathing leaf base
    int np = young ? 8 : 12; for (int k = 0; k < np; k++) for (int s = -1; s <= 1; s += 2) {
        float t = lerp(-.04f, .96f, powf((k + (s > 0 ? .0f : .3f)) / (np - .7f), .88f)) + r.r(-.02f, .02f); if (t > .985f) continue; Xf f = F.at(t); float pl = len * .46f * powf(1 - fmaxf2(t, 0.f) * .88f, .85f) * r.r(.72f, 1.2f), pa = r.r(-.8f, 1.f); vec3 d = normalize(f.col(0) * (s * cosf(pa)) + f.col(1) * r.r(.45f, .9f) + f.col(2) * sinf(pa));
        Path pp{f.pos()}; vec3 a = f.pos(), dd = d; int n1 = 6; const float curl = r.r(-.20f, .12f); for (int i = 0; i < n1; i++) { dd = normalize(dd + f.col(1) * .13f + f.col(2) * curl + r.sph() * .08f); a += dd * (pl / n1); pp.push_back(a); } stem(th, pp, rad * 1.15f, rad * .5f, 4);
        int n2 = std::max(6, (int)(15.f * powf(pl / (len * .46f), .7f))); for (int i = 0; i < n2; i++) { float at = lerp(.06f, .985f, (i + .5f) / n2); vec3 e, c = pathAt(pp, at, &e), u, w; onb(e, u, w); float ph = i * 2.4f + r.r(-.4f, .4f), tl = pl * lerp(.40f, .20f, at) * r.r(.8f, 1.2f);
            vec3 o2 = normalize(e * 1.5f + (u * cosf(ph) + w * sinf(ph)) * .85f), bd = r.sph() * .7f + e * .5f; strand(th, c, o2, tl, rad * .62f, bd, r); vec3 su, sw; onb(o2, su, sw);
            for (int j = 0; j < 8; j++) { float q2 = lerp(.12f, .90f, j / 7.f), ps = j * 2.6f + ph; vec3 b0 = c + (q2 < .5f ? o2 * (tl * q2) : o2 * (tl * .5f) + normalize(o2 + bd) * (tl * (q2 - .5f))); strand(th, b0, normalize(o2 * 1.5f + (su * cosf(ps) + sw * sinf(ps)) * .8f), tl * lerp(.52f, .26f, q2) * r.r(.8f, 1.25f), rad * .50f, r.sph() * .75f + o2 * .5f, r); } }
    }
}
static void dillLike(const Pen& g, const PM& m, bool fennel, Rng& r) {
    int n = fennel ? 9 : 9, mat = fennel ? m.fennel : m.dill; float az = 0; for (int i = 0; i < n; i++) {
        float f = i / (n - 1.f); az += fennel ? 180.f + 22.f + r.r(-8, 8) : 137.5f + r.r(-14, 14); vec2 base = {.004f, 0};
        if (fennel && i < 7) {                                                              // bulb: swollen leaf bases, each clasping the ones inside it, ribbed, closing towards its own stalk
            const float R = .0168f - .0017f * i, H = .030f + .0042f * i; base = {R * .46f, H - .006f}; g.at(Rz(az)).mt(m.fenSheath).patch(30, 14, [&](float u, float w) {
                float x = u * 2 - 1, hw = lerp(168, 24, smoothstep(.30f, .98f, w)) * DEG, a = x * hw, rr = R * (.50f + .55f * sinf(PI * fminf2(1.f, w * .74f + .15f))) * lerp(1.f, .50f, smoothstep(.50f, 1.f, w)); rr += .0007f * cosf(a * 22) * smoothstep(0, .2f, w) + .0026f * powf(fabsf(x), 9.f); return v3(-rr * sinf(a) * 1.10f, rr * cosf(a) * .92f, -.003f + H * w); },
                {1, .035f}, false, false, [](float, float w) { return v2(0, 1 - .92f * smoothstep(.42f, .98f, w)); }); }
        feather(g, m, mat, lerp(.128f, .060f, f) * r.r(.9f, 1.1f), lerp(56, 84, f), az, fennel ? .00030f : .00034f, f > .75f, base, r); }
}
static void mat_(const Pen& g, const PM& m, bool oregano, Rng& r) {   // creeping subshrub: woody runners that turn up to the light, small opposite leaves
    int ns = oregano ? 14 : 44; for (int k = 0; k < ns; k++) {
        float a = k * 137.5f * DEG, q = sqrtf((k + .5f) / ns); vec3 o = {cosf(a), sinf(a), 0}; float len = oregano ? r.r(.085f, .135f) : lerp(.060f, .085f, q) * r.r(.8f, 1.2f); Path p = wander(o * (.004f + .016f * q) + v3(0, 0, -.004f), o * (1.7f * q) + v3(0, 0, .8f), len, 14, .16f, {0, 0, 1}, .12f, r);
        stem(g.mt(M_STEM_WOODY), Path(p.begin(), p.begin() + 8), oregano ? .0011f : .0009f, oregano ? .0008f : .0006f, 6); stem(g.mt(oregano ? m.redRunner : m.barkGreen), Path(p.begin() + 7, p.end()), oregano ? .0008f : .0006f, .0004f, 6);
        int nn = oregano ? 7 : 16; float az = r.r(0, 180); for (int i = 0; i < nn; i++) { float t = lerp(.14f, .97f, (i + .5f) / nn); vec3 d, c = pathAt(p, t, &d); az += 90 + r.r(-12, 12);
            for (int s = 0; s < 2; s++) { if (t < .3f && r.p(.25f)) continue; Leaf l; l.o = oregano ? &ovateO() : &thymeO(); l.seed = r.u(); l.L = (oregano ? .0185f : .0062f) * (1 - .45f * t * t) * r.r(.8f, 1.2f); l.W = oregano ? 1.05f : .85f; l.mat = t > .85f ? (oregano ? m.coriander : m.oregano) : (oregano ? m.oregano : m.thyme); if (t < .25f && r.p(.25f)) l.mat = m.dryLf; l.rib = oregano; l.ribMat = m.ribGreen; l.r0 = .0005f; l.rp = .0006f; l.r1 = .0002f; l.ribN = 5; l.pet = oregano ? l.L * .22f : 0; l.nv = oregano ? 3 : 1; l.fill = oregano ? 3 : 3; l.nw = oregano ? 3 : 2; l.vw = .02f; l.keel = 16; l.arch0 = l.arch1 = oregano ? -18.f : -38.f; l.b1 = r.r(-20, 14); l.b2 = r.r(-30, 10); l.puff = .035f; l.groove = .01f; l.veinM = .4f; l.lift = .45f; l.gap = 0; l.arc = .3f;
                leaf(g.at(nodeAt(c, d, az + 180 * s, lerp(22, 50, t) + r.r(-10, 10))), l); }
        }
        vec3 d, c = pathAt(p, 1, &d); if (oregano && k % 3 == 0) for (int i = 0; i < 16; i++) { float ph = i * 137.5f, e = lerp(5, 85, i / 15.f); Xf x = nodeAt(c + d * (.004f * i / 15.f), d, ph, e); g.at(x * T(0, .0036f, 0)).mt(i % 3 ? m.sepal : m.chiveFl).ellipsoid({.0011f, .0019f, .0011f}, 8); if (i % 3 == 0) petals5(g.at(x * T(0, .0050f, 0) * Rx(-90)), m.petalLilac, .0022f, 26, 4, r.u(), petalO(), .6f); }
        else for (int i = 0; i < 4; i++) { Leaf l; l.o = &ovateO(); l.L = oregano ? .0075f : .0034f; l.mat = m.coriander; l.rib = false; l.nv = 2; l.fill = 1; l.nw = 3; l.keel = 28; l.b1 = 25; l.seed = r.u(); leaf(g.at(nodeAt(c, d, az + 90 * i, 62)), l); }
    }
}
static void chives(const Pen& g, const PM& m, Rng& r) {
    for (int k = 0; k < 58; k++) { float a = k * 137.5f * DEG, q = sqrtf((k + .5f) / 58); vec3 o = {cosf(a), sinf(a), 0}; bool old = k > 52; float len = r.r(.11f, .215f) * (1 - .25f * q); Path p = wander(o * (.017f * q) + v3(0, 0, -.004f), o * (.42f * q) + v3(0, 0, 1) + r.sph() * .10f, len, 12, .028f, old ? o - v3(0, 0, .7f) : (r.p(.2f) ? o : v3(0, 0, 1)), old ? .10f : .03f, r);
        float r0 = r.r(.0010f, .0017f); g.mt(old ? m.dryLf : m.chive); Prof pr; int n = 8; for (int i = 0; i <= n; i++) { float t = TAU * i / n; vec2 d = {cosf(t), .82f * sinf(t)}; pr.push_back({d * r0, d, 0, false}); } g.mt(old ? m.strYel : m.chive).sweep(p, pr, false, {0, 0, 0}, true, [](float t) { return t < .65f ? 1.f : fmaxf2(.06f, sqrtf(1 - sqr((t - .65f) / .352f))); });
        stem(g.mt(m.ribPale), Path{p[0] - v3(0, 0, .004f), p[0], lerp(p[0], p[1], .7f)}, r0 * 1.7f, r0 * 1.05f, 8);
        if (k % 11 == 2 && !old) { vec3 d, c = pathAt(p, .97f, &d); g.mt(m.ribPale).at(frame(c, d)).ellipsoid({.0022f, .0022f, .0025f}, 10); bool bud = k == 24; if (bud) { g.mt(m.chiveFl).at(frame(c + d * .006f, d)).patch(14, 10, [](float u, float w) { float a = u * TAU, q = .0046f * powf(fmaxf2(0.f, sinf(PI * powf(w, .75f))), .8f) * (1 + .05f * cosf(7 * a)); return v3(q * cosf(a), q * sinf(a), -.007f + .018f * w); }, {1, 1}, true); continue; }
            const float mix = r.r(.25f, .75f); for (int i = 0; i < 38; i++) { const bool pale = r.p(mix); float z = 1 - 1.62f * (i + .5f) / 38, ph = i * 137.5f * DEG, s = sqrtf(1 - z * z); vec3 u, w; onb(d, u, w); vec3 e = normalize(d * z + (u * cosf(ph) + w * sinf(ph)) * s), b = c + e * r.r(.0070f, .0088f); g.mt(m.budGreen).rod(c, b, .00022f, 4); 
                Pen f = g.at(frame(b, e) * Rz(r.r(0, 60))); for (int j = 0; j < 6; j++) { Leaf l; l.o = &ovateO(); l.L = .0064f; l.W = .62f; l.mat = pale ? m.chivePale : m.chiveFl; l.rib = false; l.nv = 1; l.fill = 1; l.nw = 2; l.keel = 22; l.b1 = 24; l.b2 = -26; l.seed = r.u(); l.veinM = .7f; l.ribw = .2f; leaf(f.at(Rz(j * 60.f) * T(0, .0004f, 0) * Rx(66)), l); } } }
    }
}
static void coriander(const Pen& g, const PM& m, Rng& r) {   // ternate leaves, each segment a lobed, toothed fan
    // half outline of a coriander leaflet, degrees from the tip and radius: three lobes, each cut again into blunt teeth with narrow notches, wedge-shaped base
    static const Outline fan = [] { static const float C[15][2] = {{0, 1.f}, {8, .880f}, {15, .930f}, {22.5f, .760f}, {27, .360f}, {32, .700f}, {40, .900f}, {47, .790f}, {54, .865f}, {61, .715f}, {68, .745f}, {76, .420f}, {86, .500f}, {98, .270f}, {118, .055f}};
        Outline w = outlinePolar([](float p) { int i = 0; while (i < 13 && p > C[i + 1][0]) i++; float t = saturate((p - C[i][0]) / (C[i + 1][0] - C[i][0])); bool up = C[i + 1][1] > C[i][1]; t = up ? sinf(t * PI * .5f) : 1 - cosf(t * PI * .5f); t = lerp(t, (p - C[i][0]) / (C[i + 1][0] - C[i][0]), .35f); return lerp(C[i][1], C[i + 1][1], saturate(t)); }, 118);
        for (int i = 13; i > 0; i--) { w.veins.push_back(1 - C[i][0] / 118.f); w.vs.push_back(i == 6 || i == 12 ? 1.f : i == 8 || i == 10 || i == 2 ? .55f : 0.f); } return w; }();
    float az = 0; int n = 25; for (int i = 0; i < n; i++) { float f = i / (n - 1.f); az += 137.5f + r.r(-15, 15); float len = lerp(.085f, .15f, r.f()) * (f > .8f ? .5f : 1.f); vec3 o = {cosf(az * DEG), sinf(az * DEG), 0}; Path p = wander(o * .003f + v3(0, 0, -.004f), o * lerp(.75f, .15f, f) + v3(0, 0, 1), len, 14, .045f, {0, 0, 1}, .03f, r); stem(g.mt(f < .2f ? m.redRunner : m.basilStem), p, .0014f, .0007f, 8, .1f);
        auto seg = [&](vec3 c, vec3 d, float L, float pet) { Leaf l; l.o = &fan; l.L = L; l.W = 1.f; l.seed = r.u(); l.mat = i == 0 ? m.strYel : m.coriander; l.ribMat = m.ribGreen; l.pet = pet; l.rp = .0006f; l.r0 = .0005f; l.r1 = .0002f; l.ribN = 5; l.fill = 1; l.nw = 4; l.vw = .006f; l.irr = .08f; l.b1 = r.r(-50, 14); l.b2 = r.r(-74, 20); l.keel = r.r(-6, 38); l.arch0 = r.r(-60, 34); l.arch1 = r.r(-96, 20); l.sway = r.r(-20, 20); l.twist = r.r(-52, 52); l.shade = .4f * r.f(); l.und = .085f; l.undN = 2.2f; l.puff = .006f; l.groove = .004f; if (i == 1) l.dry = .5f; leaf(g.at(leafAt(c, d, normalize(v3(0, 0, 1) - o * .25f + r.sph() * .62f))), l); };
        for (int k = 0; k < 2; k++) { float t = k ? 1.f : .60f; if (!k && f > .7f) continue; vec3 d, c = pathAt(p, t, &d), s = normalize(cross(d, normalize(o + v3(.01f, 0, 0)))); float L = (k ? .0190f : .0140f) * r.r(.80f, 1.20f) * (f > .8f ? .7f : 1.f); if (k) seg(c, normalize(d + o * .5f), L, L * .75f); for (int e = -1; e <= 1; e += 2) seg(c, normalize(d * .5f + s * (float)e * 1.3f + o * .2f), L * .80f, L * .42f); }
    }
}
void herb(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(4400 + v * 37);
    switch (v) { case 0: dillLike(g, m, false, r); break; case 1: mat_(g, m, false, r); break; case 2: chives(g, m, r); break; case 3: coriander(g, m, r); break; case 4: dillLike(g, m, true, r); break; default: mat_(g, m, true, r); }
}
}
