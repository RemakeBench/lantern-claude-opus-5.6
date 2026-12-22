// DOCK A: androgynous docking port. Modelled in a frame with +Z outward (towards the tug), +Y up, +X to the pilot's right.
#include "modules.h"
namespace mir {
void bend(const Pen& g, Mesh flat, float maxd, const std::function<vec3(vec3)>& map, int split = 0);
std::function<vec3(vec3)> onCyl(float R, float a0, float z0);
std::function<vec3(vec3)> alongCyl(float R, float a0, float z0, float sx);
void scrape(const Pen& g, float len, float w, int primer, int metal, uint32_t seed);
int satin(Scene& sc, int src, vec3 c, float rough, float noise = 3.f, float grime = .10f, float scratch = .35f); void remat(Mesh& m, int from, int to, size_t t0 = 0); void turned(const Pen& g, float r0, float z0, float r1, float z1, float side, const int* tone, int nt, uint32_t sd); void nick(const Pen& g, float L, float w, int mat); void blob(const Pen& g, float r, float stretch, int mat, uint32_t sd); void deposit(const Pen& g, float r0, float r1, int na, int nr, const int* ramp, int n, uint32_t sd, const std::function<vec2(float a, float r)>& f);
void ringRub(const Pen& g, float r0, float r1, int n, int bright, int dark, uint32_t seed);
void floodlight(const Pen& g, float r, float tiltDeg, int lens, int body, bool withLens = true);
void captureRing(const Pen& g, float petalA0, bool sensors);
void attenuator(const Pen& g, float len);
void attenuatorSet(Scene& sc, const Xf& root, int mesh, float a0, float ringR, float ringZ, float baseR, float baseZ, vec3* baseOut = nullptr);
int latchMesh(Scene& sc, float open, int variant);
}
using namespace mir;
static const PlacardStyle WP = {M_PLASTIC_WHITE, M_INK_BLACK};      // small plates must read from the pilot's seat: black on white
static const float RI = .565f, RO = .655f;               // soft capture ring
static const float HI = .80f, HO = .96f, HZ = -.12f;      // hard structural ring
static const float DZ = -.24f, DO = 1.18f;                // latch deck
static const float CR = 1.465f, CZ = -.3975f, CB = 29.67f, CH = .2475f;   // cone bay centre, slope, half slant length
static const float KI = 1.70f, KO = 1.92f, KZ = -.53f;    // outer collar
static const Xf D2X = xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, 0});    // dock frame -> local (+X outward)
static const Xf SIDE = xf_cols({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {0, 0, 0});   // plate XY -> XZ plane
static Poly fillet_(const Poly& p, float r) { Path q; for (auto& v : p) q.push_back({v.x, v.y, 0}); Poly o; for (auto& v : fillet(q, r, 6, true)) o.push_back({v.x, v.y}); return o; }
static Pen up(const Pen& g, float a, float r, float z) { return g.at(Rz(a - 90) * T(0, r, z)); }    // +Y radial outward, +X clockwise
static Pen rad(const Pen& g, float a, float r, float z) { return g.at(Rz(a) * T(r, 0, z)); }         // +X radial outward

namespace {
struct DM { int hook, rubber, foilG, foilS, dimC, dimA, primer, bare, yellow, stripe, white, blackPaint, glassDark, orange; };
DM dockMats(Scene& sc) {
    DM d; Mat m = sc.mats[M_ORANGE_EXT]; m.color = {.88f, .24f, .028f}; m.noise = 1.3f; m.wear = .62f; m.streak = .3f; m.grime = .75f; m.rough = .52f; m.bump = .00011f; m.bumpScale = 330.f; d.hook = sc.mat(m); m = sc.mats[M_INK_BLACK]; m.color = {.045f, .045f, .048f}; m.wear = .3f; m.rough = .7f; d.rubber = sc.mat(m); m = sc.mats[M_MLI_GOLD]; m.noise = .75f; d.foilG = sc.mat(m); m = sc.mats[M_MLI_SILVER]; m.noise = .75f; m.grime = .35f; d.foilS = sc.mat(m); m = sc.mats[M_LAMP_COLD]; m.emit = m.emit * .38f; d.dimC = sc.mat(m); m = sc.mats[M_LAMP_AMBER]; m.emit = m.emit * .38f; d.dimA = sc.mat(m); m = sc.mats[M_INK_GREY]; m.color = {.30f, .25f, .20f}; m.wear = .25f; d.primer = sc.mat(m);
    m.color = {.80f, .79f, .76f}; m.metallic = .9f; m.rough = .20f; m.wear = .1f; d.bare = sc.mat(m);
    m = sc.mats[M_HAZARD_EXT]; m.pattern = PT_NONE; m.wear = .85f; m.noise = .8f; m.streak = .5f; d.yellow = sc.mat(m);
    m = sc.mats[M_INK_BLACK]; m.wear = .62f; m.color = {.03f, .03f, .032f}; d.stripe = sc.mat(m);
    m = sc.mats[M_WHITE_EXT]; m.noise = .5f; m.wear = .42f; d.white = sc.mat(m);
    m = sc.mats[M_DARK_EXT]; m.noise = .8f; m.wear = .55f; d.blackPaint = sc.mat(m);
    m = sc.mats[M_PLASTIC_BLACK]; m.color = {.006f, .007f, .008f}; m.rough = .25f; d.glassDark = sc.mat(m);
    m = sc.mats[M_ORANGE_EXT]; m.noise = .6f; d.orange = sc.mat(m);
    return d;
}
}

static void calmMetal(Scene& sc, Mesh& m) { remat(m, M_ALU, satin(sc, M_ALU, {.70f, .70f, .69f}, .36f, 3.f, .15f)); remat(m, M_TITANIUM, satin(sc, M_TITANIUM, sc.mats[M_TITANIUM].color, .42f, 3.f, .18f)); remat(m, M_ALU_DARK, satin(sc, M_ALU_DARK, sc.mats[M_ALU_DARK].color, sc.mats[M_ALU_DARK].rough, 2.5f, .30f)); }     // machined parts without the broad smoky blotches

namespace mir {
// ------------------------------------------------------------------ soft capture ring with guide petals; shared with the tug (androgynous)
static void petal(const Pen& g, float a) {   // g: ring frame; petal rises from the ring's front face and leans inwards
    auto map = [=](vec3 p) { float y = p.y, lean = 38 * DEG, r0 = RI + .030f; float t = saturate(y / .05f), bendA = lean * smoothstep(0.f, 1.f, t); float r = r0 - (y > .025f ? (y - .025f) * sinf(bendA) : 0) + p.z * cosf(bendA), z = -.004f + (y < .025f ? y : .025f + (y - .025f) * cosf(bendA)) + p.z * sinf(bendA); float th = a * DEG + p.x / r0; return v3(r * cosf(th), r * sinf(th), z); };
    Mesh f; Pen q{&f, {}, M_ALU}; float w = .20f, tw = .085f, h = .205f;
    Poly o = {{-w, 0}, {w, 0}, {w, .035f}, {w * .93f, .055f}, {tw + .02f, h - .012f}, {tw, h}, {-tw, h}, {-tw - .02f, h - .012f}, {-w * .93f, .055f}, {-w, .035f}};
    std::vector<Poly> ho = {movePoly(slot(.085f, .036f, 6), {0, .135f}), movePoly(slot(.05f, .030f, 6), {-.092f, .092f}, 52), movePoly(slot(.05f, .030f, 6), {.092f, .092f}, -52)};
    q.at(0, 0, 0).plate(o, .014f, .0028f, ho);
    // outer stiffener and wear strip along the leading edges, with countersunk screws
    q.mt(M_STEEL).at(0, .194f, .0095f).plate(rrect(.15f, .016f, .005f), .005f, .0015f); for (int i = -1; i <= 1; i++) screwPan(q.at(i * .055f, .194f, .012f), .005f);
    for (int s = -1; s <= 1; s += 2) { q.mt(M_ALU).at(s * .045f, .075f, .0095f).box(.010f, .10f, .009f, .003f); }
    q.mt(M_ALU_DARK).at(0, .021f, .012f).plate(rrect(.37f, .034f, .006f), .010f, .002f); for (int i = 0; i < 7; i++) screwSocket(q.at(-.159f + .053f * i, .021f, .017f), .007f);
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) { Pen k = q.at(T(-.105f + .07f * i, .105f + .02f * (i & 1), s * .0072f) * (s > 0 ? Xf{} : Ry(180))); scrape(k.at(Rz(90 + 9.f * (i - 1.5f))), .10f, .011f, M_INK_GREY, i & 1 ? M_INK_GREY : M_ALU, 60 + i + 10 * s + (int)a); }
    bend(g, f, .02f, map, true);
}
void captureRing(const Pen& g, float a0, bool sensors) {
    Pen r = g.mt(M_ALU); float m = (RI + RO) * .5f;
    r.latheP(prof({{RI + .012f, -.062f}, {RO - .012f, -.062f}, {RO, -.050f}, {RO, -.008f}, {RO - .010f, 0}, {m + .014f, 0}, {m + .012f, -.005f}, {m - .012f, -.005f}, {m - .014f, 0}, {RI + .010f, 0}, {RI, -.010f}, {RI, -.050f}}, .003f, true, 28, 3), 180);
    for (int k = 0; k < 3; k++) petal(g, a0 + 120 * k);
    for (int k = 0; k < 3; k++) {   // between the petals: strikers, contact switches, capture magnets
        float a = a0 + 60 + 120 * k;
        for (int s = -1; s <= 1; s += 2) { Pen q = rad(g, a + s * 17, m, 0); q.mt(M_STEEL).at(0, 0, .002f).plate(rrect(.052f, .115f, .008f), .005f, .0014f); for (int j = -1; j <= 1; j += 2) screwPan(q.at(0, j * .045f, .0045f), .006f); q.mt(M_ALU_DARK).at(0, 0, .0052f).box(.022f, .052f, .003f, .001f); }
        if (sensors) {   // sprung contact plunger with rubber boot and its cable
            Pen q = rad(g, a, m, 0); q.mt(M_ALU_DARK).at(0, 0, .004f).plate(rrect(.060f, .070f, .010f), .008f, .002f); for (int i = 0; i < 4; i++) screwSocket(q.at((i & 1 ? 1 : -1) * .022f, (i & 2 ? 1 : -1) * .027f, .008f), .004f);
            q.mt(M_RUBBER_BLACK).lathe({{.017f, .008f}, {.018f, .012f}, {.013f, .015f}, {.016f, .018f}, {.011f, .021f}, {.0135f, .024f}, {.009f, .027f}, {.007f, .028f}}, .0008f, 24); q.mt(M_STEEL).lathe({{.0065f, .026f}, {.0065f, .040f}, {.0045f, .044f}, {0, .045f}}, .0008f, 18);
        }
        for (int s = -1; s <= 1; s += 2) for (int j = 0; j < 2; j++) boltHex(rad(g, a + s * (6.8f + j * 3.3f), m + (j ? .022f : -.022f), 0), .007f);
    }
    for (int i = 0; i < 36; i++) { float a = i * 10 + 5; Pen q = g.at(Rz(a) * T(RO, 0, -.029f) * Ry(90)); if (i % 3) screwSocket(q.at(0, 0, -.002f), .006f); else q.mt(M_ALU_DARK).at(0, 0, .001f).plate(rrect(.03f, .055f, .005f), .005f, .0015f); }
}
// ------------------------------------------------------------------ strut: ball joint at z=0 (base) to ball joint at z=len (ring)
void attenuator(const Pen& g, float L) {
    for (int e = 0; e < 2; e++) { Pen q = e ? g.at(T(0, 0, L) * Rx(180)) : g; q.mt(M_STEEL).sphere(.0165f, 24); q.mt(M_TITANIUM).at(0, 0, 0).at(Ry(90)).ring(.0235f, .0155f, .016f, .002f, 28); q.mt(M_TITANIUM).at(0, 0, .034f).cone(.011f, .016f, .028f, .002f, 20); q.mt(M_STEEL_DARK).at(0, 0, .050f).plate(ngon(.0185f, 6), .012f, .0015f); }
    float b0 = .058f, b1 = L * .60f; Pen b = g.mt(M_ALU_DARK);
    b.lathe({{.014f, b0}, {.026f, b0}, {.026f, b0 + .022f}, {.0235f, b0 + .026f}, {.0235f, b1 - .030f}, {.0275f, b1 - .026f}, {.0275f, b1}, {.0145f, b1}}, .0018f, 32);
    g.mt(M_ANOD_BLUE).at(0, 0, b0 + .055f).ring(.0252f, .0228f, .014f, .001f, 32); g.mt(M_INK_WHITE).at(Rz(90) * T(.0236f, 0, (b0 + b1) * .5f) * Ry(90) * Rz(90)).at(0, 0, .0004f).face(rrect(.05f, .012f, .002f));
    for (int i = 0; i < 5; i++) b.at(0, 0, b0 + .085f + i * .014f).ring(.0262f, .0228f, .005f, .0012f, 32);   // heat-shedding rings on the magnetic damper
    g.mt(M_STEEL).at(0, 0, (b1 + L - .05f) * .5f).cyl(.0115f, L - .05f - b1, .001f, 24);
    springCoil(g.at(0, 0, b1 + .001f), .0205f, .0030f, L - b1 - .078f, 6.5f, M_STEEL_DARK); g.mt(M_TITANIUM).at(0, 0, L - .071f).ring(.0265f, .0105f, .010f, .002f, 28);
    connector(g.at(T(.0235f, 0, b0 + .045f) * Ry(90)), .0075f, M_ALU, M_RUBBER_BLACK, true); // load-cell plug
}
void attenuatorSet(Scene& sc, const Xf& root, int mesh, float a0, float rr, float rz, float br, float bz, vec3* baseOut) {
    for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) {
        float ar = a0 + 120 * k + s * 7, ab = a0 + 120 * k + s * 52; vec3 p1 = {rr * cosf(ar * DEG), rr * sinf(ar * DEG), rz}, p0 = {br * cosf(ab * DEG), br * sinf(ab * DEG), bz};
        sc.add(mesh, root * frame(p0, p1 - p0, {0, 0, 1}), 3.1f * k + s); if (baseOut) baseOut[k * 2 + (s > 0)] = p0;
    }
}
}  // namespace mir
static float strutLen(float rr, float rz, float br, float bz) { float d = 45 * DEG; return length(v3(rr - br * cosf(d), br * sinf(d), rz - bz)); }
static void clevis(const Pen& g, float s) {   // two-ear lug on a bolted foot, pin along X at height s
    Pen q = g.mt(M_TITANIUM); q.at(0, 0, s * .12f).plate(rrect(s * 2.6f, s * 1.7f, s * .3f), s * .24f, s * .06f); for (int i = 0; i < 4; i++) boltHex(g.at((i & 1 ? 1 : -1) * s * 1.05f, (i & 2 ? 1 : -1) * s * .58f, s * .24f), s * .16f);
    Poly e = {{-s * .62f, s * .2f}, {s * .62f, s * .2f}, {s * .42f, s * 1.0f}, {s * .30f, s * 1.30f}, {0, s * 1.42f}, {-s * .30f, s * 1.30f}, {-s * .42f, s * 1.0f}};
    for (int k = -1; k <= 1; k += 2) q.at(T(k * s * .52f, 0, 0) * xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, 0})).plate(e, s * .26f, s * .05f); g.mt(M_STEEL).at(T(0, 0, s) * Ry(90)).cyl(s * .22f, s * 1.7f, s * .04f, 18);
}

