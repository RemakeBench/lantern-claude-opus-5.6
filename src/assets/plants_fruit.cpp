// Fruiting plants: strawberry, pepper, cherry tomato.
#include "plants_kit.h"
namespace plants {
static const Outline& sepalO() { static const Outline o = outline({{.16f, 0}, {.21f, .18f}, {.17f, .48f}, {.08f, .80f}, {.02f, .95f}, {0, 1.f}}); return o; }
static const Outline& roundPetal() { static const Outline o = outline({{.10f, 0}, {.22f, .14f}, {.44f, .42f}, {.50f, .68f}, {.36f, .92f}, {.12f, .985f}, {0, .97f}}); return o; }
static const Outline& starPetal() { static const Outline o = outline({{.14f, 0}, {.20f, .20f}, {.22f, .42f}, {.13f, .76f}, {.03f, .96f}, {0, 1.f}}); return o; }

// Closed fruit body along local +Z (away from the stalk) with a bent axis: rad(t, angle) in metres
void fruitBody(const Pen& g, float len, float bend, int nu, int nv, const std::function<float(float, float)>& rad, float flat) {
    g.patch(nu, nv, [&](float u, float w) {
        float a = u * TAU, r = rad(w, a), t = w, k = bend * DEG / len, th = k * t * len; vec3 c = fabsf(bend) > .5f ? v3((1 - cosf(th)) / k, 0, sinf(th) / k) : v3(0, 0, t * len); vec3 x = {cosf(th), 0, -sinf(th)};
        return c + x * (r * cosf(a)) + v3(0, r * sinf(a) * flat, 0); }, {1, 1}, true);
}
void sepals(const Pen& g, int mat, int n, float L, float W, float up, float curl, float r0, Rng& r) {      // calyx on the z = 0 plane, opening towards -Z is negative `up`
    for (int i = 0; i < n; i++) { Leaf l; l.o = &sepalO(); l.L = L * r.r(.85f, 1.12f); l.W = W; l.mat = mat; l.rib = false; l.nv = L > .012f ? 2 : 1; l.fill = 1; l.nw = L > .012f ? 3 : 2; l.keel = 14; l.arch0 = 12; l.b1 = curl * .3f + r.r(-14, 14); l.b2 = curl + r.r(-24, 24); l.sway = r.r(-14, 14); l.twist = r.r(-25, 25); l.seed = r.u(); l.veinM = .4f; l.lift = 1.2f; leaf(g.at(Rz(360.f * i / n + r.r(-6, 6)) * T(0, r0, 0) * Rx(up + r.r(-8, 8))), l); }
}

// ------------------------------------------------------------------------------------------------ strawberry
static void achene(const Pen& g, float s, int mat) { g.mt(mat).ellipsoid({s * .52f, s * .85f, s * .42f}, 5); }
static void berry(const Pen& g, const PM& m, float R, float ripe, Rng& r) {   // ripe 0 green, .5 pale/blush, 1 red. Stalk at the origin, fruit along +Z
    float H = R * lerp(1.12f, 1.38f, r.f()), taper = r.r(.20f, .36f), sq = r.r(.90f, 1.f), wob = r.r(0, 50); int N = (int)(ripe > .3f ? 128 : 92); std::vector<vec3> sd;
    auto surf = [&](vec3 d) { float z = d.z, q = 1 - taper * z - .10f * z * z; vec3 p = {d.x * R * q, d.y * R * q * sq, H * z}; return p * (1 + .035f * gnoise(d * 1.7f + v3(wob))) + v3(0, 0, H * .90f - .10f * R * expf(-6 * (1 + z)) * -1.f); };
    for (int i = 0; i < N; i++) { float z = -.90f + 1.86f * (i + .5f) / N, s = sqrtf(fmaxf2(0, 1 - z * z)), a = i * 2.399963f; sd.push_back(normalize(v3(s * cosf(a), s * sinf(a), z) + r.sph() * .045f)); }
    float dr = 1.9f / sqrtf((float)N), dep = R * lerp(.035f, .070f, ripe); int nu = ripe > .3f ? 60 : 40, nv = ripe > .3f ? 34 : 24;
    int mat = ripe > .70f ? m.berryRed : (ripe > .52f ? m.berryPink : (ripe > .30f ? m.berryBlush : m.berryPale));
    auto body = [&](float u, float w) { float a = u * TAU, b = PI * w; vec3 d = {sinf(b) * cosf(a), sinf(b) * sinf(a), -cosf(b)}; float best = 9; for (auto& s : sd) best = fminf2(best, length2(d - s)); best = sqrtf(best) / dr; vec3 p = surf(d); float h = -dep * expf(-sqr(best / .52f)) + dep * .35f * smoothstep(.3f, 1.f, best); return p + d * h; };
    g.mt(mat).patch(nu, nv, body, {1, 1}, true);
    for (auto& s : sd) { vec3 p = surf(s), n = normalize(v3(s.x, s.y, s.z * .8f + taper * .35f)); achene(g.at(leafAt(p - n * (dep * .78f), v3(0, 0, 1) + s * .01f, n)), R * .070f * r.r(.72f, 1.22f), ripe > .52f && r.p(.82f) ? m.seed : m.seedDark); }
    sepals(g.at(0, 0, R * .02f), m.sepal, 6, R * r.r(1.30f, 1.60f), 1.25f, ripe > .5f ? 2.f : -8.f, ripe > .5f ? 26.f : -24.f, R * .07f, r); sepals(g.at(Rz(36) * T(0, 0, -R * .02f)), m.sepal, 5, R * 1.10f, .9f, ripe > .5f ? -14.f : -20.f, -34, R * .07f, r);
}
static void strawFlower(const Pen& g, const PM& m, float R, Rng& r) {   // opens towards +Z
    petals5(g, m.petalW, R, 14, 5, r.u(), roundPetal()); sepals(g.at(Rz(36) * T(0, 0, -.0006f)), m.sepal, 5, R * .85f, 1.f, 4, -10, R * .08f, r);
    g.mt(m.pollen).patch(18, 9, [&](float u, float w) { float a = u * TAU, b = (1 - w) * PI * .5f; return v3(R * .27f * sinf(b) * cosf(a), R * .27f * sinf(b) * sinf(a), R * .30f * cosf(b)); }, {1, 1}, true);
    for (int i = 0; i < 44; i++) { float z = 1 - (i + .5f) / 44, s = sqrtf(1 - z * z), a = i * 2.4f; g.mt(m.pollen).at(R * .27f * s * cosf(a), R * .27f * s * sinf(a), R * .30f * z).ellipsoid({R * .034f, R * .034f, R * .05f}, 5); }
    for (int i = 0; i < 18; i++) { float a = i * TAU / 18 + r.r(-.1f, .1f), q = r.r(.38f, .46f) * R, z = r.r(.16f, .30f) * R; vec3 e = {q * cosf(a), q * sinf(a), z}; g.mt(m.budGreen).rod({.24f * R * cosf(a), .24f * R * sinf(a), .03f * R}, e, R * .014f, 4); g.mt(m.petalY).at(T(e) * Rz(a / DEG)).ellipsoid({R * .035f, R * .055f, R * .03f}, 6); }
}
static void trifoliate(const Pen& g, const PM& m, vec3 c, vec3 d, vec3 up, float L, float young, bool old, Rng& r) {
    static const Outline mid = outline({{.04f, 0}, {.15f, .055f}, {.325f, .20f}, {.425f, .41f}, {.435f, .62f}, {.350f, .815f}, {.195f, .945f}, {0, 1.f}});
    vec3 s = normalize(cross(d, up)); for (int k = -1; k <= 1; k++) {
        Leaf l; l.o = &mid; l.L = L * (k ? .92f : 1.f) * r.r(.80f, 1.08f); l.W = r.r(1.f, 1.12f); l.seed = r.u(); l.mat = old ? m.strYel : (young > .6f ? m.strawNew : m.strawLf); l.ribMat = m.ribGreen; l.pet = L * (k ? .05f : .14f); l.rp = .0010f; l.r0 = .0008f; l.r1 = .0001f; l.ribN = 6;
        l.shade = young > .5f ? 0 : .5f * r.f() * r.f() + .1f; l.nv = L > .03f ? 8 : 6; l.fill = 3; l.round = .8f; l.nw = 4; l.vw = .008f; l.v0 = .16f; l.v1 = .97f; l.tooth = .034f; l.toothFwd = .35f; l.lift = .62f; l.gap = .02f; l.arc = .14f; l.puff = .014f; l.groove = .002f; l.und = .085f; l.undN = 2.4f; l.bump = .030f; l.bumpN = 6;
        l.keel = lerp(r.r(12, 44), 62, young); l.arch0 = lerp(r.r(-30, 16), 10, young); l.arch1 = lerp(r.r(-58, 6), 6, young); l.b1 = lerp(-8, 16, young) + r.r(-22, 14); l.b2 = lerp(-34, 8, young) + r.r(-30, 22); l.sway = k * -6.f + r.r(-9, 9); l.twist = r.r(-26, 26); l.irr = .05f; l.rA = .022f; l.rN = 3; if (old) l.dry = .9f; else if (r.p(.15f)) l.dry = .35f;
        vec3 dd = normalize(k ? d * lerp(.28f, 1.1f, young) + s * (float)k + up * .10f : d); leaf(g.at(leafAt(c, dd, up + s * (k * -.22f))), l);
    }
}
static void strawPlant(const Pen& g, const PM& m, int n, float pet, float L, bool oldLeaf, Rng& r) {
    g.mt(M_STEM_WOODY).lathe({{0, -.010f}, {.007f, -.010f}, {.0095f, 0}, {.0085f, .008f}, {.004f, .013f}, {0, .014f}}, .001f, 18);
    float az = r.r(0, 360); for (int i = 0; i < n; i++) {
        float f = i / (n - 1.f), young = f > .82f ? 1.f : 0.f; az += 137.5f + r.r(-10, 10); vec3 o = {cosf(az * DEG), sinf(az * DEG), 0}; float len = pet * lerp(.92f, .95f, f) * r.r(.85f, 1.12f) * (young ? .7f : 1.f);
        Path p = wander(o * .006f + v3(0, 0, .003f), o * (lerp(1.25f, .10f, f) + r.r(-.25f, .25f)) + v3(0, 0, 1), len * r.r(.80f, 1.14f), 14, .034f, o + v3(0, 0, .15f - 1.1f * (1 - f)) + v3(-o.y, o.x, 0) * r.r(-.8f, .8f), lerp(.080f, .03f, f), r); { const float rd = r.r(.18f, .62f); stalkStem(g.mt(m.strawPet), spline(p, 2), .00135f, .00085f, 8, r.u(), .10f, [rd](float t) { return .80f * (1 - smoothstep(rd * .2f, rd * 1.5f, t)); }); hairs(g.mt(m.ribPale), p, .00135f, .00085f, 130, .0025f, r.u());
          Path sh(p.begin(), p.begin() + 4); stalkStem(g.mt(m.strawPet), spline(sh, 3), .0026f, .00125f, 9, r.u(), .08f, [](float t) { return .92f - .22f * t; }); }
        vec3 d, c = pathAt(p, 1, &d); trifoliate(g, m, c, normalize(d + o * .55f), normalize(v3(0, 0, 1) + o * r.r(-.55f, .75f) + r.sph() * .28f), L * lerp(1.05f, .8f, f) * (young ? .6f : 1.f), young ? .9f : 0, i == 0 && oldLeaf, r);
    }
}
void strawberry(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(6100 + v * 119); struct Sb { int n; float pet, L; int trusses, stage; bool runner; };
    static const Sb S[6] = {{13, .105f, .062f, 2, 2, false}, {12, .098f, .058f, 2, 1, true}, {14, .115f, .062f, 2, 3, false}, {8, .070f, .048f, 1, 0, false}, {13, .100f, .060f, 3, 1, false}, {12, .110f, .063f, 2, 2, true}}; const Sb& s = S[v];
    strawPlant(g, m, s.n, s.pet, s.L, v == 1 || v == 5, r);
    std::vector<vec4> fr; for (int k = 0; k < s.trusses; k++) {
        float a = (v * 47 + k * 360.f / s.trusses + r.r(-20, 20) - 90) * DEG; vec3 o = {cosf(a), sinf(a), 0}, side = {-sinf(a), cosf(a), 0}; Path p = wander(o * .006f + v3(0, 0, .004f), o * 1.2f + v3(0, 0, 1.f), .098f, 14, .02f, o + v3(0, 0, -.55f), .085f, r); stem(g.mt(m.basilStem), p, .0016f, .0012f, 9); hairs(g.mt(m.ribPale), p, .0016f, .0012f, 40, .0014f, r.u());
        int nb = s.stage == 0 ? 2 : 4; for (int i = 0; i < nb; i++) {
            float t = i == 0 ? 1.f : lerp(.98f, .55f, i / (float)nb); vec3 d, c = pathAt(p, t, &d); float rank = i + k * .7f; int st = s.stage; bool flower = st == 0 || (i == nb - 1) || (st == 1 && k == 0 && i >= 1);
            vec3 dir = normalize(o * (i ? .55f : 1.f) + side * (i == 0 ? 0.f : (i & 1 ? .8f : -.8f)) + v3(0, 0, flower ? .75f : -.35f)); vec3 e = c + dir * r.r(.024f, .040f) + v3(0, 0, flower ? .014f : -.010f), ed = normalize(flower ? dir * .5f + v3(0, 0, 1) : dir * 1.05f + v3(0, 0, -.55f) + r.sph() * .35f);
            { const float bR = flower ? .012f : .0135f; for (int it = 0; it < 24; it++) { bool ok = true; for (auto& q0 : fr) { vec3 x = e + ed * bR, dl = x - v3(q0.x, q0.y, q0.z); float l0 = length(dl), wt = bR + q0.w + .0015f; if (l0 < wt) { ok = false; e += (dl * (1.f / fmaxf2(l0, 1e-4f)) + dir * .3f) * ((wt - l0) * .6f + .0002f); } } if (ok) break; } vec3 x = e + ed * bR; fr.push_back({x.x, x.y, x.z, bR}); }      // fruit never touch
            hermite(g.mt(m.basilStem), c, d * .02f + dir * .02f, e, ed * .022f, .0011f, .0009f, 7); if (i == 1) { Leaf b; b.o = &sepalO(); b.L = .014f; b.mat = m.sepal; b.rib = false; b.nv = 3; b.fill = 1; b.nw = 4; b.keel = 20; leaf(g.at(leafAt(c, dir - d * .3f, v3(0, 0, 1))), b); }
            Pen q = g.at(frame(e, ed, side) * Rz(r.r(0, 360))); if (flower) { strawFlower(q, m, .0115f * r.r(.9f, 1.1f), r); continue; }
            float ripe = clampf((st == 3 ? 1.15f : st == 2 ? 1.f : .75f) - rank * .30f, 0, 1); berry(q, m, lerp(.0064f, .0118f, powf(ripe, .6f)) * r.r(.76f, 1.10f), ripe, r);
        }
    }
    if (s.runner) { float a = (v * 47 + 200) * DEG; vec3 o = {cosf(a), sinf(a), 0}; vec3 sd0 = {-o.y, o.x, 0}; Path p = arcPath(o * .008f + v3(0, 0, .003f), o * .10f + v3(0, 0, .10f), o * .150f + sd0 * r.r(-.03f, .03f) + v3(0, 0, .012f), o * .12f + v3(0, 0, -.085f) + sd0 * r.r(-.05f, .05f), 30); stem(g.mt(m.redRunner), p, .0013f, .0010f, 8, 0, {.55f}, .28f); vec3 d, c = pathAt(p, .55f, &d); Leaf b; b.o = &sepalO(); b.L = .011f; b.mat = m.oregano; b.rib = false; b.nv = 2; b.fill = 1; b.nw = 3; b.keel = 30; leaf(g.at(leafAt(c, d, v3(0, 0, 1))), b);
        vec3 e = pathAt(p, 1, &d); for (int i = 0; i < 3; i++) { vec3 oo = normalize(d + r.sph() * .7f + v3(0, 0, .5f)); vec3 t = e + oo * .022f + v3(0, 0, .012f * i); hermite(g.mt(m.basilStem), e, v3(0, 0, .02f), t, oo * .02f, .0009f, .0007f, 6); trifoliate(g, m, t, normalize(oo + v3(0, 0, .3f)), normalize(v3(0, 0, 1) + r.sph() * .2f), .022f, i == 2 ? .85f : .3f, false, r); } for (int i = 0; i < 6; i++) { vec3 q = normalize(r.sph() + v3(0, 0, -1.3f)); hermite(g.mt(M_ROOT), e, q * .01f, e + q * r.r(.008f, .018f), r.sph() * .01f, .0005f, .0002f, 5, 5); } }
}

// ------------------------------------------------------------------------------------------------ pepper
static void pepperFruit(const Pen& g, const PM& m, int kind, float size, float ripe, Rng& r) {   // stalk end at the origin, fruit along +Z
    const float sd = r.r(0, 40), pick = r.f(); int mat = ripe > .78f ? (kind == 5 ? m.pepOrange : m.pepRed) : ripe > .56f ? (pick < .5f ? (kind == 5 ? m.pepOrTurn : m.pepStreak) : kind == 4 ? m.pepTurn : m.pepOrTurn) : ripe > .32f ? (pick < .6f ? m.pepStreakG : m.pepTurn) : m.pepGreen;
    const float len = size * (kind == 0 ? r.r(1.18f, 1.36f) : kind == 5 ? 1.05f : 1.f), R = kind == 0 ? size * r.r(.42f, .50f) : kind == 5 ? size * .42f : size * (kind == 1 ? r.r(.095f, .135f) : kind == 2 ? r.r(.11f, .15f) : r.r(.17f, .23f));
    // axis: an uneven bow with one kink and a slow turn out of the plane
    const float bow = (kind == 0 ? r.r(-9, 9) : kind == 5 ? r.r(-16, 16) : kind == 4 ? r.r(-38, 38) : r.r(-85, 85)) * DEG, kink = (kind == 1 || kind == 4 ? r.r(-34, 34) : r.r(-8, 8)) * DEG, wk = r.r(.35f, .72f), tw = r.r(-1.3f, 1.3f); vec3 ax[33], dr[33]; { vec3 q = v3(0); for (int i = 0; i <= 32; i++) { float w = i / 32.f, th = bow * powf(w, 1.3f) + kink * smoothstep(wk - .14f, wk + .14f, w), ph = tw * w; dr[i] = {sinf(th) * cosf(ph), sinf(th) * sinf(ph), cosf(th)}; ax[i] = q; q += dr[i] * (len / 32.f); } }
    const int lobes = kind == 0 ? (r.p(.45f) ? 3 : 4) : kind == 5 ? 4 : 3; float amp[5]; for (float& q : amp) q = kind == 0 ? r.r(.91f, 1.07f) : r.r(.84f, 1.10f); vec3 dent[3]; for (auto& q : dent) q = {r.r(.18f, .82f), r.r(0, TAU), r.r(.03f, .16f) * (kind == 0 ? .30f : 1.f)}; const float ps = r.r(0, TAU), tipE = kind == 4 ? r.r(2.4f, 3.8f) : r.r(1.25f, 2.3f), fold = r.r(.06f, .15f), crease = r.r(0, TAU);
    auto surf = [&](float ang, float w) {
        float f = saturate(w) * 32; int i = std::min(31, (int)f); vec3 P0 = lerp(ax[i], ax[i + 1], f - i), D = normalize(lerp(dr[i], dr[i + 1], f - i)), X = normalize(v3(1, 0, 0) - D * D.x), Y = cross(D, X); float rr, dz = 0; const vec3 cn = {cosf(ang), sinf(ang), 0};
        float lp = (ang - ps) * lobes / TAU, li = floorf(lp), lx = lp - li, lobe = powf(sqr(sinf(PI * lx)) + .004f, .34f), am = lerp(1.f, amp[((int)li % lobes + lobes) % lobes], lobe);
        if (kind == 0 || kind == 5) {
            float c = powf(fmaxf2(0.f, sinf(PI * powf(w, kind == 5 ? .72f : .80f))), kind == 5 ? .75f : .44f), top = expf(-sqr(w / .20f)), bot = expf(-sqr((1 - w) / .22f)); rr = R * c * am * (1 - (.29f + .22f * top + .26f * bot) * (1 - lobe)) * (1 - .24f * w);
            dz = len * (.20f * expf(-sqr(c / .46f)) * (w < .5f ? 1.f : -1.1f) + .055f * bot * (lobe - .4f) * am - .030f * top * lobe);                      // sunk stalk end, shoulders and feet standing out per lobe
        } else {
            float c = kind == 4 ? powf(fmaxf2(0.f, 1 - powf(w, tipE)), .55f) * (1 - .26f * w) : powf(fmaxf2(0.f, 1 - powf(w, tipE)), .85f), sh = saturate(w / .13f); c *= lerp(.30f, 1.f, sqrtf(fmaxf2(0.f, 1 - sqr(1 - sh))));
            rr = R * c * (1 + fold * cosf(5 * ang + sd) * expf(-sqr((w - .05f) / .10f)) + .05f * (lobe - .6f) * (1 - w) - .13f * expf(-sqr(sinf((ang - crease) * .5f) / .20f)) * smoothstep(.08f, .3f, w) * (1 - smoothstep(.7f, .95f, w))) * (1 + .022f * sinf(w * 46 + 3 * gnoise(v3(cn.x * 1.5f, cn.y * 1.5f, w * 5 + sd))) * (kind == 1 ? 1.f : .5f));
        }
        for (auto& q : dent) rr *= 1 - q.z * expf(-sqr((w - q.x) / .10f) - sqr(sinf((ang - q.y) * .5f) / .28f));
        rr *= 1 + (kind == 0 ? .035f : .07f) * gnoise(v3(cn.x * 1.2f, cn.y * 1.2f, w * (kind == 0 ? 2.2f : 4.2f) + sd)) + (kind == 0 ? 0.f : .030f) * gnoise(v3(cn.x * 2.8f, cn.y * 2.8f, w * 12 + sd)); return P0 + (X * cn.x + Y * cn.y) * (rr + 1e-6f) + D * dz; };
    const bool wide = kind == 0 || kind == 5; g.mt(mat).patch(kind == 0 ? 88 : wide ? 64 : 28, kind == 0 ? 56 : wide ? 40 : 34, [&](float u, float w) { return surf(u * TAU, w); }, {1, 1}, true);
    // calyx: a five-pointed cap that lies on the skin, thick in the middle where the stalk swells into it
    const float wm = wide ? .082f : kind == 4 ? .050f : .040f; g.mt(m.basilStem).patch(45, 9, [&](float u, float t) { float ang = u * TAU, pt = .5f + .5f * cosf(5 * ang + sd), w = wm * t * (1 + .95f * t * (pt - .45f)); vec3 q = surf(ang, w); vec3 o = normalize(v3(cosf(ang), sinf(ang), 0) * .7f + v3(0, 0, -.7f)); return q + o * (.0009f * (1 - .75f * t * t)) + v3(0, 0, -.0052f * expf(-sqr(t / .30f)) - (wide ? .0018f : .0006f) * expf(-sqr(t / .7f))); }, {1, 1}, true);
}
static void pepperFlower(const Pen& g, const PM& m, float R, Rng& r) { petals5(g, m.petalC, R, -4, 6, r.u(), starPetal(), .8f); g.mt(m.budGreen).patch(12, 5, [&](float u, float w) { float a = -u * TAU, q = R * lerp(.30f, .10f, w); return v3(q * cosf(a), q * sinf(a), -R * .30f * w - .0002f); }, {1, 1}, true); for (int i = 0; i < 6; i++) { float a = i * 60 * DEG + .5f; vec3 d = {cosf(a), sinf(a), 0}; g.mt(m.petalW).rod(d * R * .06f, d * R * .15f + v3(0, 0, R * .20f), R * .02f, 5); g.mt(M_FRUIT_PURPLE).at(T(d * R * .17f + v3(0, 0, R * .32f)) * Rz(a / DEG) * Ry(14)).ellipsoid({R * .05f, R * .06f, R * .14f}, 6); } g.mt(m.budGreen).rod({0, 0, 0}, {0, 0, R * .44f}, R * .025f, 5); }
static Leaf pepperLeaf(const PM& m, float L, float yng, Rng& r) {
    static const Outline o = outline({{.02f, 0}, {.11f, .06f}, {.215f, .22f}, {.235f, .38f}, {.185f, .60f}, {.095f, .82f}, {.03f, .95f}, {0, 1.f}}); Leaf l; l.o = &o; l.L = L; l.W = r.r(.92f, 1.1f); l.seed = r.u(); l.mat = yng > .6f ? m.pepNew : m.pepLf; l.ribMat = m.ribGreen; l.pet = L * lerp(.40f, .18f, yng); l.petBend = r.r(-22, 4); l.rp = .0011f; l.r0 = .0008f; l.r1 = .0001f; l.ribN = 6; l.chan = .5f;
    l.nv = L > .045f ? 8 : L > .025f ? 5 : 3; l.fine = L > .045f ? 1 : 0; l.band = 1; l.bump = L > .045f ? .020f : 0; l.bumpN = 10; l.fill = 1; l.nw = L > .05f ? 6 : L > .03f ? 4 : 3; l.vw = .010f; l.lift = .55f; l.gap = 0; l.arc = .30f; l.puff = .024f; l.groove = .005f; l.veinM = .40f; l.und = .080f; l.undN = 2.3f; l.keel = lerp(r.r(4, 34), 34, yng); l.arch0 = lerp(r.r(-46, 34), 10, yng); l.arch1 = lerp(r.r(-88, 26), 6, yng); l.b1 = lerp(-24, 14, yng) + r.r(-22, 22); l.b2 = lerp(-56, 0, yng) + r.r(-36, 30); l.sway = r.r(-26, 26); l.twist = r.r(-46, 46); l.irr = .045f; l.rA = .030f; l.rN = 2.6f; return l;
}
static void pepperBranch(const Pen& g, const PM& m, vec3 a, vec3 d, float len, float rad, int depth, int maxd, float Lf, int kind, float ripe, int& fruits, Rng& r) {
    Path p = wander(a, d, len, 10, .05f, {0, 0, 1}, .05f, r); bool wood = depth < 2; const uint32_t bs = r.u(); if (!depth) { stalkStem(g.mt(m.pepStem), spline(p, 2), rad * 1.06f, rad * .80f, 11, bs, .11f, [bs](float t) { return 1.02f - .94f * smoothstep(.10f, 1.f, t + .20f * gnoise(v2(t * 6.f, (bs % 97) * 1.f))); }, {.16f, .30f, .45f, .62f, .80f, .985f}, .24f);      // bark thins out into green skin over the whole trunk
        for (int q = 0; q < 14; q++) { float tl = r.r(.06f, .55f); vec3 e2, x = pathAt(p, tl, &e2), u2, w2; onb(e2, u2, w2); float an = r.r(0, TAU); vec3 o2 = u2 * cosf(an) + w2 * sinf(an); g.mt(tl < .32f ? m.bark : m.bark1).at(leafAt(x + o2 * (rad * .95f), e2, o2)).ellipsoid({rad * r.r(.20f, .38f), rad * .09f, rad * .08f}, 6); } }
    else if (wood) stalkStem(g.mt(m.pepStem), spline(p, 2), rad, rad * .78f, 9, bs, .07f, [](float t) { return .10f * (1 - t); }, {.55f, .985f}, .30f); else stem(g.mt(m.basilStem), p, rad, rad * .78f, 9, .12f, {.55f, .985f}, .30f); vec3 e, c = pathAt(p, 1, &e);
    float az = r.r(0, 360); int nl = depth == 0 ? 8 : 1; for (int i = 0; i < nl; i++) { float t = depth ? .55f : lerp(.13f, .92f, i / 7.f); vec3 dd, q = pathAt(p, t, &dd); az += 137.5f; float yng = (float)depth / (maxd + 1); Leaf l = pepperLeaf(m, Lf * (1 - .35f * yng) * r.r(.52f, 1.22f), yng * .5f, r); if (!depth) { l.pet *= r.r(.45f, .80f); if (i < 3) l.L *= .74f; if (!i && kind != 0 && kind != 3 && kind != 2) { l.mat = m.tomYel; l.dry = .6f; } } leaf(g.at(nodeAt(q, dd, az, lerp(12, 42, yng)) * T(0, rad * .7f, 0)), l); }
    if (depth >= maxd) { for (int i = 0; i < 5; i++) { Leaf l = pepperLeaf(m, Lf * lerp(.72f, .22f, i / 4.f), .55f + .1f * i, r); leaf(g.at(nodeAt(c - e * (.004f * (4 - i) / 4.f), e, i * 137.5f + az, lerp(22, 74, i / 4.f))), l); } return; }
    vec3 u, w; onb(e, u, w); float ph = r.r(0, TAU); vec3 s = u * cosf(ph) + w * sinf(ph); int nb = depth == 0 ? 3 : 2;
    for (int i = 0; i < nb; i++) { float b = ph + i * TAU / nb; vec3 q = u * cosf(b) + w * sinf(b); pepperBranch(g, m, c, normalize(e + q * r.r(.55f, .85f)), len * r.r(.62f, .82f), rad * .66f, depth + 1, maxd, Lf, kind, ripe - .17f, fruits, r); }
    { Leaf l = pepperLeaf(m, Lf * r.r(.45f, 1.1f), .2f, r); leaf(g.at(leafAt(c, cross(s, e) + e * .4f, v3(0, 0, 1))), l); }                                              // a leaf and a flower or fruit sit in every fork
    vec3 o = normalize(v3(c.x, c.y, 0) + s * .02f + v3(.0005f, 0, 0)); bool flower = kind == 3 || depth >= maxd || (depth == maxd - 1 && r.p(kind == 0 ? .80f : .58f)); int nf = kind == 2 ? 3 : !flower && r.p(.55f) ? 2 : 1; for (int k = 0; k < nf; k++) {
        vec3 od = normalize(o + r.sph() * (.25f + .3f * k)); vec3 fd = flower ? normalize(od + v3(0, 0, .1f)) : (kind == 2 ? normalize(od * .5f + v3(0, 0, 1)) : normalize(od * .45f + v3(0, 0, -1))); vec3 en = c + od * (flower ? .014f : kind == 2 ? .022f : .034f + .012f * k) + v3(0, 0, flower ? .006f : (kind == 2 ? .014f : -.004f));
        static const float sz[] = {.046f, .066f, .036f, .04f, .058f, .029f}; float room = kind == 2 ? 1.f : clampf((en.z - .014f) / (sz[kind] * 1.12f), 0, 1); if (!flower && room < .42f) flower = true, fd = normalize(od + v3(0, 0, .1f));      // fruit hangs; where the medium is close it is still small and green
        hermite(g.mt(m.basilStem), c, (od + e) * .012f, en, fd * .018f, flower ? .0008f : .0014f, flower ? .0008f : .0019f, 7); Pen f = g.at(frame(en, fd, e) * Rz(r.r(0, 360))); if (flower) pepperFlower(f, m, .0105f, r); else { float rp = clampf(ripe + r.r(-.80f, .22f), 0, 1) * (room < .95f ? .35f : 1.f); pepperFruit(f, m, kind, sz[kind] * fminf2(room, lerp(.66f, 1.04f, rp) * r.r(.74f, 1.16f)), rp, r); fruits++; } }
}
void pepper(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(8800 + v * 61); struct Pp { float h, rad, Lf; int maxd; float ripe; } S[6] = {{.085f, .0044f, .080f, 3, 1.1f}, {.080f, .0040f, .070f, 3, 1.2f}, {.065f, .0036f, .058f, 3, 1.25f}, {.060f, .0030f, .066f, 2, 0}, {.090f, .0044f, .076f, 3, .75f}, {.075f, .0040f, .066f, 3, 1.15f}}; int fr = 0;
    pepperBranch(g, m, {0, 0, -.010f}, {.04f, .02f, 1}, S[v].h + .010f, S[v].rad, 0, S[v].maxd, S[v].Lf, v, S[v].ripe, fr, r);
}

// ------------------------------------------------------------------------------------------------ tomato
static void tomatoFruit(const Pen& g, const PM& m, float R, float ripe, Rng& r) {
    R *= r.r(.76f, 1.f);
    int mat = ripe > .85f ? m.tomRed : ripe > .66f ? m.tomRedB : ripe > .46f ? m.tomTurn : ripe > .26f ? m.tomBreak : m.tomGreen; float el = r.r(.72f, .92f), sd = r.r(0, 9), lob = r.r(.015f, .060f), ov = r.r(-.05f, .05f);
    g.mt(mat).patch(36, 20, [&](float u, float w) { float a = u * TAU, b = PI * w, s = sinf(b), z = -cosf(b); float dip = .17f * expf(-sqr(s / .30f)) * (z < 0 ? 1.f : -.15f) + (z > 0 ? .02f * expf(-sqr(s / .06f)) : 0); float q = 1 + lob * cosf(5 * a + sd) * (1 - .6f * z) * .6f + .055f * gnoise(v3(cosf(a) * 1.1f, sinf(a) * 1.1f, z * 1.1f + sd)); return v3(R * s * q * cosf(a) * (1 + ov), R * s * q * sinf(a) * (1 - ov), R * el * (z + dip + .83f)); }, {1, 1}, true);
    sepals(g.at(0, 0, .0006f), m.sepal, 5, R * r.r(.85f, 1.15f), .55f, ripe > .5f ? -8.f : 2.f, ripe > .5f ? -60.f : -22.f, .0014f, r); g.mt(m.sepal).at(0, 0, .0004f).ellipsoid({.0024f, .0024f, .0012f}, 10);
}
static void tomatoFlower(const Pen& g, const PM& m, float R, Rng& r) { petals5(g, m.petalY, R, -14, 5, r.u(), starPetal(), 1.f); sepals(g.at(Rz(36) * T(0, 0, -.0006f)), m.sepal, 5, R * .9f, .45f, -8, -14, R * .08f, r); g.mt(m.pollen).patch(20, 8, [&](float u, float w) { float a = u * TAU, q = R * .15f * (1 - powf(w, 2.2f) * .82f) * (1 + .10f * cosf(5 * a)); return v3(q * cosf(a), q * sinf(a), R * .62f * w); }, {1, 1}, true); }
static void truss(const Pen& g, const PM& m, vec3 a, vec3 out, int n, float R, float ripe, bool flowers, Rng& r) {
    Path p = wander(a, out + v3(0, 0, .35f), .034f + n * .0125f, 14, .025f, out * .4f + v3(0, 0, -1.f), .075f, r); stalkStem(g.mt(m.tomStem), spline(p, 2), .0021f, .0012f, 8, r.u(), .12f, [](float t) { return .45f * (1 - t); }); hairs(g.mt(m.ribPale), p, .0021f, .0012f, 110, .0022f, r.u());
    struct Fr { vec3 c, k, e, ed, o, s; float rr, rp; bool fl; }; std::vector<Fr> f(n);
    for (int i = 0; i < n; i++) {
        float t = lerp(.34f, 1.f, i / (n - 1.f)); vec3 d, c = pathAt(p, t, &d); vec3 s = normalize(cross(d, out + v3(0, .01f, 0))); vec3 o = normalize(s * (i & 1 ? 1.f : -1.f) + out * .55f + v3(0, 0, .30f) + r.sph() * .25f); if (i == n - 1) o = normalize(d + o * .3f);
        Fr& q = f[i]; q.c = c; q.o = o; q.s = s; q.fl = flowers || (ripe < .8f && i >= n - 2); q.rp = clampf(ripe - .115f * i + r.r(-.07f, .07f), 0, 1); q.rr = R * lerp(.62f, 1.05f, powf(q.rp, .5f)) * r.r(.86f, 1.10f);
        q.k = c + o * (q.fl ? .008f : .0095f); q.e = q.k + normalize(o * .8f + v3(0, 0, q.fl ? .1f : -.55f)) * (q.fl ? .008f : .0075f); q.ed = normalize(q.fl ? o + v3(0, 0, -.3f) : o * .75f + v3(0, 0, -1) + r.sph() * .12f);
    }
    // fruit push each other and the stalk aside until none intersect, the pedicels follow
    auto ctr = [&](const Fr& q) { return q.e + q.ed * (q.rr * (q.fl ? .3f : .74f)); };
    for (int it = 0; it < 60; it++) for (int i = 0; i < n; i++) { for (int j = 0; j < i; j++) { vec3 d = ctr(f[i]) - ctr(f[j]); float want = (f[i].fl ? .006f : f[i].rr) + (f[j].fl ? .006f : f[j].rr) + .0006f, l = length(d); if (l < want) { d = d * ((want - l) * .5f / fmaxf2(l, 1e-5f)); f[i].e += d; f[j].e -= d; } }
        for (int k = 0; k <= 8; k++) { vec3 d = ctr(f[i]) - pathAt(p, .2f + .1f * k); float want = f[i].rr + .0022f, l = length(d); if (!f[i].fl && l < want) f[i].e += d * ((want - l) / fmaxf2(l, 1e-5f)); } }
    for (auto& q : f) {
        q.k = lerp(q.k, (q.c + q.e) * .5f + q.o * .002f, .6f); vec3 kd = normalize(q.e - q.k);
        hermite(g.mt(m.basilStem), q.c, q.o * .008f, q.k, kd * .006f, .0011f, .0011f, 7, 5); g.mt(m.basilStem).at(frame(q.k, kd)).ellipsoid({.0017f, .0017f, .0014f}, 9); hermite(g.mt(m.basilStem), q.k, kd * .006f, q.e, q.ed * .006f, .0010f, .0013f, 7, 5);       // abscission knuckle half way
        Pen h = g.at(frame(q.e, q.ed, q.s) * Rz(r.r(0, 360))); if (q.fl) tomatoFlower(h, m, .0095f, r); else tomatoFruit(h, m, q.rr, q.rp, r);
    }
}
static void tomatoLeaf(const Pen& g, const PM& m, vec3 a, vec3 d, float len, float yng, bool old, Rng& r, float droop = 1.f) {   // odd-pinnate, lobed leaflets, tiny ones between the pairs
    // leaflet blades: cut deep towards the midrib low down, shallower towards the tip; no two margins alike. Small ones are nearly entire
    static const auto lobed = [](const std::vector<vec2>& c, const std::vector<vec2>& tips) { Outline q = outline(c); for (auto t : tips) { int b = 0; for (int i = 0; i < (int)q.q.size(); i++) if (length(q.q[i] - t) < length(q.q[b] - t)) b = i; q.veins.push_back(b / (q.q.size() - 1.f)); } return q; };
    static const Outline cut[3] = {
        // soft shallow lobes, mostly low down, then a long plain tip; the noise in Leaf::irr makes the two sides differ
        lobed({{.02f, 0}, {.09f, .008f}, {.20f, .030f}, {.305f, .075f}, {.362f, .130f}, {.360f, .195f}, {.295f, .240f}, {.190f, .256f}, {.128f, .285f}, {.146f, .335f}, {.236f, .372f}, {.292f, .425f}, {.284f, .485f}, {.215f, .518f}, {.142f, .536f}, {.112f, .572f}, {.140f, .622f}, {.186f, .662f}, {.178f, .708f}, {.120f, .738f}, {.082f, .800f}, {.072f, .865f}, {.034f, .945f}, {0, 1.f}}, {{.366f, .162f}, {.294f, .455f}, {.186f, .685f}}),
        lobed({{.02f, 0}, {.11f, .015f}, {.250f, .062f}, {.318f, .122f}, {.312f, .190f}, {.240f, .238f}, {.158f, .270f}, {.150f, .322f}, {.226f, .368f}, {.258f, .425f}, {.226f, .478f}, {.150f, .512f}, {.106f, .555f}, {.126f, .608f}, {.150f, .655f}, {.108f, .718f}, {.066f, .795f}, {.044f, .885f}, {.016f, .965f}, {0, 1.f}}, {{.320f, .155f}, {.258f, .428f}, {.150f, .650f}}),
        lobed({{.03f, 0}, {.14f, .035f}, {.238f, .140f}, {.258f, .260f}, {.222f, .360f}, {.205f, .455f}, {.172f, .570f}, {.122f, .700f}, {.066f, .845f}, {.022f, .955f}, {0, 1.f}}, {{.256f, .240f}, {.205f, .455f}})};
    vec3 up = normalize(v3(0, 0, 1) - d * .2f); vec3 hd = normalize(v3(d.x, d.y, 0) + v3(1e-4f, 0, 0)), sw = v3(-hd.y, hd.x, 0) * r.r(-.9f, .9f); Path p = wander(a, d, len, 16, yng > .5f ? .03f : .060f, hd * (yng > .5f ? .75f : r.r(.5f, 1.2f)) + sw * (yng > .5f ? .35f : 1.f) + v3(0, 0, yng > .5f ? -.35f - .5f * r.f() : -1.5f * droop * r.r(.25f, 1.6f)), yng > .5f ? .075f : r.r(.055f, .125f), r); int sm = old ? m.tomYel : m.basilStem; stalkStem(g.mt(m.tomStem), p, lerp(.0021f, .0012f, yng), .0007f, 7, r.u(), .14f, [yng](float t) { return .55f * (1 - t) * (1 - yng); }); hairs(g.mt(m.ribPale), p, .0020f, .0008f, 80, .0021f, r.u());
    const int lm = old ? m.tomYel : yng > .24f + r.r(-.08f, .10f) ? m.tomNew : m.tomLf;
    auto lf = [&](vec3 c, vec3 dd, float L, float pet, int lod) { Leaf l; l.o = &cut[lod || L < .020f ? 2 : L > .030f && r.p(.55f) ? 0 : 1]; L = fminf2(L, .056f); l.L = L; l.shade = yng > .6f ? 0 : clampf(.62f * (1 - 2.6f * yng) * r.r(.4f, 1.2f), 0, .7f); l.roll = r.p(.7f) ? -r.r(.05f, .13f) : r.r(.02f, .08f); l.W = r.r(.80f, 1.12f); l.seed = r.u(); l.mat = lm; l.ribMat = m.ribGreen; l.pet = pet; l.rp = .0009f; l.r0 = .0008f; l.r1 = .0002f; l.ribN = 5; l.fill = lod ? 2 : L > .034f ? 6 : L > .020f ? 5 : 2; l.nw = lod || L < .022f ? 2 : L > .040f ? 4 : 3; l.ribN = 4; l.vw = .008f; l.tooth = .010f; l.toothFwd = .3f; l.round = 1; l.irr = .30f; l.rA = .044f; l.rN = 3.2f; l.lift = .55f; l.gap = .02f; l.arc = .10f; l.puff = .046f; l.groove = .003f; l.und = .080f; l.undN = 2.5f; l.keel = r.r(2, 34); l.arch0 = r.r(-52, 16); l.arch1 = r.r(-104, -20); l.b1 = r.r(-44, 8); l.b2 = r.r(-104, -14); l.sway = r.r(-20, 20); l.twist = r.r(-42, 42); if (yng > .6f) { l.keel = 40; l.b2 = 20; l.arch1 = 10; } if (old) l.dry = .85f; else if (r.p(.12f)) l.dry = .35f; leaf(g.at(leafAt(c, dd, up + r.sph() * .40f)), l); };
    int np = len > .13f ? 4 : len > .07f ? 3 : 2; for (int k = 0; k < np; k++) { float t = lerp(yng > .6f ? .16f : .27f, .82f, k / (np - 1.f)) + r.r(-.025f, .025f); vec3 e, c = pathAt(p, t, &e), s = normalize(cross(e, up)); for (int q = -1; q <= 1; q += 2) { lf(c + e * (q * .002f), normalize(e * r.r(.15f, .70f) + s * (float)q - v3(0, 0, yng > .6f ? 0.f : r.r(0, .7f))), len * (yng > .6f ? .44f : .305f) * (k == 0 ? .66f : k == np - 1 ? .78f : 1.f) * r.r(.62f, 1.25f), len * .085f, 0); if (k + 1 < np && len > .07f) { vec3 e2, c2 = pathAt(p, t + r.r(.06f, .12f), &e2); lf(c2, normalize(e2 * .4f + s * (float)q), len * r.r(.06f, .13f), len * .016f, 1); } } }
    vec3 e, c = pathAt(p, 1, &e); lf(c, e, len * (yng > .6f ? .54f : .46f), len * .03f, 0);
}
static void stakeClip(const Pen& g, const PM& m, vec3 stemC, vec3 stakeC, float rs, float rk) {   // spring clip: two C-loops joined by a finger tab
    Pen p = g.mt(M_PLASTIC_WHITE); vec3 d = stakeC - stemC; d.z = 0; float a = atan2f(d.y, d.x) / DEG, D = length(d); Pen q = p.at(T(stemC) * Rz(a)); q.latheP(prof({{rs + .0006f, -.004f}, {rs + .0020f, -.004f}, {rs + .0020f, .004f}, {rs + .0006f, .004f}, {rs + .0006f, -.004f}}, .0003f, false), 28, 28, 352); q.at(D, 0, 0).latheP(prof({{rk + .0001f, -.004f}, {rk + .0016f, -.004f}, {rk + .0016f, .004f}, {rk + .0001f, .004f}, {rk + .0001f, -.004f}}, .0003f, false), 24, 200, 520);
    float x0 = rs + .0012f, x1 = D - rk - .0006f; q.at((x0 + x1) * .5f, 0, 0).box(fmaxf2(.001f, x1 - x0) + .001f, .0018f, .008f, .0004f); for (int s = -1; s <= 1; s += 2) q.at(T(x0 + .001f, s * .0050f, 0) * Rz(s * 24.f)).box(.0012f, .0085f, .008f, .0004f);
}
void tomato(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(9900 + v * 83); struct To { float h; int leaves, trusses, nf; float R, ripe; } S[6] = {{.38f, 12, 3, 8, .0125f, 1.15f}, {.35f, 12, 3, 7, .0140f, .85f}, {.40f, 14, 3, 9, .0110f, 1.3f}, {.22f, 9, 1, 6, .0105f, .30f}, {.36f, 13, 3, 7, .0130f, 1.05f}, {.39f, 13, 3, 8, .0120f, 1.25f}}; auto& s = S[v];
    Path p = wander({0, 0, -.012f}, {.03f, 0, 1}, s.h + .012f, 26, .035f, {0, 0, 1}, .10f, r); { float na = r.r(0, TAU), am = s.h * r.r(.11f, .17f); vec3 hd = {cosf(na), sinf(na), 0}; for (int i = 18; i <= 26; i++) { float q = (i - 18) / 8.f; p[i] = p[i] + hd * (am * q * q) - v3(0, 0, am * .62f * q * q * q); } }      // the growing tip nods
    std::vector<float> nd; for (int i = 0; i < s.leaves; i++) nd.push_back(lerp(.10f, .985f, 1 - powf(1 - i / (s.leaves - 1.f), 1.32f)));
    { const uint32_t ss = r.u(); stalkStem(g.mt(m.tomStem), spline(p, 2), .0043f, .0012f, 12, ss, .16f, [ss](float t) { return .72f * (1 - .75f * t) + .55f * gnoise(v2(t * 7.f, (ss % 97) * 1.f)); }, nd, .42f); hairs(g.mt(m.ribPale), p, .0043f, .0014f, 900, .0030f, r.u()); }
    float az = r.r(0, 360); int tr = 0; for (int i = 0; i < s.leaves; i++) { float f = i / (s.leaves - 1.f); vec3 d, c = pathAt(p, nd[i], &d); az += 137.5f + r.r(-12, 12); vec3 o = {cosf(az * DEG), sinf(az * DEG), 0}; float len = s.h * r.r(.44f, .56f) * (f > .45f ? lerp(1.f, .34f, powf((f - .45f) / .55f, .9f)) : lerp(.82f, 1.f, fminf2(1, f * 3))) * r.r(.9f, 1.08f); if (v == 3) len *= 1.3f; tomatoLeaf(g, m, c + o * .002f, normalize(o + d * (lerp(.55f, 1.15f, f) + 1.5f * smoothstep(.55f, 1.f, f) + r.r(-.25f, .40f))), len, f > .92f ? .8f : f * .4f, i == 0 && (v == 1 || v == 5), r, r.r(.5f, 1.35f));
        if (i > 0 && i < s.leaves - 3 && r.p(.22f)) { vec3 sd = normalize(o * .7f + d); Path sp = wander(c + o * .003f, sd, s.h * r.r(.07f, .13f), 6, .05f, d, .10f, r); stem(g.mt(m.basilStem), sp, .0014f, .0010f, 7); vec3 e, q = pathAt(sp, 1, &e); for (int z = 0; z < 3; z++) { float b = az * DEG + z * 2.3f; tomatoLeaf(g, m, q - e * (.004f * z), normalize(v3(cosf(b), sinf(b), 0) * .8f + e), s.h * (z ? .16f : .23f) * r.r(.8f, 1.2f), .7f, false, r); } }       // side shoot in the axil
        if (tr < s.trusses && i >= 1 && (i % 3 == 1 || v == 3)) { float t = nd[i] + .035f; vec3 q = pathAt(p, t); float b = (az + 180 + r.r(-30, 30)) * DEG; truss(g, m, q, {cosf(b), sinf(b), 0}, s.nf - tr, s.R, s.ripe - .42f * tr, tr == 2 && v != 2, r); tr++; } }
    { vec3 d, c = pathAt(p, 1, &d); for (int i = 0; i < 7; i++) { float b = (az + 137.5f * i) * DEG, q = i / 6.f; tomatoLeaf(g, m, pathAt(p, 1 - .16f * (1 - q)), normalize(v3(cosf(b), sinf(b), 0) * lerp(1.5f, .6f, q) * r.r(.7f, 1.3f) + d * .70f + r.sph() * .25f), lerp(.090f, .024f, q) * r.r(.85f, 1.2f), .78f, false, r, .8f); } }      // crowded growing tip: young folded leaves of decreasing size over the last centimetre
    if (v != 3) {                                                                                       // fibreglass stake, spring clips and a twine sling
        vec3 k0 = {-.0165f, .006f, 0}; float H = s.h * .93f, rk = .0024f; g.mt(M_PLASTIC_GREY).at(T(k0 + v3(0, 0, (H - .035f) * .5f))).cyl(rk, H + .035f, .0006f, 14); g.mt(M_PLASTIC_BLACK).at(T(k0 + v3(0, 0, H))).capsule(rk * 1.55f, .013f, 14);
        for (int i = 0; i < 3; i++) { float t = .20f + .27f * i; vec3 c = pathAt(p, t); vec3 st = {k0.x, k0.y, c.z}; if (length(st - c) < .030f) stakeClip(g, m, c, st, lerp(.0042f, .0024f, t), rk); else { Path q; vec3 dd = normalize(st - c); vec3 sd = {-dd.y, dd.x, 0}; for (int j = 0; j <= 40; j++) { float a = j / 40.f * TAU; q.push_back(lerp(c, st, .5f - .5f * cosf(a)) + sd * (sinf(a) * .0052f) + dd * (-cosf(a) * .0042f) + v3(0, 0, .0010f * sinf(a * .5f))); } g.mt(m.twine).tube(q, .0007f, 6); } }
        for (int j = 0; j < 4; j++) g.mt(m.twine).at(T(k0 + v3(0, 0, H * .97f - .0065f - j * .0014f))).torus(rk + .0006f, .0007f, 18, 6);
        vec3 c = pathAt(p, .84f); Path q; vec3 top = k0 + v3(0, 0, H * .97f - .009f); for (int j = 0; j <= 10; j++) { float t = j / 10.f; q.push_back(lerp(top + normalize(c - top) * .003f, c, t) - v3(0, 0, .004f * sinf(PI * t))); } g.mt(m.twine).tube(q, .0007f, 6); vec3 dd; pathAt(p, .84f, &dd); g.mt(m.twine).at(frame(c, dd)).torus(.0030f, .0007f, 18, 6);
    }
}
}