// ------------------------------------------------------------------ structural latch. Latch frame: origin on the deck at the hard ring's edge, +X radial out, +Z out.
// Moving parts are their own instances so the film can shut them (poseDock): "dock_hook_k" turns about the pivot pin = latch-frame +Y through PV;
// close = 0 swings it LATCH_OPEN degrees clear of the ring (positive rotation about +Y, tip away from the axis), close = 1 is LATCH_SHUT degrees, the nose bearing on the lip of the tug's ring (tug_ext.cpp, probeRing).
// "dock_link_k" and "dock_crank_k" follow as the four-bar linkage hook tail - link - crank - gearbox shaft.
static const vec3 PV = {.062f, 0, .078f}, AXC = {.176f, 0, .052f}, TAIL = {.050f, 0, -.030f}; static const float LATCH_SHUT = 7.4f;      // shut angle with a 30 mm lip of the visiting ring between the nose and the seals
static const float LATCH_OPEN = 76.f, CRANK_L = .049f, LINK_L = .089f;
static int latchBase(Scene& sc, bool cover) {
    int id = sc.mesh("dock_latch"); Pen g = sc.pen(id), t = g.mt(M_TITANIUM); const vec3 pv = PV, ax = AXC;
    t.at(.098f, 0, .006f).plate(rrect(.190f, .164f, .014f), .012f, .0025f); for (int i = 0; i < 4; i++) boltHex(g.at(.020f + (i & 1) * .155f, (i & 2 ? 1 : -1) * .060f, .012f), .010f);
    Poly ck; for (auto v : spline({{.010f, .010f, 0}, {.012f, .030f, 0}, {.024f, .062f, 0}, {.036f, .094f, 0}, {.050f, .106f, 0}, {.074f, .106f, 0}, {.088f, .095f, 0}, {.100f, .066f, 0}, {.118f, .046f, 0}, {.150f, .034f, 0}, {.150f, .010f, 0}}, 5)) ck.push_back({v.x, v.y});
    for (int k = -1; k <= 1; k += 2) { t.at(T(0, k * .0485f, 0) * SIDE).plate(ck, .011f, .0022f, {movePoly(circle(.011f, 22), {.100f, .032f}), movePoly(circle(.008f, 18), {.044f, .036f})}); t.at(T(pv.x, k * .0575f, pv.z) * Rx(90)).ring(.021f, .0125f, .008f, .0015f, 30); }
    g.mt(M_STEEL).at(T(pv) * Rx(90)).cyl(.0122f, .140f, .002f, 24); for (int k = -1; k <= 1; k += 2) g.mt(M_STEEL_DARK).at(T(pv.x, k * .0645f, pv.z) * Rx(90)).plate(ngon(.0165f, 6), .007f, .001f);
    g.mt(M_STEEL).at(T(ax) * Rx(90)).cyl(.0105f, .120f, .001f, 18);
    for (int k = -1; k <= 1; k += 2) { Pen b = g.at(ax.x + .004f, k * .066f, .040f); if (k < 0 || cover) { b.mt(M_ALU_DARK).box(.062f, .034f, .072f, .006f, 2); for (int i = 0; i < 4; i++) screwSocket(b.at(T((i & 1 ? 1 : -1) * .022f, k * .017f, (i & 2 ? 1 : -1) * .026f) * Rx(k > 0 ? -90 : 90)), .0045f); }
        if (k < 0 || cover) { Pen o = b.at(T(0, k * .017f, 0) * Rx(k > 0 ? -90 : 90)); for (int i = 0; i < 4; i++) o.mt(M_ALU_DARK).at(-.0105f + .0070f * i, 0, .0012f).box(.0026f, .044f, .0060f, .0009f); for (int s = -1; s <= 1; s += 2) { o.mt(M_ALU_DARK).at(s * .0235f, 0, .0006f).box(.0050f, .030f, .0040f, .0012f); Pen e = b.at(T(s * .0310f, 0, 0) * Ry(90.f * s)); for (int i = 0; i < 3; i++) e.mt(M_ALU_DARK).at(0, -.009f + .009f * i, .0008f).box(.052f, .0024f, .0044f, .0008f); } b.mt(M_GASKET).at(0, k * .0035f, 0).box(.0632f, .0014f, .0732f, .0005f);     /* cast ribs, bosses and the joint of the two halves */
            if (k > 0) { b.mt(M_ALU).at(0, 0, .0365f).plate(rrect(.034f, .020f, .0020f), .0012f, .0003f); b.mt(M_INK_BLACK).at(T(0, .0030f, .0372f) * Rz(90)).at(-.0030f, 0, 0).text("GB 88:1", .0052f, 0, .17f); b.mt(M_BRASS).at(.022f, -.010f, .036f).lathe({{.0045f, 0}, {.0045f, .0030f}, {.0030f, .0040f}, {.0030f, .0070f}, {0, .0074f}}, .0004f, 16); } }
        else { b.mt(M_ALU_DARK).at(0, -.010f, 0).box(.062f, .012f, .072f, .003f); b.mt(M_BRASS).at(Rx(90)).plate([] { Poly p; for (int i = 0; i < 96; i++) { float a = TAU * i / 96, r = (i / 2) & 1 ? .0265f : .0235f; p.push_back(v2(cosf(a), sinf(a)) * r); } return p; }(), .010f, .001f); } }
    g.mt(M_ALU).at(T(ax.x + .004f, .122f, .044f) * Rx(-90)).lathe({{0, -.040f}, {.0225f, -.040f}, {.0225f, .006f}, {.0205f, .010f}, {.0205f, .030f}, {.012f, .036f}, {0, .036f}}, .0018f, 28); for (int i = 0; i < 4; i++) g.mt(M_ALU_DARK).at(T(ax.x + .004f, .095f + .010f * i, .044f) * Rx(-90)).ring(.0242f, .0222f, .004f, .001f, 28);
    g.mt(M_PLASTIC_WHITE).at(T(ax.x + .004f, .1215f, .044f) * Rx(-90)).latheP(prof({{.0229f, -.0330f}, {.0229f, -.0150f}}, 0, false), 32); g.mt(M_INK_BLACK).at(T(ax.x + .004f, .0975f, .0672f)).at(Rz(90)).text("28 V", .0060f, 0, .17f); connector(g.at(T(ax.x + .004f, .154f, .044f) * Rx(-90)), .0085f, M_ALU, M_RUBBER_BLACK, true);
    g.mt(M_YELLOW_RAIL).at(ax.x + .004f, -.066f, .0775f).ring(.0155f, .0085f, .005f, .001f, 24); g.mt(M_STEEL).at(ax.x + .004f, -.066f, .081f).plate(ngon(.0085f, 6, 14), .012f, .001f);
    for (int k = -1; k <= 1; k += 2) springCoil(g.at(T(pv.x, k * .0420f - .0035f, pv.z) * Rx(-90)), .0165f, .0014f, .0070f, 2.2f, M_STEEL_DARK); g.mt(M_STEEL).at(T(.030f, 0, .0135f)).box(.030f, .040f, .003f, .001f);
    { Mat gm = sc.mats[M_INK_BLACK]; gm.color = {.045f, .032f, .021f}; gm.wear = .35f; gm.noise = 4.f; gm.rough = .28f; int gr = sc.mat(gm); for (int k = -1; k <= 1; k += 2) { Pen q = g.at(T(pv.x, k * .0546f, pv.z) * Rx(k > 0 ? -90 : 90)); blob(q.at(T(.004f, k * .012f, 0)), .0225f, 1.1f, gr, 9 + k); } }     // grease thrown out of the pivot, runs on the cheek plates, drops on the foot
    calmMetal(sc, *g.m); return id;
}
static int hookMesh(Scene& sc, int mat, int bare) {   // forged hook, 60 mm wide: painted arm, bare machined nose; origin = pivot, closed attitude
    (void)bare; int id = sc.mesh("dock_hook"); Pen g = sc.pen(id, mat); const float W = .060f;
    static const vec2 C[] = {{-.183f, .0530f}, {-.158f, .0530f}, {-.130f, .0530f}, {-.100f, .0530f}, {-.074f, .0520f}, {-.056f, .0450f}, {-.045f, .0290f}, {-.039f, .0060f}, {-.031f, -.0170f}, {-.012f, -.0340f}, {.016f, -.0430f}, {.046f, -.0480f}, {.066f, -.0400f}, {.067f, -.0230f}, {.050f, -.0110f}, {.036f, .0050f}, {.0310f, .0280f}, {.0240f, .0540f}, {.0060f, .0800f}, {-.0240f, .0990f}, {-.0620f, .1090f}, {-.1040f, .1110f}, {-.1450f, .1060f}, {-.1750f, .0930f}, {-.1920f, .0780f}, {-.1950f, .0640f}};
    Path c; for (auto& v : C) c.push_back({v.x, v.y, 0}); Poly o; for (auto& v : spline(c, 7, true)) o.push_back({v.x, v.y}); Poly sl; for (auto& v : spline(Path{{-.128f, .083f, 0}, {-.092f, .088f, 0}, {-.054f, .085f, 0}, {-.024f, .069f, 0}, {-.015f, .054f, 0}, {-.026f, .052f, 0}, {-.054f, .066f, 0}, {-.092f, .071f, 0}, {-.122f, .071f, 0}, {-.133f, .076f, 0}}, 5, true)) sl.push_back({v.x, v.y});
    Pen b = g; b.edgeW = .006f; b.at(SIDE).plate(o, W, .0065f, {circle(.0128f, 30), movePoly(circle(.0062f, 18), {TAIL.x, TAIL.z}), sl});
    { Poly n; for (auto& v : o) if (v.x < -.1500f) n.push_back(v); g.mt(M_STEEL).at(SIDE).plate(offsetPoly(n, .0016f), W + .0036f, .0060f); g.mt(M_INK_WHITE).at(0, 0, 0); }     // hardened nose cap, polished by use
    for (int k = -1; k <= 1; k += 2) { g.mt(M_STEEL).at(T(0, k * (W * .5f + .0010f), 0) * Rx(90)).ring(.0225f, .0126f, .006f, .0016f, 40); g.mt(M_STEEL).at(T(TAIL.x, k * (W * .5f + .0002f), TAIL.z) * Rx(90)).ring(.0135f, .0062f, .004f, .001f, 30);
        Pen f = g.at(T(-.1405f, k * (W * .5f + .0018f), .0800f) * Rx(k > 0 ? -90 : 90)); f.mt(M_STEEL_DARK).lathe({{.0075f, -.001f}, {.0075f, .0022f}, {.0055f, .0034f}, {0, .0034f}}, .0006f, 22); }
    for (float x : {-.112f, -.085f}) g.mt(M_INK_WHITE).at(T(x, 0, x < -.1f ? .1112f : .1105f) * Ry(x < -.1f ? -1.f : 3.f)).face(rrect(.010f, W - .016f, .001f));      // white witness bands across the back: they swing in with the hook
    g.mt(M_STEEL).at(T(-.165f, 0, .0575f) * Rx(90)).cyl(.0092f, W - .010f, .0012f, 28);
    { Mat gm = sc.mats[M_INK_BLACK]; gm.color = {.050f, .036f, .024f}; gm.wear = .5f; gm.noise = 3.f; gm.rough = .30f; int gr = sc.mat(gm); for (int k = -1; k <= 1; k += 2) { Pen q = g.at(T(0, k * (W * .5f + .0008f), 0) * Rx(k > 0 ? -90 : 90)); { Poly o; for (int i = 0; i < 48; i++) { float a = TAU * i / 48, dn = fmaxf2(0.f, -sinf(a) * (k > 0 ? -1.f : 1.f)); o.push_back(v2(cosf(a), sinf(a)) * (.0290f + .0050f * gnoise(v3(cosf(a) * 2.2f, sinf(a) * 2.2f, k * 3.f)) + .009f * dn * dn * dn)); } q.mt(gr).face(o, {circle(.0224f, 40)}); } g.at(T(-.040f, k * (W * .5f + .0006f), .030f)); } g.at(SIDE).mt(mat).at(-.030f, .1060f, 0); 
      { Mat pm = sc.mats[M_INK_GREY]; pm.color = {.30f, .25f, .20f}; pm.wear = .2f; pm.rough = .7f; int pr = sc.mat(pm); int bm = satin(sc, M_ALU, {.56f, .55f, .53f}, .34f, 8.f, .1f, .2f); Rng r(77);     // paint lost where the hook closes on the lip: heavy behind the nose cap, thinning along the arm; slot edges and the back knocked in service
        for (int k = -1; k <= 1; k += 2) { Pen q = g.at(T(0, k * (W * .5f + .0003f), 0) * SIDE); if (k > 0) q = g.at(T(0, W * .5f + .0003f, 0) * xf_cols({-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0, 0, 0}) * S(-1, 1, 1)); (void)q; auto put = [&](float x, float z, float rr, float st, float an, int m2, float lift, uint32_t sd) { Pen s = g.at(T(x, k * (W * .5f + .0003f + lift), z) * Rx(k > 0 ? -90 : 90) * Rz(k > 0 ? -an : an)); blob(s, rr, st, m2, sd); };
          for (int i = 0; i < 15; i++) { float x = -.1465f + .0175f * powf(r.f(), 1.8f), z = r.r(.058f, .100f), s = r.r(.0018f, .0052f); s = .0009f + .0062f * powf(r.f(), 2.2f); float st = r.r(1.1f, 3.2f), an = 90 + r.r(-35, 35); put(x, z, s * 1.13f, st, an, pr, 1e-5f * i, 300 + i * 3 + k); put(x - .0003f, z, s, st, an, bm, 1.2e-4f + 1e-5f * i, 300 + i * 3 + k); }     /* torn along the direction of the blow, thin primer edge */
          for (int i = 0; i < 7; i++) { float t = r.f(), x = lerp(-.125f, -.045f, t), z = .055f + .004f * r.f(), s = r.r(.0010f, .0030f); put(x, z, s * 1.3f, 2.0f, 0, pr, 1e-5f * i, 400 + i * 3 + k); if (s > .0018f) put(x, z, s * .8f, 2.0f, 0, bm, 1.2e-4f, 440 + i * 3 + k); }
          for (int i = 0; i < 6; i++) { Pen s = g.at(T(r.r(-.140f, -.060f), k * (W * .5f + .0005f), r.r(.062f, .100f)) * Rx(k > 0 ? -90 : 90) * Rz(r.r(-30, 30))); nick(s, r.r(.006f, .028f), .0007f, i & 1 ? pr : bm); } }
        for (int i = 0; i < 10; i++) { float x = r.r(-.142f, -.070f); Pen s = g.at(T(x, r.r(-.026f, .026f), .1111f - .0006f * fabsf(x + .104f) * 10.f + .0006f) * Rz(r.r(0, 180))); nick(s, r.r(.004f, .016f), .0009f, i & 1 ? pr : bm); }
        for (int i = 0; i < 14; i++) nick(g.at(T(r.r(-.190f, -.158f), r.r(-.026f, .026f), .0512f) * Rx(180) * Rz(r.r(-25, 25))), r.r(.004f, .014f), .0006f, bm); } g.mt(M_STEEL).at(T(-.176f, 0, .0533f)).box(.012f, W - .010f, .0010f, .0003f); }     // grease round the pivot
    { Pen z = g.at(T(.028f, 0, .040f) * Ry(76)); z.mt(M_BRASS).lathe({{.0055f, 0}, {.0055f, .003f}, {.0030f, .004f}, {.0030f, .008f}, {.0038f, .009f}, {0, .011f}}, .0004f, 18); }   // grease nipple
    return id;
}
static int tagMesh(Scene& sc, int n, bool flip = false) {   // riveted number tag for the back of a hook; origin = pivot, closed attitude. Stamped digits, readable by the pilot when the hook is shut
    int id = sc.mesh("dock_tag"); Pen g = sc.pen(id), t = g.at(T(-.040f, 0, .1085f) * Ry(17) * xf_cols({0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, 0})); t.mt(M_PLASTIC_WHITE).at(0, 0, .0010f).plate(rrect(.044f, .034f, .004f), .0024f, .0006f); t.mt(M_INK_BLACK).at(T(0, 0, .0022f) * Rz(flip ? 180.f : 0.f)).text(std::to_string(n), .021f, 0, .19f, 1.f, .0004f); for (int s = -1; s <= 1; s += 2) rivet(t.at(s * .0180f, .0130f, .0022f), .0026f, M_ALU); return id;
}
static int linkMesh(Scene& sc) { int id = sc.mesh("dock_link"); Pen g = sc.pen(id, M_STEEL); for (int k = -1; k <= 1; k += 2) { Pen q = g.at(T(0, k * .0365f, 0) * xf_cols({0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 0, 0})); Poly d; const float r = .0115f, w = .0070f; for (int i = 0; i <= 14; i++) { float a = (90 + 38 + (284.f - 76 + 0) * i / 14 - 14) * DEG; d.push_back({r * cosf(a), r * sinf(a)}); } d.push_back({LINK_L * .5f, -w}); for (int i = 0; i <= 14; i++) { float a = (-90 - 24 + 228.f * i / 14) * DEG; d.push_back({LINK_L + r * cosf(a), r * sinf(a)}); } d.push_back({LINK_L * .5f, w}); q.plate(d, .006f, .0014f); } for (float z : {0.f, LINK_L}) { g.mt(M_STEEL_DARK).at(T(0, 0, z) * Rx(90)).cyl(.0058f, .088f, .001f, 16); for (int k = -1; k <= 1; k += 2) g.mt(M_STEEL).at(T(0, k * .0410f, z) * Rx(90)).ring(.0092f, .0056f, .003f, .0006f, 18); } return id; }
static int crankMesh(Scene& sc) { int id = sc.mesh("dock_crank"); Pen g = sc.pen(id, M_STEEL); Poly d; for (int i = 0; i <= 16; i++) { float a = (90 + 12 + 156.f * i / 16) * DEG; d.push_back({.0185f * cosf(a), .0185f * sinf(a)}); } for (int i = 0; i <= 16; i++) { float a = (-78 + 156.f * i / 16) * DEG; d.push_back({CRANK_L + .0120f * cosf(a), .0120f * sinf(a)}); } g.at(xf_cols({0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 0, 0})).plate(d, .022f, .0025f); for (int k = -1; k <= 1; k += 2) g.mt(M_STEEL).at(T(0, k * .0145f, 0) * Rx(90)).ring(.0170f, .0104f, .008f, .0012f, 24); return id; }
struct LatchPose { Xf hook, link, crank; };
static LatchPose latchPose(float close) {
    float a = lerp(LATCH_OPEN, LATCH_SHUT, saturate(close)); LatchPose p; p.hook = T(PV) * Ry(a); vec3 t = p.hook.pt(TAIL), d = AXC - t; float D = length(d), x = (D * D + LINK_L * LINK_L - CRANK_L * CRANK_L) / (2 * D), h = sqrtf(fmaxf2(0.f, LINK_L * LINK_L - x * x)); vec3 u = d / D, v = {-u.z, 0, u.x}; if (v.z < 0) v = -v; vec3 pin = t + u * x + v * h;
    auto along = [](vec3 o, vec3 z) { z = normalize(z); vec3 y = {0, 1, 0}; return xf_cols(cross(y, z), y, z, o); }; p.link = along(t, pin - t); p.crank = along(AXC, pin - AXC); return p;
}
int mir::latchMesh(Scene& sc, float open, int variant) {   // one-piece version for the tug's fixed latches
    int b = latchBase(sc, variant != 2), h = hookMesh(sc, variant == 1 ? M_ORANGE_EXT : M_TITANIUM, M_STEEL), l = linkMesh(sc), c = crankMesh(sc); LatchPose p = latchPose(1.f - open / LATCH_OPEN); Mesh A = sc.meshes[h], B = sc.meshes[l], C = sc.meshes[c]; Pen g = sc.pen(b); g.at(p.hook).mesh(A); g.at(p.link).mesh(B); g.at(p.crank).mesh(C); return b;
}
static Xf latchHome(int k) { return Rz(75.f - 30.f * k) * T(HO, 0, DZ); }
void poseDock(Scene& sc, float close) {   // close 0..1; relative to the pose of "dock_main", so it can be called every frame and never accumulates
    int m = sc.find("dock_main"); if (m < 0) return; Xf root = sc.inst[m].xf;
    for (int k = 0; k < 12; k++) { float lag = .22f * hashf(k, 17u); LatchPose p = latchPose(smootherstep(lag, lag + .78f, saturate(close))); std::string n = std::to_string(k); Xf h = root * latchHome(k); int i; if ((i = sc.find("dock_hook_" + n)) >= 0) sc.inst[i].xf = h * p.hook; if ((i = sc.find("dock_tag_" + n)) >= 0) sc.inst[i].xf = h * p.hook; if ((i = sc.find("dock_link_" + n)) >= 0) sc.inst[i].xf = h * p.link; if ((i = sc.find("dock_crank_" + n)) >= 0) sc.inst[i].xf = h * p.crank; }
}

// ------------------------------------------------------------------ alignment target: backing disc, standoff stalk, cross
static int targetMesh(Scene& sc) {
    int id = sc.mesh("dock_target"); Pen g = sc.pen(id); const float R = .112f; const int NC = 192; Mat m = sc.mats[M_WHITE_EXT]; m.bump = .000004f; m.bumpScale = 1400; m.noise = 1.1f; m.wear = .42f; m.streak = .30f; m.grime = .85f; m.rough = .46f; int wh = sc.mat(m); m.color = {.026f, .027f, .029f}; m.wear = .40f; m.rough = .74f; m.color2 = {.30f, .29f, .27f}; int bk = sc.mat(m);
    Pen b = g.mt(M_ALU_DARK); b.at(0, -.008f, .006f).plate(rrect(.200f, .160f, .012f, 8), .012f, .002f, {movePoly(slot(.05f, .012f, 6), {0, .050f})}); for (int i = 0; i < 4; i++) boltHex(g.at((i & 1 ? 1 : -1) * .086f, (i & 2 ? .058f : -.074f), .012f), .008f);
    b.at(-.070f, 0, .021f).box(.040f, .062f, .018f, .003f, 2); boltsRect(g.at(-.070f, 0, .030f), .040f, .062f, .006f, .05f, .0035f, F_SOCKET); g.mt(M_INK_WHITE).at(T(-.070f, 0, .0300f) * Rz(90)).text("HEATER 6 W", .0060f, 0, .16f); connector(g.at(T(-.070f, .031f, .021f) * Rx(-90)), .0065f, M_ALU, M_RUBBER_BLACK, true); g.mt(M_CABLE_ORANGE).tube(spline({{-.070f, .058f, .021f}, {-.066f, .070f, .022f}, {-.040f, .074f, .030f}, {-.010f, .066f, .060f}, {0, .052f, .098f}}, 8), .0026f, 8); for (int e = -1; e <= 1; e += 2) g.mt(M_STEEL).at(.070f, e * .030f, .012f).lathe({{.0070f, 0}, {.0070f, .006f}, {.0040f, .010f}, {0, .010f}}, .0008f, 20); g.mt(M_ALU).at(.070f, 0, .0135f).plate(rrect(.034f, .020f, .003f), .003f, .0006f); g.mt(M_INK_BLACK).at(.070f, 0, .0150f).text("SHIM 0.4", .0045f, 0, .16f);
    // three levelling screws with springs and lock nuts carry the disc
    for (int i = 0; i < 3; i++) { float a = (90 + 120 * i) * DEG; Pen q = g.at(cosf(a) * .066f, sinf(a) * .066f, 0); q.mt(M_STEEL).at(0, 0, .060f).cyl(.0042f, .100f, .0006f, 18); q.mt(M_STEEL_DARK).at(0, 0, .018f).plate(ngon(.0105f, 6), .010f, .001f); q.mt(M_STEEL_DARK).at(0, 0, .098f).plate(ngon(.0105f, 6), .008f, .001f); springCoil(q.at(0, 0, .024f), .0088f, .0012f, .069f, 9.f, M_STEEL); }
    Pen w = g.at(0, 0, .110f); w.mt(wh).latheP(prof({{0, -.006f}, {R - .004f, -.006f}, {R, -.002f}, {R, .010f}, {R - .0055f, .010f}, {R - .0075f, .003f}, {0, .003f}}, .0012f, false, 28, 3), NC); for (int i = 0; i < 6; i++) w.at(Rz(60.f * i) * T(0, 0, -.0060f)).mt(M_ALU).bar({.012f, 0, -.006f}, {R - .010f, 0, -.004f}, .006f, .012f, .0012f, {0, 0, 1});
    int fd[24], wd[24]; for (int i = 0; i < 24; i++) { float u = i / 23.f; Mat q = sc.mats[M_PLASTIC_BLACK]; q.color = lerp(v3(.020f, .021f, .023f), v3(.120f, .108f, .098f), u); q.rough = lerp(.34f, .62f, u); q.coat = lerp(.7f, .15f, u); q.grime = .1f; q.scratch = .5f; q.wear = 0; q.bump = .000028f; q.bumpScale = 620; q.tint = 0; fd[i] = sc.mat(q); q = m; q.color = lerp(v3(.27f, .215f, .155f), sc.mats[M_WHITE_EXT].color, u); q.wear = 0; q.rough = lerp(.9f, .5f, u); q.scratch = 0; wd[i] = sc.mat(q); }     // beaded retroreflective sheet, bleached by the sun from the upper left; dust ramp for the rim
    w.mt(fd[0]).at(0, 0, .0036f).cyl(R * .80f, .0016f, .0004f, NC); deposit(w.at(0, 0, .0045f), .001f, R * .797f, 220, 60, fd, 24, 5, [=](float a, float r) { float x = cosf(a) * r / R, y = sinf(a) * r / R, s = .5f + .55f * (y * .8f - x * .6f), e = smoothstep(.62f, .80f, r / R); return v2(saturate(.62f * smoothstep(.25f, 1.05f, s) + .22f * e * e + .16f * gnoise(v3(x * 3, y * 3, 2.f)) + .06f * gnoise(v3(x * 14, y * 14, 5.f))), 1.f); });
    Mat km = sc.mats[M_INK_WHITE]; km.color = {.72f, .70f, .64f}; km.rough = .30f; km.coat = .7f; km.wear = .22f; km.noise = 3.f; km.bump = .00003f; km.bumpScale = 620; const int KW = sc.mat(km); Pen k = w.mt(KW).at(0, 0, .0047f);
    for (int i = 0; i < 4; i++) { Pen e = w.at(Rz(90.f * i + 45) * T(R * .625f, 0, .0044f)); e.mt(M_ALU_DARK).lathe({{.0085f, 0}, {.0085f, .0012f}, {.0070f, .0020f}, {.0062f, .0020f}, {.0058f, .0008f}, {0, .0008f}}, .0002f, 32); e.mt(i & 1 ? M_ANOD_RED : M_PLASTIC_WHITE).at(0, 0, .0010f).face(ngon(.0056f, 6)); for (int j = 0; j < 6; j++) e.mt(M_INK_GREY).at(Rz(60.f * j) * T(.0028f, 0, .0011f)).face(rrect(.0054f, .0003f, 0)); }     // corner-cube prisms between the arms

    k.at(0, 0, .0003f).face(circle(R * .47f, NC), {circle(R * .435f, NC)}); k.at(0, 0, .0003f).face(circle(R * .150f, NC), {circle(R * .135f, NC)});
    for (int i = 0; i < 4; i++) { k.at(Rz(90.f * i) * T(R * .635f, 0, .0003f)).face(rrect(R * .29f, .0095f, 0)); k.at(Rz(90.f * i) * T(R * .30f, 0, .0003f)).face(rrect(R * .20f, .0040f, 0)); }
    for (int i = 0; i < 72; i++) if (i % 18) { bool ten = i % 2 == 0, thirty = i % 6 == 0; k.at(Rz(5.f * i) * T(R * (thirty ? .725f : ten ? .745f : .762f), 0, .0003f)).face(rrect(R * (thirty ? .11f : ten ? .07f : .035f), ten ? .0020f : .0012f, 0)); } for (int i = 0; i < 12; i++) { float a = 90 - 30.f * i; w.mt(M_INK_BLACK).at(cosf(a * DEG) * R * .872f, sinf(a * DEG) * R * .872f, .0031f).text(std::to_string(i * 30), .0068f, 0, .17f); }
    for (int i = 0; i < 3; i++) { float a = (90 + 120 * i) * DEG; Pen q = w.at(cosf(a) * .066f, sinf(a) * .066f, .0044f); if (i) screwSocket(q, .0052f); else screwPan(q, .0055f); }
    placard(g.at(0, -.0780f, .0121f), .110f, .015f, {"TARGET A1  EYE ON CROSS"}, WP); for (int e = -1; e <= 1; e += 2) g.at(T(e * .0955f, -.02f, .0124f)).mt(M_INK_WHITE).face(rrect(.004f, .05f, 0));
    // stalk clamped in a bolted boss; cross held by a hub, two dowels and a red-capped nut
    Pen t = g.at(0, 0, .1146f); t.mt(M_ALU_DARK).lathe({{.0185f, 0}, {.0185f, .0030f}, {.0125f, .0045f}, {.0105f, .0160f}, {.0060f, .0170f}}, .0006f, 64); for (int i = 0; i < 4; i++) screwSocket(t.at(Rz(90.f * i + 45) * T(.0154f, 0, .0030f)), .0022f); t.mt(M_STEEL).at(T(0, .0112f, .0100f) * Rx(-90)).cyl(.0018f, .0030f, .0003f, 14);
    t.mt(bk).at(0, 0, .0720f).cyl(.0048f, .1160f, .0005f, 40); t.mt(M_ALU_DARK).at(0, 0, .1235f).lathe({{.0048f, 0}, {.0095f, .0030f}, {.0095f, .0075f}, {.0048f, .0085f}}, .0005f, 48);
    const float L = .046f, a = .0070f; Poly c = {{L, -a}, {L, a}, {a, a}, {a, L}, {-a, L}, {-a, a}, {-L, a}, {-L, -a}, {-a, -a}, {-a, -L}, {a, -L}, {a, -a}}; Pen x = g.at(0, 0, .2490f); x.mt(wh).plate(fillet_(c, .0022f), .0050f, .0011f); x.mt(sc.mats.size() ? bk : bk).at(0, 0, -.0036f).plate(fillet_(offsetPoly(c, .0042f), .0040f), .0024f, .0006f); { Rng w(8); int br = satin(sc, M_ALU, {.52f, .51f, .49f}, .42f, 8.f, .1f, .2f), pr = 0; { Mat pm = sc.mats[M_INK_GREY]; pm.color = {.30f, .25f, .20f}; pm.wear = .2f; pr = sc.mat(pm); } for (int i = 0; i < 4; i++) for (int j = 0; j < 5; j++) { float u = w.r(.35f, 1.f) * L, e = (w.p(.5f) ? 1 : -1) * 1.f, r_ = .0003f + .0008f * powf(w.f(), 2.f), st = w.r(1.2f, 2.8f), rot = 0; e *= a - .0012f - r_ * 1.4f; u = fminf2(u, L - .0014f - r_ * st * 1.5f); if (j == 0) { u = L - .0012f - r_ * 1.4f; e = w.r(-.7f, .7f) * a; rot = 90; } Pen q = x.at(Rz(90.f * i) * T(u, e, .00262f) * Rz(rot)); blob(q, r_ * 1.2f, st, pr, 50 + i * 5 + j); blob(q.at(0, 0, .00004f), r_, st, br, 50 + i * 5 + j); } }     /* dark border keeps the stand-off cross apart from the lines behind it; knocked corners */ for (int i = 0; i < 4; i++) { x.at(Rz(90.f * i) * T(L * .80f, 0, .0028f)).mt(M_INK_BLACK).face(rrect(L * .18f, a * 1.45f, 0)); x.at(Rz(90.f * i) * T(L * .34f, 0, .0025f)).mt(M_STEEL).cyl(.0011f, .0016f, .0002f, 14); x.at(Rz(90.f * i)).mt(M_ALU).bar({.008f, 0, -.0045f}, {L * .7f, 0, -.0030f}, .0022f, .0040f, .0005f, {0, 0, 1}); }
    x.mt(M_ALU).at(0, 0, .0025f).lathe({{.0092f, 0}, {.0092f, .0014f}, {.0070f, .0022f}}, .0003f, 48); { Mat rd = sc.mats[M_RED_PAINT]; rd.wear = .1f; rd.bump = 0; std::vector<vec2> cp = {{.0068f, 0}, {.0068f, .0012f}}; for (int i = 0; i <= 12; i++) { float a = PI * .5f * i / 12; cp.push_back({.0068f * cosf(a), .0012f + .0028f * sinf(a)}); } cp.back().x = 0; x.mt(sc.mat(rd)).at(0, 0, .0044f).latheP(prof(cp, 0, false, 50), 96); }
    return id;
}
// ------------------------------------------------------------------ alignment light: potted housing on a flange, finned barrel, prismatic lens (emissive), wire guard, conduit
static int lightMesh(Scene& sc, int lens, int dim) {
    (void)dim; int id = sc.mesh("dock_light"); Pen g = sc.pen(id); Mat hm = sc.mats[M_ALU_DARK]; hm.grime = 1.f; hm.rough = .55f; Pen b = g.mt(sc.mat(hm)); g.mt(M_STEEL_DARK).at(0, 0, .1052f).torus(.0300f, .0016f, 72, 12); g.mt(M_STEEL_DARK).at(0, 0, .0950f).torus(.0432f, .0015f, 72, 12); g.mt(M_STEEL_DARK).at(0, 0, .0772f).torus(.0480f, .0023f, 96, 14);     /* hoops lie under the bars; the bars are welded into the base hoop */
    b.at(0, -.002f, .006f).plate(rrect(.128f, .158f, .016f, 8), .012f, .0025f); for (int i = 0; i < 4; i++) screwSocket(g.at((i & 1 ? 1 : -1) * .050f, (i & 2 ? .061f : -.065f), .012f), .008f);
    b.lathe({{.056f, .012f}, {.053f, .020f}, {.047f, .024f}, {.047f, .058f}}, .002f, 72); for (int i = 0; i < 3; i++) b.at(0, 0, .031f + .010f * i).ring(.0555f, .0465f, .0042f, .0012f, 72);
    g.mt(M_STEEL).latheP(prof({{.0425f, .040f}, {.0440f, .056f}, {.0545f, .056f}, {.0545f, .068f}, {.050f, .0735f}, {.0445f, .0735f}, {.0425f, .070f}}, .0015f, true, 28, 3), 96); for (int i = 0; i < 6; i++) screwPan(g.at(Rz(60.f * i + 15) * T(.0482f, 0, .0732f)), .0035f); g.mt(M_GASKET).at(0, 0, .0705f).torus(.0424f, .0016f, 96, 10);
    // lens: 30 fine Fresnel grooves whose glow falls smoothly from the hot filament image in the middle to the rim; every groove has a lit and a shaded flank
    const int N = 30; auto z = [](float r) { return .0700f + .0125f * sqrtf(fmaxf2(0.f, 1.f - sqr(r / .0465f))); }; auto fall = [](float r) { float t = r / .0412f; return 3.f * (.13f + .70f * expf(-t * t * 5.5f) + .30f * expf(-sqr((t - .70f) / .10f)) + 13.f * expf(-t * t * 46.f));     /* bright enough to read as lit in full sun at emit 1 */ };
    for (int k = 0; k < N; k++) { float r1 = .0412f * (N - k) / N, r0 = .0412f * (N - k - 1) / N, rm = lerp(r0, r1, .72f), f = fall((r0 + r1) * .5f); Mat m = sc.mats[lens]; vec3 e = m.emit; float hot = saturate((f - 4.8f) / 15.f); e = lerp(e, v3(lum(e)) * v3(1.10f, 1.02f, .86f), hot * .75f); m.emit = e * f; int hi = sc.mat(m); m.emit = e * (f * .34f); int lo = sc.mat(m); float d = .00055f;
        g.mt(hi).lathe({{rm, z(rm) + d}, {fmaxf2(r0, 0.f), z(r0) - (k == N - 1 ? -d : 0)}}, 0, 96); g.mt(lo).lathe({{r1, z(r1)}, {rm, z(rm) + d}}, 0, 96); }
    {   // moulded radial prisms: a lit and a shaded flank whose glow follows the lens under them, so they read as relief in the glass
        const int NR = 9; int hi[NR], lo[NR]; for (int k = 0; k < NR; k++) { float r = lerp(.0120f, .0408f, (k + .5f) / NR), f = fall(r); Mat m = sc.mats[lens]; vec3 e = m.emit; m.emit = e * (f * 1.12f); hi[k] = sc.mat(m); m.emit = e * (f * .20f); lo[k] = sc.mat(m); }
        for (int i = 0; i < 24; i++) { Pen q = g.at(Rz(i * 15.f)); for (int k = 0; k < NR; k++) { float ra = lerp(.0120f, .0408f, (float)k / NR), rb = lerp(.0120f, .0408f, (k + 1.f) / NR); auto P = [&](float r, float s) { float w = .00030f + .00055f * r / .0408f; return v3(r, s * w, z(r) + (s == 0 ? .00115f : .00045f)); }; vec3 a = P(ra, -1), b_ = P(rb, -1), c = P(rb, 0), e = P(ra, 0), f = P(rb, 1), h = P(ra, 1); Pen u = q.mt(hi[k]); u.triangle(a, b_, c); u.triangle(a, c, e); u = q.mt(lo[k]); u.triangle(e, c, f); u.triangle(e, f, h); } } }
    g.mt(M_GLASS_LENS).latheP([&] { Prof q; for (int k = 0; k <= 12; k++) { float r = .0418f * (12 - k) / 12, h = .0465f; q.push_back({{r, z(r) + .0016f}, normalize(v2(r / h * .55f, sqrtf(fmaxf2(.01f, 1 - sqr(r / h))))), 0, false}); } return q; }(), 96);     // clear cover, takes the sky's reflection
    { Mat m = sc.mats[M_INK_BLACK]; m.color = {.10f, .065f, .035f}; m.wear = .15f; m.noise = 6.f; g.mt(sc.mat(m)).at(0, 0, .0740f).face(circle(.0463f, 96), {circle(.0450f, 96)}); }
    for (int i = 0; i < 4; i++) { Path q; const float R = .0480f, H = .0315f; q.push_back({R, 0, .0730f}); q.push_back({R, 0, .0780f}); for (int k = 0; k <= 40; k++) { float a = PI * k / 40; q.push_back({R * cosf(a), 0,   .0800f + H * powf(fmaxf2(0.f, sinf(a)), .80f)}); } q.push_back({-R, 0, .0780f}); q.push_back({-R, 0, .0730f}); g.at(Rz(22.5f + 45.f * i) * T(0, 0, (i & 1) * .0020f)).mt(M_STEEL_DARK).tube(resample(q, .0028f), .0015f, 12); for (int e = -1; e <= 1; e += 2) g.at(Rz(22.5f + 45.f * i) * T(e * R, 0, .0732f)).mt(M_STEEL).lathe({{.0046f, 0}, {.0046f, .0018f}, {.0030f, .0032f}, {.0021f, .0034f}}, .0003f, 20); }
    placard(g.at(-.0195f, .0665f, .0121f), .036f, .013f, {"28 V  45 W"}, WP); g.mt(M_BRASS).at(.030f, .0665f, .012f).lathe({{.0055f, 0}, {.0055f, .0025f}, {.0030f, .0035f}, {.0030f, .0085f}, {0, .0085f}}, .0004f, 18); g.mt(M_COPPER).tube(spline({{.030f, .0665f, .0165f}, {.036f, .060f, .0190f}, {.044f, .044f, .0170f}, {.0470f, .024f, .0190f}, {.0480f, .012f, .0260f}}, 7), .0013f, 8); g.mt(M_INK_WHITE).at(.0140f, .0665f, .0122f).text("GND", .0055f, 0, .18f); g.mt(M_STEEL_DARK).lathe({{0, .1082f}, {.0062f, .1082f}, {.0068f, .1100f}, {.0068f, .1140f}, {.0050f, .1158f}, {0, .1162f}}, .0005f, 28);     /* boss the guard bars are welded to */ b.at(T(0, -.0465f, .036f) * Rx(90)).lathe({{.0125f, 0}, {.0125f, .006f}, {.0095f, .008f}, {.0095f, .013f}}, .001f, 22); b.tube(fillet({{0, -.055f, .036f}, {0, -.0645f, .036f}, {0, -.0645f, .016f}}, .009f, 7), .0072f, 16); b.at(0, -.0645f, .012f).lathe({{.0125f, 0}, {.0125f, .004f}, {.0090f, .006f}, {.0080f, .012f}}, .0008f, 24);   // conduit elbow, sealed into the flange
    return id;
}
static void retro(const Pen& g, float s) {   // seven corner-cube prisms in a bolted cell
    g.mt(M_ALU_DARK).at(0, 0, s * .10f).plate(ngon(s, 6, 30), s * .20f, s * .04f); for (int i = 0; i < 6; i++) screwPan(g.at(Rz(60.f * i + 30) * T(s * .86f, 0, s * .20f)), s * .05f);
    for (int i = 0; i < 7; i++) { float a = 60 * i * DEG, R = i < 6 ? s * .54f : 0; Pen c = g.at(R * cosf(a), R * sinf(a), s * .20f); float r = s * .285f; c.mt(M_STEEL).ring(r * 1.05f, r * .92f, s * .09f, s * .012f, 24); Poly h = ngon(r * .93f, 6, 0); Pen q = c.mt(M_CHROME); vec3 ap = {0, 0, -r * .62f}; for (int k = 0; k < 6; k++) { vec2 u = h[k], w = h[(k + 1) % 6]; q.triangle(ap, {u.x, u.y, s * .02f}, {w.x, w.y, s * .02f}); } c.mt(M_GLASS_LENS).at(0, 0, s * .03f).face(circle(r * .92f, 24)); }
}
static void dustCap(const Pen& g, float r, int mat) { g.mt(mat).lathe({{r * 1.05f, 0}, {r * 1.12f, r * .1f}, {r * 1.12f, r * .9f}, {r * .95f, r * 1.05f}, {0, r * 1.05f}}, r * .08f, 28); for (int i = 0; i < 8; i++) g.mt(mat).at(Rz(45.f * i) * T(r * 1.12f, 0, r * .5f)).box(r * .10f, r * .22f, r * .7f, r * .04f); }
static void quickCoupling(const Pen& g, float r, int band) {   // fluid quick-disconnect with sliding sleeve
    g.mt(M_STEEL).lathe({{r * 1.5f, 0}, {r * 1.5f, r * .25f}, {r * 1.0f, r * .30f}, {r * 1.0f, r * .8f}, {r * 1.28f, r * .85f}, {r * 1.28f, r * 1.7f}, {r * 1.05f, r * 1.8f}, {r * 1.05f, r * 2.3f}, {r * .78f, r * 2.3f}, {r * .74f, r * 1.6f}, {0, r * 1.5f}}, r * .05f, 32); g.mt(band).at(0, 0, r * 1.28f).ring(r * 1.32f, r * 1.2f, r * .4f, r * .04f, 32); g.mt(M_BRASS).at(0, 0, r * 1.5f).cyl(r * .2f, r * .8f, r * .04f, 14); for (int i = 0; i < 4; i++) screwSocket(g.at(Rz(90.f * i + 45) * T(r * 1.26f, 0, r * .25f)), r * .10f);
}

// ------------------------------------------------------------------ hatch in the tunnel, front at z ~ 0, radius .475
static void hatchFace(const Pen& g, const DM& M) {
    float R = .470f; Pen w = g.mt(M.white); vec2 wc = {0, .205f}; float wr = .098f;
    { Poly o = circle(R, 128); w.at(0, 0, -.018f).plate(o, .036f, .006f, {movePoly(circle(wr + .012f, 48), wc)}); }
    w.latheP(prof({{R - .062f, 0}, {R - .030f, 0}, {R - .034f, .016f}, {R - .058f, .016f}}, .003f, true), 128);
    for (int i = 0; i < 12; i++) { float a = i * 30 + 15; if (fabsf(a - 75) < 20 || fabsf(a - 105) < 20) continue; Pen q = g.at(Rz(a)); float r0 = .125f; q.mt(M.white).bar({r0, 0, .010f}, {R - .055f, 0, .010f}, .013f, .022f, .003f, {0, 0, 1}); }
    // window: bolted retainer, double glazing, dark vestibule behind
    Pen c = g.at(wc.x, wc.y, 0); c.mt(M_ALU).latheP(prof({{wr, -.016f}, {wr + .042f, 0}, {wr + .042f, .014f}, {wr + .034f, .020f}, {wr + .004f, .020f}, {wr, .014f}}, .002f, true), 72); boltsCircle(c.at(0, 0, .020f), wr + .021f, 12, .008f, F_SOCKET); c.mt(M_GASKET).at(0, 0, .013f).torus(wr - .001f, .004f, 64, 8);
    c.mt(M_GLASS_DIRTY).at(0, 0, .008f).face(circle(wr + .002f, 48)); c.mt(M_GLASS).at(0, 0, -.022f).face(circle(wr + .008f, 48)); c.mt(M_DARK_INT).latheP(prof({{wr + .014f, .0f}, {wr + .014f, -.10f}}, 0, false), 48); c.mt(M.glassDark).at(0, 0, -.10f).face(circle(wr + .016f, 48));
    // crank gearbox with folding crank handle
    Pen k = g.at(0, -.085f, 0); k.mt(M_ALU_DARK).lathe({{.092f, 0}, {.092f, .012f}, {.078f, .022f}, {.074f, .046f}, {.050f, .058f}, {.024f, .058f}}, .0025f, 56); boltsCircle(k.at(0, 0, .012f), .084f, 10, .006f, F_SOCKET); k.mt(M_STEEL).lathe({{.024f, .05f}, {.024f, .084f}, {.018f, .090f}, {0, .090f}}, .002f, 28);
    Pen cr = k.at(T(0, 0, .076f) * Rz(-32)); cr.mt(M_YELLOW_RAIL).plate({{-.040f, -.020f}, {.02f, -.024f}, {.165f, -.015f}, {.180f, 0}, {.165f, .015f}, {.02f, .024f}, {-.040f, .020f}}, .014f, .003f, {movePoly(slot(.07f, .014f, 6), {.095f, 0})}); cr.mt(M_STEEL).at(.160f, 0, .010f).cyl(.008f, .02f, .001f, 16); cr.mt(M_RUBBER_BLACK).at(.160f, 0, .016f).lathe({{.012f, 0}, {.0155f, .006f}, {.0135f, .035f}, {.0155f, .066f}, {.010f, .074f}, {0, .075f}}, .002f, 24); boltHex(k.at(0, 0, .090f), .012f);
    for (int i = 0; i < 6; i++) { float a = 60.f * i + 0.f; vec3 d = {cosf(a * DEG), sinf(a * DEG), 0}, p0 = v3(0, -.085f, .030f) + d * .078f; float rr = .40f; vec3 p1 = v3(d.x * rr, d.y * rr, .030f); if (i == 1 || i == 2) continue; g.mt(M_STEEL).rod(p0, p1, .0075f, 14, .001f); Pen q = g.at(frame(p1, {0, 0, 1}, d)); q.mt(M_ALU_DARK).at(0, 0, -.008f).box(.050f, .036f, .044f, .004f); boltHex(q.at(-.016f, 0, .014f), .006f); boltHex(q.at(.016f, 0, .014f), .006f); g.mt(M_STEEL).rod(p1, p1 + d * .050f, .0095f, 14, .001f); }
    // equalisation valve, gauge, grab handles, labels
    Pen v = g.at(.215f, -.225f, 0); v.mt(M_BRASS).lathe({{.030f, 0}, {.030f, .010f}, {.017f, .014f}, {.017f, .040f}, {.009f, .044f}, {.009f, .058f}}, .0015f, 28); valveWheel(v.at(0, 0, .062f), .034f, 5, M_RED_PAINT); placard(g.at(.215f, -.292f, 0), .115f, .036f, {"EQUALISE", "BEFORE OPENING"}, {M_PLASTIC_YELLOW});
    gauge(g.at(-.215f, -.225f, 0), .036f, .02f, "kPa"); placard(g.at(-.215f, -.292f, 0), .100f, .028f, {"VESTIBULE"}, WP);
    for (int s = -1; s <= 1; s += 2) handrail(g.at(T(s * .300f, .055f, 0) * Rz(90)), .22f, .052f, .0125f);
    placard(g.at(0, -.318f, .0f), .20f, .056f, {"HATCH A1", "TURN CRANK 14 TURNS TO OPEN"}, WP); arrow(g.at(T(-.155f, -.115f, 0) * Rz(65)), .07f, .010f, M_INK_RED); g.mt(M_INK_RED).at(-.180f, -.050f, 0).text("OPEN", .020f, 0); g.mt(M_INK_BLACK).at(0, .3775f, .0003f).text("LANTERN-4", .0225f, 0);     /* between the window flange and the rim */
}

static std::function<vec3(vec3)> coneMap(float a, std::vector<vec4> dents = {}) {   // dents: x, y, radius, depth
    float cb = cosf(CB * DEG), sb = sinf(CB * DEG); return [=](vec3 p) { float z = p.z; if (p.z < .0301f) z += .0016f * gnoise(v3(p.x * 7.f, p.y * 7.f, a)) + .0010f * gnoise(v3(p.x * 15.f, p.y * 15.f, a + 9)); for (auto& d : dents) z -= d.w * expf(-(sqr(p.x - d.x) + sqr(p.y - d.y)) / (d.z * d.z)); float rb = CR + p.y * cb, th = a * DEG - p.x / rb, r = rb + z * sb, zz = CZ - p.y * sb + z * cb; return v3(r * cosf(th), r * sinf(th), zz); };
}
static Poly bayPoly(float in, float y0 = -CH, float y1 = CH, float c = .018f) {
    float cb = cosf(CB * DEG); y0 += in; y1 -= in; auto hw = [&](float y) { return (CR + y * cb) * 15 * DEG - .022f - in; }; float a = hw(y0), b = hw(y1);
    return {{-a + c, y0}, {a - c, y0}, {hw(y0 + c), y0 + c}, {hw(y1 - c), y1 - c}, {b - c, y1}, {-b + c, y1}, {-hw(y1 - c), y1 - c}, {-hw(y0 + c), y0 + c}};
}
static void polyBolts(const Pen& g, const Poly& p, float in, float pitch, float d, Fast f, int skip = -1) {   // fasteners along an inset outline
    Path q = to3(offsetPoly(p, -in)); Path r = resample(q, pitch, true); int i = 0; for (auto& v : r) { if (i++ != skip) fastener(g.at(v.x, v.y, 0), f, d); else g.mt(M_PLASTIC_BLACK).at(v.x, v.y, .0006f).face(circle(d * .55f, 14)); }
}

static void dockStructure(Scene& sc, const Pen& g, const DM& M) {
    // ---- tunnel, well and hard ring
    g.mt(M_GREY_EXT).at(0, 0, -.47f).ring(HI + .01f, .50f, .02f, .002f, 160);
    g.mt(M_ALU).latheP(prof({{.500f, -.62f}, {.548f, -.62f}, {.548f, -.372f}, {.536f, -.360f}, {.512f, -.360f}, {.500f, -.372f}}, .003f, true), 160);
    g.mt(M_ALU_DARK).latheP(prof({{.545f, -.462f}, {.585f, -.462f}, {.585f, -.452f}, {.556f, -.448f}, {.548f, -.430f}}, .002f, false), 160); boltsCircle(g.at(0, 0, -.4535f), .572f, 24, .008f, F_HEX, -1, 7.5f);
    g.mt(M_ALU).latheP(prof({{HI, -.46f}, {.935f, -.46f}, {.935f, -.20f}, {HO, -.185f}, {HO, HZ - .006f}, {HO - .006f, HZ}, {.925f, HZ}, {.925f, HZ - .016f}, {.897f, HZ - .016f}, {.897f, HZ}, {.873f, HZ}, {.873f, HZ - .016f}, {.845f, HZ - .016f}, {.845f, HZ}, {HI + .010f, HZ}, {HI, HZ - .010f}}, .0022f, true, 28, 3), 224);
    for (float r : {.911f, .859f}) g.mt(M_GASKET).latheP(prof([&] { std::vector<vec2> d; for (int i = 0; i <= 14; i++) { float a = PI * i / 14; d.push_back({r + .0118f * cosf(a), HZ - .010f + .0185f * sinf(a)}); } d.push_back({r - .0125f, HZ - .015f}); d.push_back({r + .0125f, HZ - .015f}); return d; }(), 0, true, 40), 224);
    for (int i = 0; i < 48; i++) { if (i % 4 == 0) continue; screwSocket(rad(g, i * 7.5f, .822f, HZ - .002f), .0085f); }
    for (int i = 0; i < 12; i++) { Pen q = rad(g, i * 30.f, .822f, HZ); q.mt(M_STEEL).lathe({{.015f, 0}, {.015f, .006f}, {.011f, .010f}, {0, .010f}}, .001f, 22); }   // shims / alignment pins
    // well floor: segmented closeout plates, load-cell electronics, tie-down rings
    for (int k = 0; k < 12; k++) { Mesh fm; Pen f{&fm, {}, k % 5 == 2 ? M_ALU_DARK : M_GREY_EXT}; f.at(0, 0, .006f).plate({{-.148f, -.075f}, {.148f, -.075f}, {.190f, .095f}, {-.190f, .095f}}, .008f, .002f); for (int i = -1; i <= 1; i++) for (int j = 0; j < 2; j++) screwPan(f.at(i * (j ? .165f : .128f), j ? .078f : -.058f, .010f), .006f); if (k % 3 == 1) { ventSlots(f.mt(M_ALU_DARK).at(0, .01f, .010f), .16f, .09f, 5); } else if (k % 3 == 2) placard(f.at(0, .02f, .010f), .15f, .040f, {"LOAD CELL " + std::to_string(k / 3 + 1), "ZERO BEFORE USE"}, WP); bend(g, fm, .04f, [=](vec3 p) { float r = .675f + p.y, t = (30.f * k + 15) * DEG - p.x / .675f; return v3(r * cosf(t), r * sinf(t), -.460f + p.z); }); }
    for (int k = 0; k < 6; k++) { Pen q = up(g, 60.f * k, .735f, -.450f); q.mt(M_GREY_EXT).at(0, 0, .030f).box(.13f, .075f, .060f, .006f, 2); boltsRect(q.at(0, 0, .060f), .13f, .075f, .010f, .06f, .0045f, F_SOCKET); connector(q.at(T(-.065f, 0, .03f) * Ry(-90)), .010f); connector(q.at(T(.065f, 0, .03f) * Ry(90)), .010f, M_ALU, M_RUBBER_BLACK, k % 2); led(q.at(.035f, .015f, .060f), .004f, M_LED_OFF); }
    // inner wall of the well: stringers, clips, harness
    for (int i = 0; i < 24; i++) g.at(Rz(i * 15.f) * T(HI - .006f, 0, -.29f)).mt(M_ALU_DARK).box(.018f, .020f, .30f, .003f);
    { Path p; for (int i = 0; i < 40; i++) { float a = i * 9 * DEG; p.push_back({.772f * cosf(a), .772f * sinf(a), -.20f + .006f * sinf(a * 6)}); } p.push_back(p[0]); loom(g, p, 7, .0062f, {M_CABLE_WHITE, M_CABLE_BLACK, M_CABLE_GREY, M_CABLE_BLACK, M_CABLE_ORANGE}, .24f, 5); }
    // ---- latch deck and bolted flange
    g.mt(M.blackPaint).latheP(prof({{.93f, -.30f}, {DO + .02f, -.30f}, {DO + .02f, DZ}, {.93f, DZ}}, .003f, true), 192);
    g.mt(M_ALU).latheP(prof({{DO, -.31f}, {1.252f, -.31f}, {1.252f, -.226f}, {1.244f, -.214f}, {DO + .006f, -.214f}, {DO, -.220f}}, .003f, true), 192);
    int tn[6]; for (int i = 0; i < 6; i++) { float k = .56f + .030f * i; tn[i] = satin(sc, M_ALU, v3(k, k, k * (.975f + .018f * (i % 3))), .36f + .024f * ((i * 5) % 6), 150.f, 0.f, 0.f); } turned(g, DO + .0075f, -.214f, 1.2435f, -.214f, 1, tn, 6, 300); turned(g, HI + .0115f, HZ, .8440f, HZ, 1, tn, 6, 400); turned(g, .8742f, HZ, .8958f, HZ, 1, tn, 6, 500); turned(g, .9262f, HZ, HO - .0072f, HZ, 1, tn, 6, 600);
    for (int i = 0; i < 60; i++) { Pen b = rad(g, i * 6.f + 3, 1.216f, -.2134f); if (hashf(i, 41u) < .45f) for (int k = 0; k < 5; k++) nick(b.at(T((hashf(i * 7 + k, 3u) - .5f) * .046f, (hashf(i * 7 + k, 5u) - .5f) * .05f, 1e-5f * k) * Rz(hashf(i * 7 + k, 9u) * 360)), .004f + .016f * hashf(i * 7 + k, 11u), .0006f, k & 1 ? M.bare : M_INK_GREY); }     /* spanner marks round the bolts */
    for (int i = 0; i < 60; i++) { if (i == 41) { g.mt(M_PLASTIC_BLACK).at(Rz(i * 6.f + 3) * T(1.216f, 0, -.2130f)).face(circle(.0075f, 16)); continue; } boltHex(rad(g, i * 6.f + 3, 1.216f, -.214f), .0125f, i % 13 == 5 ? M_STEEL : M_STEEL_DARK); }
    for (int i = 0; i < 12; i++) { Pen q = up(g, i * 30.f, 1.216f, -.2131f); q.mt(M_INK_BLACK).text(std::to_string(((90 - i * 30 + 360) % 360)), .016f, 0); }
    // ---- cone skin and radial gussets
    g.mt(M_GREY_EXT).latheP(prof({{KI + .02f, -.565f}, {KI, -.538f}, {1.68f, CZ - .2475f * sinf(CB * DEG) - .003f}, {1.25f, CZ + .2475f * sinf(CB * DEG) - .003f}, {1.245f, -.26f}}, .002f, false), 192);
    for (int k = 0; k < 12; k++) {
        float a = 15 + 30 * k; Pen q = g.at(Rz(a - 90) * T(0, CR, CZ) * Rx(-CB)); Pen v = q.mt(k % 5 == 3 ? M_ALU_DARK : M.white).at(xf_cols({0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, 0}));
        v.plate({{-.245f, .002f}, {.262f, .002f}, {.262f, .040f}, {.20f, .058f}, {-.10f, .112f}, {-.205f, .118f}, {-.245f, .085f}}, .014f, .003f, {movePoly(circle(.030f, 24), {-.165f, .062f}), movePoly(circle(.024f, 22), {-.065f, .052f}), movePoly(circle(.018f, 20), {.030f, .040f}), movePoly(circle(.012f, 18), {.110f, .030f})});
        q.mt(M_ALU).at(0, .008f, .005f).plate(rrect(.052f, .49f, .006f), .008f, .0015f); for (int i = 0; i < 8; i++) for (int s = -1; s <= 1; s += 2) rivet(q.at(s * .018f, -.215f + i * .064f, .009f), .0075f, M_ALU);
        q.mt(M_ALU).bar({0, -.205f, .121f}, {0, -.10f, .115f}, .034f, .006f, .0015f, {0, 0, 1}); q.mt(M_ALU).bar({0, -.10f, .115f}, {0, .20f, .061f}, .034f, .006f, .0015f, {0, 0, 1});
    }
    // ---- torque shaft linking the latch gearboxes
    for (int k = 0; k < 12; k++) { float a0 = 15 + 30 * k + 7.6f, a1 = 45 + 30 * k - 3.6f; auto P = [&](float a) { return v3(1.142f * cosf(a * DEG), 1.142f * sinf(a * DEG), DZ + .040f); }; vec3 A = P(a0), B = P(a1), d = normalize(B - A); g.mt(M_STEEL).rod(A + d * .02f, B - d * .02f, .0075f, 16); for (vec3 p : {A + d * .02f, B - d * .02f}) g.at(frame(p, d)).mt(M_STEEL_DARK).cyl(.0135f, .030f, .003f, 18);
        float am = (a0 + a1) * .5f; Pen q = g.at(Rz(am - 90) * T(0, 1.142f * cosf((a1 - a0) * .5f * DEG), DZ)); q.mt(M_ALU_DARK).at(0, 0, .005f).plate(rrect(.034f, .062f, .006f), .010f, .002f); q.mt(M_ALU_DARK).at(0, 0, .028f).box(.022f, .030f, .040f, .004f); boltHex(q.at(0, .023f, .010f), .006f); boltHex(q.at(0, -.023f, .010f), .006f); }
}

static void dockBays(Scene& sc, const Pen& g, const DM& M) {
    float CI = CH - .006f;
    for (int b = 0; b < 12; b++) {
        int a = b * 30; Mesh fm; Pen f{&fm, {}, M.white}; std::vector<vec4> dents; Rng R(900 + b);
        bool lower = a > 180; Pen t = f.at(0, 0, .016f); if (lower) t = t.at(Rz(180)); if (a == 0) t = t.at(Rz(90)); if (a == 180) t = t.at(Rz(-90));
        auto plate = [&](int mat, bool bolts = true, std::vector<Poly> holes = {}) { Poly p = bayPoly(.004f); f.mt(mat).at(0, 0, .010f).plate(p, .012f, .003f, holes); if (bolts) polyBolts(f.at(0, 0, .016f), p, .020f, .105f, .008f, F_PAN, b % 4 == 1 ? 5 : -1); };
        Pen s = f.at(0, 0, .016f);
        switch (a) {
        case 90: {   // main stencil over the target
            plate(M.white); t.mt(M_INK_BLACK).at(0, .062f, 0).text("DOCK A", .134f, 0, .17f, .92f); t.mt(M_INK_BLACK).at(0, -.085f, 0).text("LANTERN-4", .052f, 0, .16f, 1.05f); t.mt(M_INK_RED).at(0, -.150f, 0).text("MAX CONTACT 0.30 M/S", .026f, 0, .16f); for (int k = -1; k <= 1; k += 2) arrow(t.at(T(k * .235f, -.085f, 0) * Rz(-90)), .085f, .022f, M_INK_RED);
            dents.push_back({.20f, .16f, .045f, .010f}); scrape(s.at(T(-.27f, .20f, 0) * Rz(24)), .16f, .012f, M.primer, M.bare, 4); break; }
        case 60: case 120: {   // hinged service door, retroreflector
            plate(M.white, true, {movePoly(rrect(.30f, .24f, .022f), {0, .075f})}); f.mt(M_DARK_EXT).at(0, .075f, .002f).plate(rrect(.32f, .26f, .02f), .003f, .001f); int dm = a == 60 ? M.white : M_ORANGE_EXT; f.mt(dm).at(0, .075f, .014f).plate(rrect(.288f, .228f, .018f), .010f, .002f); hinge(s.at(0, .196f, .002f), .22f, .022f); for (int k = -1; k <= 1; k += 2) camLatch(s.at(k * .095f, -.010f, .003f), .034f, a == 60 ? 0 : k * 8.f); 
            placard(s.at(0, .080f, .003f), .150f, .052f, {a == 60 ? "LATCH DRIVE" : "SEAL HEATERS", a == 60 ? "MOTOR A / B" : "28 V  4 A"}, WP); retro(s.at(0, -.150f, 0), .058f); if (a == 60) scrape(s.at(T(.05f, .13f, .003f) * Rz(-35)), .20f, .012f, M.primer, M.bare, 9); break; }
        case 30: case 150: {   // vent and grab rail
            plate(M_GREY_EXT); ventGrille(s.at(0, .065f, 0), .34f, .15f, 9); handrail(s.at(0, -.110f, 0), .34f, .055f, .0155f); t.mt(M_INK_WHITE).at(0, -.185f, 0).text(a == 30 ? "VENT 1  KEEP CLEAR" : "VENT 2  KEEP CLEAR", .018f, 0); t.mt(M_INK_WHITE).at(0, .185f, 0).text("LANTERN-4", .036f, 0); break; }
        case 0: case 180: {   // umbilical plate. t: x along the slant, y vertical
            plate(M_ALU_DARK); Pen u = t; const char* lab[] = {"PWR 120 V", "DATA A", "DATA B"}; bool rt = a == 0;
            u.mt(M_ALU).at(-.125f, .015f, .007f).plate(rrect(.135f, .52f, .020f), .014f, .003f); boltsRect(u.at(-.125f, .015f, .014f), .135f, .52f, .014f, .125f, .0065f, F_SOCKET); Pen c = u.at(-.125f, .015f, .014f);
            for (int i = 0; i < 3; i++) { Pen q = c.at(0, .165f - .165f * i, 0); float r = i ? .031f : .040f; bool plug = i == 1 && rt; connector(q, r, i ? M_ALU : M_STEEL_DARK, M_RUBBER_BLACK, plug); if (!plug && i) dustCap(q.at(0, 0, r * .7f), r, i == 1 ? M_PLASTIC_RED : M_ANOD_ORANGE); placard(u.at(.005f, .180f - .165f * i, 0), .095f, .032f, {lab[i]}, WP); }
            for (int k = -1; k <= 1; k += 2) { c.mt(M_STEEL).at(0, k * .238f, 0).lathe({{.013f, 0}, {.013f, .006f}, {.009f, .009f}, {.009f, .060f}, {.003f, .078f}, {0, .079f}}, .001f, 22); handleU(u.at(T(-.125f + k * .086f, .015f, 0) * Rz(90)), .46f, .070f, .0075f, M_YELLOW_RAIL); }
            const char* fl[] = {"N2  24 MPa", "H2O"}; for (int i = 0; i < 2; i++) { Pen q = u.at(.145f, .130f - .245f * i, 0); q.mt(M_ALU).at(0, 0, .004f).plate(ngon(.062f, 8, 22.5f), .008f, .002f); quickCoupling(q.at(0, 0, .008f), .032f, i ? M_ANOD_BLUE : M_PLASTIC_GREEN); placard(u.at(.145f, .050f - .245f * i, 0), .110f, .030f, {fl[i]}, WP); if (i == (int)rt) dustCap(q.at(0, 0, .055f), .036f, M_ANOD_ORANGE); }
            placard(u.at(.080f, .262f, 0), .230f, .052f, {"UMBILICAL " + std::string(rt ? "1" : "2"), "MATE IN ORDER  PWR LAST"}, {M_PLASTIC_YELLOW}); strap(u, {{.055f, -.205f, .006f}, {.075f, -.235f, .030f}, {.120f, -.255f, .034f}, {.160f, -.262f, .006f}}, .016f, M_STRAP_GREY); for (vec2 v : {v2(.055f, -.205f), v2(.160f, -.262f)}) boltHex(u.at(v.x, v.y, .006f), .009f, M_BRASS);
            { Path p = spline({{-.090f, .015f + (rt ? -.165f : 0.f), .030f}, {-.040f, -.03f, .030f}, {-.020f, -.09f, .012f}, {-.008f, -.13f, .006f}}, 8); u.mt(M_STEEL).tube(p, .0018f, 6); } break; }
        case 270: {
            plate(M.white); t.mt(M_INK_BLACK).at(0, -.050f, 0).text("DOCK A", .120f, 0, .17f, .92f); t.mt(M_INK_BLACK).at(0, .080f, 0).text("LANTERN-4", .050f, 0, .16f); hazardBar(t.at(0, -.175f, 0), .50f, .040f, .055f, M_INK_YELLOW, M.stripe); dents.push_back({-.15f, -.05f, .06f, .016f}); dents.push_back({.24f, .12f, .035f, .008f}); scrape(s.at(T(-.13f, -.02f, 0) * Rz(63)), .30f, .020f, M.primer, M.bare, 14); break; }
        case 240: case 300: {   // relief valves and grounding strap
            plate(a == 240 ? M.orange : M.white); for (int k = -1; k <= 1; k += 2) { Pen q = s.at(k * .105f, .085f, 0); q.mt(M_ALU).lathe({{.058f, 0}, {.058f, .010f}, {.044f, .014f}, {.040f, .036f}, {.050f, .040f}, {.050f, .050f}, {.012f, .056f}, {0, .056f}}, .0018f, 40); boltsCircle(q.at(0, 0, .010f), .051f, 8, .005f, F_SOCKET); for (int i = 0; i < 10; i++) q.mt(M_STEEL_DARK).at(Rz(36.f * i) * T(.0405f, 0, .025f)).box(.003f, .012f, .016f, .001f); }
            handrail(s.at(0, -.10f, 0), .30f, .055f, .0155f); placard(t.at(0, -.170f, 0), .19f, .034f, {a == 240 ? "RELIEF VALVE 34 kPa" : "RELIEF VALVE 70 kPa"}, WP); warnTriangle(t.at(-.20f, -.165f, 0), .040f); if (a == 240) scrape(s.at(T(.10f, .19f, 0) * Rz(-12)), .28f, .018f, M.primer, M.bare, 21); break; }
        default: {   // 210, 330: two-part panel with an EVA socket and a replaced half
            Poly lo = bayPoly(.004f, -CH, -.006f), hi = bayPoly(.004f, .006f, CH); f.mt(M.white).at(0, 0, .010f).plate(lo, .012f, .003f); f.mt(a == 210 ? M_WHITE_EXT_OLD : M_ALU).at(0, 0, .010f).plate(hi, .012f, .003f); polyBolts(s, lo, .020f, .12f, .008f, F_PAN); polyBolts(s, hi, .020f, .12f, .008f, F_PAN);
            Pen q = s.at(0, .115f, 0); q.mt(M_ALU_DARK).lathe({{.060f, 0}, {.060f, .010f}, {.040f, .016f}, {.040f, .045f}, {.030f, .050f}, {.030f, .012f}, {0, .012f}}, .002f, 40); boltsCircle(q.at(0, 0, .010f), .051f, 6, .006f); for (int i = 0; i < 12; i++) q.mt(M_ALU_DARK).at(Rz(30.f * i) * T(.041f, 0, .031f)).box(.006f, .008f, .026f, .001f); t.mt(M_INK_BLACK).at(-.16f, lower ? -.115f : .115f, 0).text("EVA", .026f, 0); t.mt(M_INK_BLACK).at(.16f, lower ? -.115f : .115f, 0).text("SOCKET", .026f, 0);
            placard(t.at(0, .125f, 0), .22f, .060f, {a == 210 ? "GROUND BEFORE MATE" : "NO STEP", "SEE CARD 12"}, WP); tape(s.at(T(-.19f, -.07f, 0) * Rz(70)), .13f, .045f, M_TAPE_GREY, 3); break; }
        }
        {   // every bay: rib seams, earthing studs, tie-down loops, boot and glove scuffs low on the panel
            Poly pp = bayPoly(.004f); Pen e = f.at(0, 0, .016f); float yb = -CH + .030f; if (a != 0 && a != 180) { for (int q = -1; q <= 1; q += 2) { Pen k = e.at(q * .225f, yb + .012f, 0); if ((b + (q > 0)) % 3 == 0) { k.mt(M_BRASS).lathe({{.010f, 0}, {.010f, .004f}, {.005f, .006f}, {.005f, .016f}, {0, .016f}}, .0006f, 18); k.mt(M_INK_BLACK).at(0, .022f, 0).text("GND", .009f, 0); } else if ((b + (q > 0)) % 3 == 1) { k.mt(M_ALU_DARK).at(0, 0, .002f).plate(rrect(.046f, .022f, .005f), .004f, .001f); k.mt(M_STEEL).tube(fillet({{-.012f, 0, .004f}, {-.012f, 0, .020f}, {.012f, 0, .020f}, {.012f, 0, .004f}}, .008f, 5), .0028f, 10); } }
                if (a != 90 && a != 270 && a != 30 && a != 150) scrape(e.at(T(R.r(-.16f, .16f), yb + .060f, .0003f) * Rz(90 + R.r(-16, 16))), .16f, .020f, M.primer, M.bare, 500 + b); if (b % 3 == 0 && a != 90 && a != 270) scrape(e.at(T(R.r(-.2f, .2f), CH - .080f, .0003f) * Rz(90 + R.r(-20, 20))), .13f, .014f, M.primer, M.bare, 530 + b); if (b == 7 || b == 8 || b == 10 || b == 11) { for (int q = 0; q < 3; q++) { Pen c = e.at(-.17f + .17f * q, CH - .044f, 0); c.mt(q == b % 3 ? M_ALU : M_ALU_DARK).at(0, 0, .0030f).plate(rrect(.085f, .027f, .005f), .0050f, .0013f); screwSocket(c.at(-.034f, 0, .0055f), .0045f); screwSocket(c.at(.034f, 0, .0055f), .0045f); c.mt(M_STEEL).at(0, 0, .0055f).lathe({{.0100f, 0}, {.0100f, .003f}, {.0060f, .005f}, {.0060f, .010f}, {0, .010f}}, .0006f, 20); } } }
            for (int q = -1; q <= 1; q += 2) { vec2 p0 = pp[1], p1 = pp[4]; f.mt(M_GASKET).tube({{q * (p0.x + .012f), -CH + .02f, .003f}, {q * (p1.x + .012f), CH - .02f, .003f}}, .0055f, 8); }
        }
        bend(g, fm, .035f, coneMap((float)a, dents), 1);
    }
}

static void dockCollar(Scene& sc, const Pen& g, const DM& M) {
    g.mt(M_GREY_EXT).latheP(prof({{KI, -1.02f}, {KO - .05f, -1.02f}, {KO, -.97f}, {KO, KZ - .055f}, {KO - .030f, KZ - .012f}, {KO - .055f, KZ - .002f}, {KI + .010f, KZ - .002f}, {KI, KZ - .012f}}, .004f, true, 40, 3), 224);
    auto ann = [=](float a, std::vector<vec4> dents) { return [=](vec3 p) { float z = p.z; for (auto& d : dents) z -= d.w * expf(-(sqr(p.x - d.x) + sqr(p.y - d.y)) / (d.z * d.z)); float r0 = (KI + KO) * .5f - .002f, r = r0 + p.y, th = a * DEG - p.x / r0; float zz = KZ + z; if (r > KO - .050f) { float e = r - (KO - .050f); zz -= e * e * 8.f; } return v3(r * cosf(th), r * sinf(th), zz); }; };
    for (int k = 0; k < 12; k++) {   // sacrificial bumper pads with painted chevrons
        float a = 30 * k; float W = 1.81f * (30 - 5.6f) * DEG, H = .176f; Mesh fm; Pen f{&fm, {}, M.yellow}; std::vector<vec4> dents; Rng R(300 + k); bool bare = k == 7;
        f.mt(bare ? M_GREY_EXT : M.yellow).at(0, 0, .009f).plate(rrect(W, H, .016f), .018f, .005f);
        if (!bare) hazardBar(f.at(0, 0, .0182f), W - .016f, H - .016f, .150f, M_NONE, M.stripe);
        for (size_t i = 0; i < fm.M.size(); i++) if (fm.M[i] == M_NONE) fm.M[i] = 0xffff;
        { Mesh o; std::vector<uint32_t> I; std::vector<uint16_t> Mm; for (size_t t = 0; t < fm.M.size(); t++) if (fm.M[t] != 0xffff) { for (int q = 0; q < 3; q++) I.push_back(fm.I[3 * t + q]); Mm.push_back(fm.M[t]); } fm.I.swap(I); fm.M.swap(Mm); }
        for (int i = -1; i <= 1; i++) for (int s = -1; s <= 1; s += 2) { Pen q = f.at(i * W * .42f, s * H * .36f, .0184f); q.mt(M_STEEL_DARK).at(0, 0, .0004f).face(circle(.0115f, 18)); screwSocket(q.at(0, 0, -.004f), .0085f); }
        int nd = R.i(3) + (k == 9 || k == 3); for (int i = 0; i < nd; i++) dents.push_back({R.r(-.3f, .3f), R.r(-.02f, .10f), R.r(.025f, .06f), R.r(.005f, .013f)});
        int ns = 1 + R.i(3); for (int i = 0; i < ns; i++) scrape(f.at(T(R.r(-.26f, .26f), R.r(-.03f, .05f), .0186f) * Rz(R.r(-28, 28))), R.r(.10f, .30f), R.r(.008f, .022f), M.primer, M.bare, 40 + k * 7 + i);
        if (bare) f.mt(M_INK_WHITE).at(Rz(180) * T(0, 0, .018f)).text("PAD 8  REPLACED", .040f, 0);
        bend(g, fm, .035f, ann(a, dents), true);
    }
    for (int k = 0; k < 12; k++) { Pen q = up(g, 15 + 30 * k, 1.803f, KZ); q.mt(M.blackPaint).at(0, 0, .004f).plate(rrect(.158f, .172f, .012f), .008f, .002f); }
    // rim: circumferential grab rails, ribs, wiring conduit, panel joints
    for (int k = 0; k < 24; k++) { Pen q = g.at(Rz(7.5f + 15 * k) * T(KO, 0, -.79f) * Ry(90)); q.mt(M_ALU_DARK).at(0, 0, .003f).plate(rrect(.34f, .040f, .006f), .010f, .002f); for (int s = -1; s <= 1; s += 2) boltHex(q.at(s * .145f, 0, .008f), .009f); }
    for (int k = 0; k < 8; k++) { if (k == 2) continue; Mesh fm; Pen f{&fm, {}, 0}; handrail(f, .92f, .075f, .0175f); bend(g, fm, .04f, onCyl(KO, 22.5f + 45 * k, -.86f)); }
    { Path p; for (int i = 0; i < 120; i++) { float a = i * 3 * DEG; p.push_back({(KO + .020f) * cosf(a), (KO + .020f) * sinf(a), -.675f}); } g.mt(M_CABLE_GREY).tube(p, .014f, 12, true); g.mt(M_COPPER).tube([&] { Path q = p; for (auto& v : q) v.z = -.710f; return q; }(), .009f, 10, true); for (int i = 0; i < 48; i++) g.at(Rz(i * 7.5f + 3.7f) * T(KO, 0, -.692f) * Ry(90)).mt(M_STEEL).at(0, 0, .018f).box(.066f, .016f, .038f, .004f); }
    // floodlights and sign board
    for (int k = 0; k < 4; k++) floodlight(g.at(Rz(45 + 90 * k) * T(KO - .004f, 0, -.93f) * xf_cols({0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 0}) * Rx(180)), .085f, 14, M_LED_OFF, M_WHITE_EXT);
    { Pen s = g.at(0, 2.115f, -.66f); float W = 1.26f, H = .33f; s.mt(M.yellow).plate(chamferRect(W, H, .03f), .014f, .004f); s.mt(M_ALU_DARK).at(0, 0, -.018f).plate(chamferRect(W * .96f, H * .86f, .03f), .018f, .003f); for (int i = 0; i < 3; i++) for (int q = -1; q <= 1; q += 2) screwPan(s.at((i - 1) * W * .46f, q * H * .40f, .007f), .012f);
        for (int q = -1; q <= 1; q += 2) { s.mt(M_ALU).at(0, q * .085f, -.034f).box(W * .88f, .045f, .018f, .004f); for (int i = 0; i < 9; i++) rivet(s.at(T((i - 4) * W * .105f, q * .085f, -.043f) * Rx(180)), .009f); }
        Pen k = s.mt(M_INK_BLACK).at(0, 0, .0072f); k.at(-.075f, .012f, 0).text("DOCK A", .200f, 0, .18f, .95f); warnTriangle(s.at(.535f, .035f, .0072f), .125f); hazardBar(s.at(0, -.133f, .0072f), 1.15f, .028f, .06f, M_INK_YELLOW, M_INK_BLACK); scrape(s.at(T(.30f, -.06f, .0072f) * Rz(33)), .30f, .012f, M.primer, M.bare, 77);
        for (int i = -1; i <= 1; i += 2) { Pen q = g; q.mt(M_ALU_DARK).bar({i * .42f, 1.86f, -.70f}, {i * .42f, 2.24f, -.70f}, .045f, .030f, .004f, {0, 0, 1}); q.mt(M_ALU_DARK).bar({i * .42f, 2.16f, -.71f}, {i * .42f, 1.87f, -.93f}, .028f, .020f, .003f, {0, 0, 1}); Pen b = q.at(T(i * .42f, sqrtf(KO * KO - .42f * .42f), -.72f) * Rz(-i * 12.6f) * Rx(-90)); b.mt(M_ALU_DARK).at(0, 0, .004f).plate(rrect(.12f, .15f, .012f), .014f, .003f); for (int j = 0; j < 4; j++) boltHex(b.at((j & 1 ? 1 : -1) * .042f, (j & 2 ? 1 : -1) * .056f, .011f), .009f); } }
}

static void dockRear(Scene& sc, const Pen& g, const DM& M) {   // vestibule barrel back to the core module
    float R = 1.62f; g.mt(M_DARK_EXT).latheP(prof({{1.60f, -3.95f}, {R, -3.95f}, {R, -1.0f}, {1.60f, -1.0f}}, .004f, false), 160);
    g.mt(M_ALU).latheP(prof({{1.60f, -4.0f}, {1.95f, -4.0f}, {1.95f, -3.93f}, {1.93f, -3.91f}, {1.72f, -3.91f}, {1.67f, -3.86f}, {R, -3.84f}}, .005f, false), 192); boltsCircle(g.at(0, 0, -3.91f), 1.86f, 48, .020f, F_HEX);
    for (int k = 0; k < 16; k++) g.at(Rz(22.5f * k + 11)).mt(M_WHITE_EXT).at(SIDE).plate({{1.62f, -3.91f}, {1.90f, -3.91f}, {1.90f, -3.88f}, {1.68f, -3.62f}, {1.62f, -3.62f}}, .018f, .004f);
    for (float z : {-1.07f, -2.02f, -2.96f}) { g.mt(M_ALU_DARK).latheP(prof({{R, z - .030f}, {R + .050f, z - .030f}, {R + .050f, z + .030f}, {R, z + .030f}}, .005f, false), 160); for (int i = 0; i < 60; i++) rivet(g.at(Rz(6.f * i) * T(R + .050f, 0, z) * Ry(90)), .014f, M_ALU); }
    Rng r(71); const int N = 10; float arc = TAU * R / N;
    for (int row = 0; row < 3; row++) for (int k = 0; k < N; k++) {
        float a = 36.f * k, z = -1.545f - .945f * row, L = row == 2 ? .80f : .86f; if (row == 2) z = -3.40f; bool right = cosf(a * DEG) > 0; float sx = right ? -1.f : 1.f;
        Mesh fm; Pen f{&fm, {}, M_WHITE_EXT}; float W = L - .02f, H = arc - .03f; int kind = (int)(hash2(row * 17 + 3, k) % 9);
        bool stencil = (a == 0 || a == 180) && row < 2; if (stencil) kind = 10; if (row == 1 && (k == 2 || k == 3)) kind = 7;
        if (kind == 7 || kind == 3) {   // foil blanket, laced down with grommets
            int mt = kind == 7 ? M.foilG : M.foilS; f.mt(mt).patch(120, 120, [=](float u, float v) { float x = (u - .5f) * W, y = (v - .5f) * H, e = fminf2(fminf2(u, 1 - u) * W, fminf2(v, 1 - v) * H); float puff = .030f * (1 - expf(-e * 14)); float px = .5f - fabsf(fractf(x / .29f) - .5f), py = .5f - fabsf(fractf(y / .33f) - .5f); puff *= .45f + .75f * sqrtf(fminf2(px, py) * 2); vec3 w3 = v3(x * 3.1f, y * 3.1f, k * 3.1f + row); float wx = x + .08f * gnoise(w3), wy = y + .08f * gnoise(w3 + v3(9.f)); auto ridge = [&](float fr, float an, float s) { vec2 q = v2(wx * cosf(an) + wy * sinf(an), wy * cosf(an) - wx * sinf(an)); float n = 1.f - fabsf(gnoise(v3(q.x * fr, q.y * fr * .45f, s))) * 2.6f; return fmaxf2(0.f, n); }; float cr = .55f * sqr(ridge(5.f, .5f, k * 1.7f)) + .35f * sqr(ridge(11.f, 2.0f, k * 2.3f + 5)) + .16f * ridge(24.f, 1.2f, k * .9f); return v3(x, y, .006f + puff + (.020f * cr + .008f * gnoise(v3(x * 4, y * 4, k * 5.f))) * saturate(e * 18.f)); }, {W, H});     /* big slack folds, sharp creases of three sizes */
            for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) if (i == 0 || j == 0 || i == 3 || j == 3) f.mt(M_ALU).at(-W * .46f + W * .92f * i / 3, -H * .46f + H * .92f * j / 3, .012f).ring(.016f, .006f, .006f, .001f, 16);
        } else {
            int mt = kind == 5 ? M_GREY_EXT : (kind == 1 ? M_WHITE_EXT_OLD : M_WHITE_EXT); f.mt(mt).at(0, 0, .012f).plate(rrect(W, H, .025f), .016f, .004f); boltsRect(f.at(0, 0, .020f), W, H, .030f, .16f, .010f, F_PAN); Pen s = f.at(0, 0, .020f);
            if (kind == 5) { ventGrille(s.at(-.05f, .16f, 0), .50f, .36f, 14); handrail(s.at(0, -.22f, 0), .56f, .07f, .0175f); }
            if (kind == 2 || kind == 8) { s.mt(M_ALU).at(0, 0, .004f).plate(rrect(.46f, .56f, .03f), .008f, .002f); boltsRect(s.at(0, 0, .008f), .46f, .56f, .025f, .13f, .008f, F_SOCKET); s.mt(M_WHITE_EXT).at(0, 0, .012f).plate(rrect(.36f, .46f, .02f), .010f, .003f); placard(s.at(0, .10f, .017f), .20f, .07f, {"ACCESS B" + std::to_string(row * N + k), "TORQUE 14 N·m"}, WP); handleU(s.at(0, -.12f, .017f), .16f, .05f, .008f); }
            if (kind == 4) { handrail(s.at(0, .20f, 0), .62f, .07f, .0175f); handrail(s.at(0, -.20f, 0), .62f, .07f, .0175f); s.mt(M_INK_BLACK).text("HAND HOLD", .04f, 0); }
            if (kind == 0 || kind == 6) { Pen q = s.at(.1f, 0, 0); q.mt(M_GREY_EXT).at(0, 0, .055f).box(.34f, .42f, .11f, .012f, 2); boltsRect(q.at(0, 0, .11f), .34f, .42f, .025f, .11f, .007f, F_PAN); connector(q.at(T(-.17f, .10f, .055f) * Ry(-90)), .024f); connector(q.at(T(-.17f, -.02f, .055f) * Ry(-90)), .020f); placard(q.at(0, .08f, .11f), .19f, .06f, {kind ? "JUNCTION J3" : "HEATER BUS 2"}, WP); s.mt(M_CABLE_BLACK).tube(fillet({{-.155f, .10f, .055f}, {-.24f, .10f, .055f}, {-.24f, .30f, .03f}, {-.24f, .46f, .03f}}, .05f, 6), .012f, 12); }
            if (stencil) { if (row == 0) s.mt(M_INK_BLACK).text("DOCK A", .160f, 0, .18f); else { s.mt(M_INK_BLACK).at(0, .12f, 0).text("LANTERN-4", .098f, 0, .17f); hazardBar(s.at(0, -.18f, 0), .70f, .09f, .11f, M_INK_YELLOW, M.stripe); } }
        }
        bend(g, fm, .06f, alongCyl(R, a, z, sx), 2);
    }
    // cable and pipe runs along the barrel in the joints between panels
    for (int k : {1, 4, 6, 9}) { float a = 36.f * k + 18; Pen q = g.at(Rz(a) * T(R, 0, 0) * Ry(90)); (void)q; auto at = [&](float off, float h, float z) { float t = a * DEG + off / R; return v3((R + h) * cosf(t), (R + h) * sinf(t), z); }; loom(g, {at(0, .065f, -1.03f), at(.004f, .07f, -1.9f), at(-.004f, .068f, -2.9f), at(0, .066f, -3.6f), at(0, .10f, -3.88f)}, 7, .011f, {M_CABLE_BLACK, M_CABLE_WHITE, M_CABLE_GREY}, .32f, k); }
}

static int dockMain(Scene& sc, const DM& M) {
    int id = sc.mesh("dock_main"); Pen g = sc.pen(id); dockStructure(sc, g, M); dockBays(sc, g, M);
    ringRub(g.at(0, 0, HZ), .930f, HO - .010f, 90, M.bare, M_INK_GREY, 25); ringRub(g, (RI + RO) * .5f + .018f, RO - .014f, 70, M.bare, M_INK_GREY, 26);     // tracks where visiting rings have sat
    captureRing(g, 30, true); ringRub(g.at(0, 0, HZ), HI + .012f, .843f, 46, M.bare, M.rubber, 3); ringRub(g.at(0, 0, HZ), .875f, .895f, 26, M.bare, M.rubber, 4); ringRub(g.at(0, 0, HZ), .927f, HO - .007f, 70, M.bare, M.rubber, 5); ringRub(g, RI + .011f, (RI + RO) * .5f - .015f, 44, M.bare, M.rubber, 6); ringRub(g, (RI + RO) * .5f + .015f, RO - .011f, 60, M.bare, M.rubber, 7);
    hatchFace(g.at(0, 0, -.52f), M);
    g.mt(M_GASKET).at(0, 0, -.512f).torus(.482f, .010f, 128, 10);
    for (int i = 0; i < 8; i++) { Pen q = g.at(Rz(45.f * i + 22.5f) * T(.500f, 0, -.445f) * Ry(-90)); q.mt(M_ALU_DARK).at(0, 0, .004f).plate(rrect(.075f, .05f, .008f), .008f, .002f); q.mt(M_STEEL).at(T(-.024f, 0, .016f) * Rx(90)).cyl(.0105f, .032f, .0015f, 18); q.mt(M_ALU_DARK).at(-.012f, -.021f, .012f).box(.044f, .006f, .022f, .002f); q.mt(M_ALU_DARK).at(-.012f, .021f, .012f).box(.044f, .006f, .022f, .002f); screwSocket(q.at(.026f, 0, .008f), .006f); }
    // strut lugs on the ring and in the well
    float sr = .690f; for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) { float ar = 90 + 120 * k + s * 7, ab = 90 + 120 * k + s * 52; clevis(g.at(Rz(ab - 90 - s * 40) * T(0, 0, 0)).at(Rz(s * 40.f)).at(T(0, sr, -.460f) * Rz(-s * 60.f)), .034f); Pen q = rad(g, ar, .628f, -.062f); q.mt(M_TITANIUM).at(0, 0, -.010f).box(.050f, .062f, .022f, .004f); }
    // latch placards on the deck; upright from the pilot's seat
    for (int k = 0; k < 12; k++) { float a = 75 - 30 * k; float al = a - 11.0f; Pen q = up(g, al, 1.052f, DZ); float aa = fmodf(al + 720, 360); if (aa > 180) q = q.at(Rz(180)); if (k == 11) placard(up(g, 98.3f, 1.050f, DZ), .078f, .056f, {"CAPTURE", "LATCH 12"}, WP); else placard(q, .200f, .046f, {"CAPTURE LATCH " + std::to_string(k + 1)}, {k == 4 ? M_PLASTIC_YELLOW : M_PLASTIC_WHITE}); Pen c = up(g, a + 9.6f, 1.015f, DZ); connector(c, .013f, M_ALU, M_RUBBER_BLACK, true); }
    // latch motor leads: from each gearbox plug to its deck socket
    for (int k = 0; k < 12; k++) { Pen l = g.at(Rz(75 - 30 * k) * T(HO, 0, DZ)); auto c = v3(1.015f * cosf(9.6f * DEG) - HO, 1.015f * sinf(9.6f * DEG), .058f); l.mt(M_CABLE_BLACK).tube(spline({{.180f, .192f, .044f}, {.180f, .208f, .046f}, {.150f, .220f, .075f}, {c.x + .03f, c.y + .010f, .098f}, {c.x + .002f, c.y, .088f}, {c.x, c.y, .054f}}, 8), .0052f, 10); }
    calmMetal(sc, *g.m); return id;
}
void buildDockPort(Scene& sc, const Xf& root) {
    Xf d = root * D2X; DM M = dockMats(sc); sc.add(dockMain(sc, M), d, 1.f, "dock_main");
    int c = sc.mesh("dock_collar"); dockCollar(sc, sc.pen(c), M); calmMetal(sc, sc.meshes[c]); sc.add(c, d, 2.f, "dock_collar"); int b = sc.mesh("dock_rear"); dockRear(sc, sc.pen(b), M); calmMetal(sc, sc.meshes[b]); sc.add(b, d, 3.f, "dock_rear");
    int st = sc.mesh("dock_strut"); float rr = .628f, rz = -.088f, br = .690f, bz = -.426f; attenuator(sc.pen(st), strutLen(rr, rz, br, bz)); attenuatorSet(sc, d, st, 90, rr, rz, br, bz);
    { int b0 = latchBase(sc, true), b1 = latchBase(sc, false), h0 = hookMesh(sc, M.hook, M.bare), h1 = hookMesh(sc, M_TITANIUM, M.bare), lk = linkMesh(sc), cr = crankMesh(sc); for (int k = 0; k < 12; k++) { std::string n = std::to_string(k); Xf h = d * latchHome(k); sc.add(k == 9 ? b1 : b0, h, 11.f + k); sc.add(k == 4 ? h1 : h0, h, 51.f + k, "dock_hook_" + n); sc.add(lk, h, 71.f + k, "dock_link_" + n); sc.add(tagMesh(sc, k + 1, sinf((75 - 30 * k) * DEG) > .1f), h, 81.f + k, "dock_tag_" + n); sc.add(cr, h, 91.f + k, "dock_crank_" + n); } poseDock(sc, 0); }
    sc.add(targetMesh(sc), d * T(0, 1.072f, DZ), 5.f, "dock_target");
    int w = lightMesh(sc, M_LAMP_COLD, M.dimC), am = lightMesh(sc, M_LAMP_AMBER, M.dimA); for (int k = 0; k < 12; k++) { float a = 75 - 30 * k; sc.add(k % 3 == 1 ? w : am, d * Rz(a - 90) * T(0, 1.803f, KZ + .008f), 31.f + k, "dock_light_" + std::to_string(k)); }
}
static void showLamps(Scene& sc);
static void aPort(Scene& sc) { buildDockPort(sc, Xf{}); showLamps(sc); }
static void aLatch(Scene& sc) {   // three latches on a length of hard ring and deck: closed, half way, open
    DM M = dockMats(sc); for (int i = 0; i < 3; i++) { Xf x = T(0, (i - 1) * .40f, 0); LatchPose p = latchPose(1.f - .5f * i); sc.add(latchBase(sc, i != 2), x, 3.f * i); sc.add(hookMesh(sc, i == 2 ? M_TITANIUM : M.hook, M.bare), x * p.hook, 5.f + i); sc.add(tagMesh(sc, i + 3), x * p.hook, 6.f + i); sc.add(linkMesh(sc), x * p.link, 7.f + i); sc.add(crankMesh(sc), x * p.crank, 9.f + i); }
    int m = sc.mesh("ring"); Pen g = sc.pen(m); g.mt(M.blackPaint).at(.105f, 0, -.008f).box(.33f, 1.24f, .016f, .004f); g.mt(M_ALU).at(Rx(90)).plate({{-.16f, -.05f}, {-.025f, -.05f}, {-.025f, -.004f}, {0, .008f}, {0, .114f}, {-.006f, .120f}, {-.035f, .120f}, {-.035f, .104f}, {-.063f, .104f}, {-.063f, .120f}, {-.087f, .120f}, {-.087f, .104f}, {-.115f, .104f}, {-.115f, .120f}, {-.154f, .120f}, {-.16f, .114f}}, 1.24f, .0028f);
    for (int s : {0, 1}) { std::vector<vec2> d; for (int i = 0; i <= 14; i++) { float a = PI * i / 14; d.push_back({.0118f * cosf(a), .0165f * sinf(a)}); } d.push_back({-.0125f, -.006f}); d.push_back({.0125f, -.006f}); g.mt(M_GASKET).sweep({{-.049f - .052f * s, -.62f, .110f}, {-.049f - .052f * s, .62f, .110f}}, prof(d, 0, true, 40), false, {0, 0, 1}); }
    for (int i = -6; i <= 6; i++) for (float x : {-.018f, -.138f}) if (abs(i) % 3 || x < -.1f) screwSocket(g.at(x, i * .095f, .1185f), .0075f); for (int i = -5; i <= 5; i++) { boltHex(g.at(.240f, i * .115f, 0), .0105f); if (i & 1) g.mt(M_ALU_DARK).at(-.004f + .006f, i * .105f, .052f).box(.012f, .034f, .062f, .003f); if (i & 1) { Pen s = g.at(T(.008f, i * .105f, .052f) * Ry(90)); s.mt(M_RUBBER_BLACK).at(0, 0, .0010f).plate(rrect(.030f, .024f, .003f), .0040f, .0010f); for (int e = 0; e < 4; e++) s.mt(M_RUBBER_BLACK).at(-.0105f + .007f * e, 0, .0032f).box(.0026f, .022f, .0016f, .0004f); for (int e = -1; e <= 1; e += 2) screwSocket(s.at(e * .0235f, 0, 0), .0042f); nick(s.at(T(.004f, .003f, .0043f) * Rz(70)), .016f, .0010f, M_INK_GREY); } }
    for (int i = 0; i < 3; i++) { float y = (i - 1) * .40f; placard(g.at(T(.150f, y - .130f, 0) * Rz(90)), .072f, .070f, {"CAPTURE", "LATCH " + std::to_string(i + 3)}, {i == 1 ? M_PLASTIC_YELLOW : M_PLASTIC_WHITE}); if (i < 2) { connector(g.at(.052f, y + .205f, 0), .012f, M_ALU, M_RUBBER_BLACK, true); g.mt(M_CABLE_BLACK).tube(spline({{.180f, y + .192f, .044f}, {.178f, y + .212f, .050f}, {.140f, y + .222f, .075f}, {.090f, y + .216f, .090f}, {.058f, y + .206f, .080f}, {.052f, y + .205f, .050f}}, 8), .0050f, 10); } }
    for (int i = 0; i < 9; i++) for (float x : {-.0175f, -.137f}) scrape(g.at(T(x, -.52f + .13f * i, .1201f) * Rz(90)), .16f, .007f, M.bare, i % 3 ? M.bare : M_INK_GREY, 80 + i);
    {   // a length of the tug's lip clamped by the shut latch, with its steel pad
        g.mt(M_ALU).at(T(0, -.40f, 0) * Rx(90)).plate({{-.118f, .1215f}, {-.030f, .1215f}, {-.0265f, .1250f}, {-.0265f, .1365f}, {-.031f, .1405f}, {-.098f, .1492f}, {-.134f, .1650f}, {-.152f, .1850f}, {-.160f, .1850f}, {-.160f, .1500f}, {-.148f, .1360f}, {-.120f, .1355f}}, .30f, .0022f); Pen q = g.at(T(0, -.40f, 0) * frame({-.0720f, 0, .1463f}, {.131f, 0, .991f}, {1, 0, 0})); q.mt(M_STEEL).at(0, 0, .0012f).plate(rrect(.100f, .058f, .008f), .0032f, .0012f); for (int s = -1; s <= 1; s += 2) { screwSocket(q.at(s * .042f, .018f, .0026f), .0045f); q.mt(M_INK_ORANGE).at(s * .066f, 0, .0008f).face(rrect(.014f, .052f, .002f)); } g.mt(M_INK_BLACK).at(T(-.0264f, -.40f, .1308f) * Ry(90) * Rz(90)).text("TUG LIP", .0085f, 0, .17f); }
    g.mt(M_INK_WHITE).at(T(.212f, 0, .0003f) * Rz(90)).text("KEEP HANDS CLEAR", .020f, 0); hazardBar(g.at(T(.262f, 0, 0) * Rz(90)), 1.22f, .016f, .05f, M_INK_YELLOW, M_INK_BLACK);
    calmMetal(sc, *g.m); sc.add(m, Xf{});
}
static void aTarget(Scene& sc) { sc.add(targetMesh(sc), D2X); }
static void showLamps(Scene& sc) { for (auto& n : sc.names) if (n.first.rfind("dock_light_", 0) == 0) sc.inst[n.second].emit = .055f; }     // survey exposure is 20 times the film's daylight exposure
static void aLight(Scene& sc) { sc.inst[sc.add(lightMesh(sc, M_LAMP_AMBER, 0), D2X * T(-.1f, 0, 0))].emit = .048f; sc.inst[sc.add(lightMesh(sc, M_LAMP_COLD, 0), D2X * T(.1f, 0, 0))].emit = .034f; }
static void aMated(Scene& sc) { buildDockPort(sc, Xf{}); poseDock(sc, 1); showLamps(sc); buildTugExterior(sc, T(TUG_PROBE_X, 0, -TUG_PROBE_Z) * Rz(180)); }
REGISTER_ASSET("ext/dock_with_tug", aMated)
REGISTER_ASSET("ext/dock_port", aPort)
REGISTER_ASSET("ext/dock_latch", aLatch)
REGISTER_ASSET("ext/dock_target", aTarget)
REGISTER_ASSET("ext/dock_light", aLight)
