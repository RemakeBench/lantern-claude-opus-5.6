// UNIT 4: neck, head with the two lamp eyes and their glare hoods, five-joint arm, soft gripper, mist nozzle and the flexible dress.
// Rig conventions are documented at the top of robot.cpp.
#include <algorithm>
#include "modules.h"
namespace bot {
extern const float NX = .165f, ZP = .093f, AX = -.012f, AY = -.066f, ZS = .062f, L1 = .300f, L2 = .345f, WX = .031f, YF = .024f, YU = -.032f, W0 = 124.f;
extern const vec3 NOZZLE = {.1600f, .0245f, 0};
extern const vec3 EYE = {.045f, .058f, .0600f};
struct Mats { int track, white, white2, yellow, hdpe, soilInk, tideInk, greenInk, eye, eyeRing, waterWin, dark, liner, whiteLow, yellowLow, whiteS, yellowS, silicone, pad, mud, worn, dust[3], oil, inkB, inkW, eyeBead, enW, enWL, enY, enW2, chip, bare, aluD, bowl, padS, pin, hose, frame, lens, castW, castY; };
using Map = std::function<vec3(vec3)>;
void wrapTo(const Pen& g, Mesh m, const Map& f, float tol = .00005f, float maxLen = .05f);
void enamel(Mesh& m, const Mats& M, const std::function<float(vec3, vec3)>& field, const std::function<float(vec3)>& knocks, float maxLen = .007f);
void chip(const Pen& g, const Mats& M, vec2 c, float r, float deg, float stretch, uint32_t seed, vec4 box);
static float soft(vec3 p, float f, float s) { return .5f + .5f * clampf(1.5f * gnoise(p * f + v3(s, s * 1.7f, -s)), -1.f, 1.f); }
void spray(const Pen& g, vec2 c, float deg, float len, float spreadDeg, int n, float dmax, uint32_t seed, int mat);
extern const float DECK;
struct ArmFrames { Xf neck, head, turret, upper, fore, wrist, hand; };

static Pen fwd(const Pen& g, float x, float y, float z) { return g.at(frame({x, y, z}, {1, 0, 0})); }
static Pen back(const Pen& g, float x, float y, float z) { return g.at(frame({x, y, z}, {-1, 0, 0})); }
static Pen lat(const Pen& g, float x, float y, float z, int side) { return g.at(frame({x, y, z}, {0, (float)side, 0})); }
static float sdCan(vec3 p, float R, float x0, float x1, float rb, float rf) { float mid = (x0 + x1) * .5f, hx = (x1 - x0) * .5f, px = p.x - mid, rd = px < 0 ? rb : rf, r = sqrtf(p.y * p.y + p.z * p.z); vec2 d = {r - R + rd, fabsf(px) - hx + rd}; return fminf2(fmaxf2(d.x, d.y), 0.f) + length(v2(fmaxf2(d.x, 0), fmaxf2(d.y, 0))) - rd; }
static vec2 planar(vec3 p, vec3 n) { vec3 a = vabs(n); return a.z >= a.x && a.z >= a.y ? v2(p.x, p.y) : (a.y >= a.x ? v2(p.z, p.x) : v2(p.y, p.z)); }
static float curvEdge(const std::function<float(vec3)>& f, vec3 p, float h, float lo, float hi) { float l = -6 * f(p); for (int k = 0; k < 3; k++) { vec3 e = v3(0); e[k] = h; l += f(p + e) + f(p - e); } return smoothstep(lo, hi, l / (h * h)); }

// ================================================================ neck
int neckMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_neck"); Pen g = sc.pen(id, M_ALU_DARK);
    g.lathe({{0, .0020f}, {.0322f, .0020f}, {.0322f, .0095f}, {.0285f, .0115f}, {.0240f, .0115f}}, .0010f, 72);
    boltsCircle(g.at(0, 0, .0112f), .0288f, 6, .0022f, F_SOCKET);
    { std::vector<vec2> p; int n = 5; float z0 = .0105f, z1 = ZP - .0285f; for (int i = 0; i <= n * 8; i++) { float t = (float)i / (n * 8), a = t * n * TAU; p.push_back({.0232f + .0032f * (-cosf(a)) - .0015f * t, lerp(z0, z1, t)}); } g.mt(M_RUBBER_BLACK).lathe(p, 0, 64); }
    g.at(0, 0, ZP - .0265f).cyl(.0245f, .0050f, .0012f, 64); g.mt(M_STEEL).at(0, 0, ZP - .0288f).ring(.0236f, .0205f, .0016f, .0004f, 48);
    // clevis with the pitch pin; pitch motor on the right
    for (int s = -1; s <= 1; s += 2) { Poly o = {{-.0170f, -.0260f}, {.0170f, -.0260f}}; for (int i = 0; i <= 14; i++) { float a = (-8 + 196.f * i / 14) * DEG; o.push_back(v2(cosf(a), sinf(a)) * .0130f); } Pen l = lat(g, 0, s * .0168f, ZP, s); l.plate(o, .0062f, .0012f); l.at(0, 0, .0040f).cyl(.0088f, .0030f, .0008f, 32); if (s > 0) boltHex(l.at(0, 0, .0054f), .0042f); else { l.mt(M_STEEL_DARK).lathe({{.0125f, .0036f}, {.0125f, .0180f}, {.0112f, .0196f}, {0, .0196f}}, .0010f, 40); l.mt(M_ALU_DARK).at(0, 0, .0100f).ring(.0134f, .0120f, .0022f, .0004f, 40); l.mt(M_INK_WHITE).at(0, 0, .0196f).text("P2", .0070f, 0, .16f); } }
    g.mt(M_STEEL).at(T(0, 0, ZP) * Rx(90)).cyl(.0045f, .0400f, .0004f, 20); g.mt(M_STEEL_DARK).at(0, 0, ZP - .0200f).box(.0300f, .0268f, .0085f, .0014f); for (int s = -1; s <= 1; s += 2) screwSocket(fwd(g, .0150f, s * .0080f, ZP - .0200f), .0022f);
    // yaw stop tab and index mark
    g.mt(M_INK_WHITE).at(T(.0304f, 0, .0106f) * Ry(60)).face(rrect(.0030f, .0008f, 0));
    return id;
}

// ================================================================ head
int headMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_head"); Pen g = sc.pen(id, M.whiteLow); const vec3 E = EYE;
    auto two = [&](vec3 p, float R, float x0, float x1, float rb, float rf) { vec3 q = p; q.y = fabsf(p.y) - E.y; q.z -= E.z; return sdCan(q, R, x0, x1, rb, rf); };
    // rear casting: two lamp cans grown together with a waist, vent slots, access flats
    std::function<float(vec3)> rear = [&](vec3 p) {
        float d = two(p, .0475f, -.053f, .060f, .0225f, .002f); d = smin(d, sdBox(p - v3(-.006f, 0, E.z - .001f), v3(.0445f, .056f, .0420f), .020f), .014f);
        d = smax(d, -fmaxf2(fabsf(p.x + .0285f) - .0010f, -(d + .0019f)), .0007f);                                             // joint between the rear cap and the barrel of the housing
        d = smax(d, p.x - .0110f, .0016f);
        d = smax(d, -sdBox(p - v3(-.0530f, 0, E.z + .0030f), v3(.0085f, .0215f, .0235f), .0020f), .0010f);                   // opening behind the service cover
        d = smax(d, -sdCyl(p - v3(-.026f, 0, E.z + .0440f), .0105f, .0085f, .001f), .0015f);   // antenna seat
        return d; };
    sdfMesh(*g.m, g.xf, {-.060f, -.110f, .006f}, {.014f, .110f, .114f}, .00125f, rear, [&](vec3 p, vec3 n) { return SdfAttr{planar(p, n), {curvEdge(rear, p, .0022f, 170, 420), 0}, M.whiteLow}; }, 1.4f);
    std::function<float(vec3)> front = [&](vec3 p) {
        float d = two(p, .0445f, -.02f, .0450f, .002f, .0040f); d = smin(d, sdBox(p - v3(.012f, 0, E.z - .001f), v3(.0290f, .056f, .0390f), .007f), .012f); d = smax(d, .0132f - p.x, .0012f);
        vec3 q = p; q.y = fabsf(p.y) - E.y; q.z -= E.z; d = smax(d, .0402f - sqrtf(q.y * q.y + q.z * q.z), .0010f); return d; };
    sdfMesh(*g.m, g.xf, {.011f, -.106f, .010f}, {.048f, .106f, .110f}, .00115f, front, [&](vec3 p, vec3 n) { return SdfAttr{planar(p, n), {curvEdge(front, p, .0022f, 170, 420), 0}, M.whiteLow}; }, 1.4f);
    // dark core and seal in the parting gap
    { std::function<float(vec3)> core = [&](vec3 p) { float d = two(p, .0428f, -.045f, .036f, .015f, .002f); d = smin(d, sdBox(p - v3(-.004f, 0, E.z - .001f), v3(.038f, .052f, .0370f), .012f), .012f); return d; };
      auto cut = [&, core](vec3 p) { vec3 q = p; q.y = fabsf(p.y) - E.y; q.z -= E.z; float cyl = fmaxf2(sqrtf(q.y * q.y + q.z * q.z) - .0408f, .0160f - p.x); return fmaxf2(core(p), -cyl); };
      sdfMesh(*g.m, g.xf, {-.050f, -.106f, .010f}, {.040f, .106f, .110f}, .0025f, cut, [&](vec3 p, vec3) { return SdfAttr{{p.y, p.z}, {0, 0}, M.liner}; }, 1.5f); }

    for (int s = -1; s <= 1; s += 2) {
        Pen e = fwd(g, E.x, s * E.y, E.z);   // eye frame: z forward, x = +Y, y up
        int bez = s > 0 ? (int)M_ALU_DARK : (int)M_ALU;                           // right bezel was replaced with an unanodised one
        e.mt(bez).lathe({{.0398f, -.0120f}, {.0398f, .0002f}, {.0428f, .0002f}, {.0428f, .0030f}, {.0402f, .0044f}, {.0402f, .0098f}, {.0384f, .0122f}, {.0346f, .0122f}, {.0322f, .0086f}, {.0322f, -.0010f}}, .0008f, 96);
        { int n = 60; for (int i = 0; i < n; i++) e.mt(bez).at(Rz(i * 360.f / n) * T(.0402f, 0, .0071f)).box(.0012f, .0020f, .0042f, .0005f); }
        for (int i = 0; i < 3; i++) screwSocket(e.at(Rz(i * 120.f + 30) * T(.0367f, 0, .0112f)), .0017f);
        e.mt(M_GASKET).at(0, 0, .0078f).torus(.0320f, .0009f, 72, 8);
        // reflector: faceted parabola down to the emitter board
        e.mt(M.bowl).patch(32 * 6, 7 * 7, [](float u, float v) { // stepped reflector: 32 flutes x 7 rings
            float ring = fminf2(6.f, floorf(v * 7)), fv = v * 7 - ring, fu = fractf(u * 32), r = lerp(.0112f, .0315f, v), a = u * TAU; float z = -.0225f + .0265f * (r * r - .0112f * .0112f) / (.0315f * .0315f - .0112f * .0112f); float pil = 4 * fu * (1 - fu) * powf(4 * fv * (1 - fv), .6f); z += .00055f * pil; r -= .00040f * pil; return v3(r * cosf(a), r * sinf(a), z); }, {.19f, .035f}, true);
        // bulb shield on three legs hides the emitter from the front, so the lamp reads as reflector and not as a white disc
        { Pen q = e; q.mt(M_ALU_DARK).lathe({{0, -.0108f}, {.0050f, -.0108f}, {.0058f, -.0098f}, {.0056f, -.0082f}, {.0040f, -.0070f}, {0, -.0066f}}, .0004f, 40); q.mt(M_STEEL).at(0, 0, -.0066f).ellipsoid({.0022f, .0022f, .0009f}, 20); for (int i = 0; i < 3; i++) { Pen l = e.at(Rz(i * 120.f + 90)); l.mt(M_STEEL_DARK).tube(fillet({{.0045f, 0, -.0095f}, {.0094f, 0, -.0100f}, {.0104f, 0, -.0200f}}, .0022f, 5), .0005f, 8); } }
        e.mt(M_PLASTIC_WHITE).at(0, 0, -.0226f).cyl(.0118f, .0016f, .0003f, 40); e.mt(M_GOLD_CONTACT).at(.0094f, 0, -.0217f).box(.0016f, .0026f, .0004f, .0001f); e.mt(M_GOLD_CONTACT).at(-.0094f, 0, -.0217f).box(.0016f, .0026f, .0004f, .0001f);
        // domed cover glass
        { std::vector<vec2> d; for (int i = 0; i <= 12; i++) { float r = .0322f * cosf(PI * .5f * i / 12), z = .0082f + .0052f * (1 - sqr(r / .0322f)); d.push_back({i == 12 ? 0.f : r, z}); } e.mt(M.lens).lathe(d, 0, 72); }
        // hood pivots on both sides of the can
        for (int q = -1; q <= 1; q += 2) { Pen k = lat(g, E.x, s * E.y + q * .0440f, E.z, q); k.mt(M_ALU_DARK).at(0, 0, .0006f).cyl(.0062f, .0044f, .0008f, 28); }
        // rear access cap with coin slot
        Pen c = back(g, -.0528f, s * E.y, E.z); c.mt(M_PLASTIC_BLACK).lathe({{.0222f, -.0010f}, {.0222f, .0022f}, {.0200f, .0040f}, {.0120f, .0040f}, {.0110f, .0028f}, {0, .0028f}}, .0009f, 56); for (int i = 0; i < 12; i++) c.mt(M_PLASTIC_BLACK).at(Rz(i * 30.f) * T(.0218f, 0, .0008f)).cyl(.0019f, .0036f, .0006f, 12); c.mt(M_PLASTIC_BLACK).at(Rz(s * 24.f)).at(0, 0, .0036f).box(.0190f, .0042f, .0022f, .0009f); c.mt(M.inkW).at(0, .0156f, .0040f).text(s > 0 ? "LAMP L" : "LAMP R", .0036f, 0, .16f);
        // seam screws along the outer cheek
        for (int q = -1; q <= 1; q += 2) { float a = q * 38.f; screwPan(g.at(T(.0030f, s * E.y, E.z) * Rx(s > 0 ? a : 180 - a) * T(0, .0474f, 0) * Rx(-90)), .0030f); }
    }
    // camera "nose" between and below the lamps
    { Pen c = fwd(g, .0410f, 0, E.z - .0165f); c.mt(M_PLASTIC_BLACK).lathe({{.0112f, -.004f}, {.0112f, .0030f}, {.0098f, .0046f}, {.0084f, .0046f}, {.0070f, .0022f}, {.0060f, .0012f}, {0, .0012f}}, .0006f, 48); c.mt(M_ANOD_BLUE).at(0, 0, .0016f).ring(.0062f, .0050f, .0010f, .0003f, 40); c.mt(M_LED_OFF).at(0, 0, .0008f).ellipsoid({.0050f, .0050f, .0022f}, 32); c.mt(M_GLASS_LENS).at(0, 0, .0036f).face(circle(.0083f, 36)); for (int i = -1; i <= 1; i++) c.mt(M_PLASTIC_BLACK).at(i * .0050f, .0180f, .0001f).cyl(.0010f, .0010f, .0002f, 12); }
    // brow bridge: name strip and ambient light sensor
    { Pen t = g.at(-.0010f, 0, E.z + .0410f); t.mt(M_PLASTIC_BLACK).at(0, 0, .0006f).plate(rrect(.0130f, .0230f, .0030f), .0014f, .0004f); t.mt(M_LED_GREEN).at(0, .0062f, .0012f).sphere(.0014f, 14); t.mt(M_GLASS_LENS).at(0, -.0050f, .0013f).ellipsoid({.0034f, .0034f, .0016f}, 24); }
    // rubber-duck antenna on a knurled base, leaning back
    { Pen a = g.at(T(-.0260f, 0, E.z + .0390f) * Ry(-16)); a.mt(M_BRASS).cyl(.0062f, .0070f, .0006f, 6); a.mt(M_ALU_DARK).at(0, 0, .0075f).ring(.0064f, .0020f, .0070f, .0008f, 32); for (int i = 0; i < 20; i++) a.mt(M_ALU_DARK).at(Rz(i * 18.f) * T(.0064f, 0, .0075f)).box(.0008f, .0010f, .0056f, .0003f); std::vector<vec2> p = {{.0050f, .0110f}, {.0050f, .0200f}}; for (int i = 0; i < 7; i++) { float z = .0220f + i * .0022f; p.push_back({.0046f, z}); p.push_back({.0038f, z + .0011f}); } p.push_back({.0036f, .0400f}); p.push_back({.0031f, .0750f}); p.push_back({.0024f, .0775f}); p.push_back({0, .0782f}); a.mt(M_RUBBER_BLACK).lathe(p, .0003f, 28); }
    { Pen t = g.at(T(-.0130f, E.y + .0060f, E.z + .0462f) * Rx(-7)); t.mt(M_ALU_DARK).at(0, 0, .0020f).cyl(.0190f, .0060f, .0012f, 56); boltsCircle(t.at(0, 0, .0050f), .0165f, 5, .0018f, F_SOCKET); t.mt(M_PLASTIC_BLACK).lathe({{.0142f, .0040f}, {.0142f, .0092f}, {.0126f, .0098f}, {.0126f, .0186f}, {.0142f, .0192f}, {.0142f, .0232f}, {.0118f, .0258f}, {0, .0262f}}, .0007f, 56); t.mt(M_ANOD_BLUE).at(0, 0, .0142f).cyl(.0112f, .0086f, .0002f, 40); t.mt(M_GLASS_LENS).lathe({{.0136f, .0098f}, {.0136f, .0186f}}, 0, 56); t.mt(M.yellow).at(0, 0, .0262f).cyl(.0085f, .0014f, .0004f, 36); t.mt(M.inkB).at(T(0, 0, .0270f) * Rz(-90)).text("LEAF", .0034f, 0, .17f);
      vec3 a = v3(-.0290f, E.y + .0040f, E.z + .0490f); cable(g, {a, a + v3(-.0085f, -.0008f, .0012f), a + v3(-.0142f, -.0014f, -.0045f), a + v3(-.0138f, -.0016f, -.0150f)}, .0020f, M_CABLE_BLACK); g.at(T(-.0428f, E.y + .0025f, E.z + .0440f) * Ry(-33)).mt(M_RUBBER_BLACK).lathe({{.0052f, -.0010f}, {.0050f, .0012f}, {.0032f, .0018f}, {.0020f, .0006f}}, .0004f, 28); }
    // rear casing: lifting numbers on the crowns, instructions round each lamp cap, extraction slots, cap screws along the joint
    for (int q = -1; q <= 1; q += 2) {
        auto crown = [=](vec3 v) { float a = -v.x / .0475f - q * .20f * -1.f, r = .0475f + v.z; return v3(-.0100f + v.y, q * E.y + r * sinf(a), E.z + r * cosf(a)); }; Mesh t; Pen p{&t, {}, M.inkB}; if (q < 0) p.text("U4", .0150f, 0, .18f); wrapTo(g, t, crown);
        auto dome = [=](vec3 v) { float ph = v.y / .0225f, th = v.x / .0400f, rr = .0225f + v.z, rho = .0250f + rr * sinf(ph), x = -.0305f - rr * cosf(ph); return v3(x, q * E.y - rho * sinf(th), E.z + rho * cosf(th)); };   // on the rolled rear edge: v.x round the lamp axis (0 = top, + to the right seen from behind), v.y outward
        Mesh u; Pen k{&u, {}, M.inkB}; auto arc = [&](const std::string& str, float th0, float y, float cap) { Mesh w; Pen z{&w, {}, M.inkB}; z.at(th0 * DEG * .0400f, y, 0).text(str, cap, 0, .16f); k.mesh(w); }; arc(q > 0 ? "TURN 1/4 TO RELAMP" : "24 W LED ONLY", q > 0 ? -48.f : 48.f, .0125f, .0038f);
        wrapTo(g, u, dome);
        Mesh sl; Pen f{&sl, {}, M_PLASTIC_BLACK}; for (int i = 0; i < 4; i++) f.at(T((q > 0 ? -118.f - i * 9.f : 118.f + i * 9.f) * DEG * .0400f, .0150f, .00015f) * Rz(90)).face(slot(.0100f, .0022f, 6)); f.edgeW = .0002f; for (int i = 0; i < 4; i++) f.mt(M.white).at(T((q > 0 ? -118.f - i * 9.f : 118.f + i * 9.f) * DEG * .0400f, .0150f, .0003f) * Rz(90)).plate(slot(.0116f, .0038f, 6), .0010f, .0003f, {slot(.0100f, .0022f, 6)}); wrapTo(g, sl, dome);
        for (int i = 0; i < 3; i++) { float a = (q > 0 ? 38.f - i * 62.f : 142.f + i * 62.f) * DEG; vec3 nn = {0, cosf(a), sinf(a)}; screwPan(g.at(frame(v3(-.0225f, q * E.y, E.z) + nn * .0474f, nn)), .0026f); } }
    // tilt lug under the bridge, gripping the neck pin
    { Poly o; for (int i = 0; i <= 14; i++) { float a = (172 + 196.f * i / 14) * DEG; o.push_back(v2(cosf(a), sinf(a)) * .0120f); } o.push_back({.0190f, .0180f}); o.push_back({.0190f, .0260f}); o.push_back({-.0190f, .0260f}); o.push_back({-.0190f, .0180f}); g.at(xf_cols({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {0, 0, 0})).mt(M_ALU_DARK).plate(o, .0250f, .0014f); }
    // service pad: screws, rating plate, earth tag, and the seam of its gasket
    { Pen b = back(g, -.0502f, 0, E.z + .0040f); b.edgeW = .0008f; std::vector<Poly> sl; for (int i = 0; i < 5; i++) sl.push_back(movePoly(slot(.0390f, .0034f, 8), {0, -.0118f + i * .0066f})); b.mt(M.white).at(0, 0, .0026f).plate(rrect(.0590f, .0650f, .0055f, 8), .0044f, .0010f, sl); b.mt(M_GASKET).at(0, 0, .0001f).plate(rrect(.0602f, .0662f, .0060f, 8), .0014f, .0003f); b.mt(M_PLASTIC_BLACK).at(0, 0, -.0060f).face(rrect(.0420f, .0460f, .0010f));
      for (int i = 0; i < 5; i++) b.mt(M_ALU_DARK).at(T(0, -.0128f + i * .0066f, -.0004f) * Rx(-42)).box(.0400f, .0062f, .0008f, .0003f); for (int i = 0; i < 4; i++) { Pen q = b.at((i & 1 ? 1 : -1) * .0250f, (i & 2 ? 1 : -1) * .0280f, .0048f); q.mt(M_STEEL_DARK).ring(.0040f, .0022f, .0007f, .0002f, 24); screwPan(q.at(0, 0, .0002f), .0030f); }
      b.mt(M_ALU_BRUSHED).at(0, .0246f, .0052f).plate(rrect(.0380f, .0096f, .0014f), .0010f, .0003f); b.mt(M.inkB).at(0, .0265f, .0057f).text("SENSOR HEAD  U4", .0027f, 0, .16f); b.mt(M.inkB).at(0, .0226f, .0057f).text("SERVICED 11 TIMES", .0022f, 0, .15f); for (int q = -1; q <= 1; q += 2) rivet(b.at(q * .0170f, .0246f, .0057f), .0013f); }
    // cable gland at the back, below the vents
    { Pen c = back(g, -.0535f, 0, E.z - .0210f); c.mt(M_STEEL_DARK).at(0, 0, .0020f).plate(ngon(.0080f, 6), .0080f, .0008f); c.mt(M_PLASTIC_BLACK).lathe({{.0064f, .006f}, {.0062f, .0110f}, {.0040f, .0130f}, {.0026f, .0130f}}, .0005f, 24); c.mt(M_CABLE_BLACK).at(0, 0, .0125f).cyl(.0030f, .0090f, .0006f, 20); }
    // painted unit number on the crown of each can (bent over the cylinder) and a serial label on the right cheek
    auto crown = [&](int s) { return [=](vec3 q) { float a = q.x / .0475f, r = .0475f + q.z; return v3(E.x - .060f + q.y, s * E.y - r * sinf(a) * -1.f, E.z + r * cosf(a)); }; };
    (void)crown;
    for (int s = -1; s <= 1; s += 2) { auto cyl = [=](vec3 q) { float a = q.y / .0475f, r = .0475f + q.z; return v3(-.0095f - s * q.x, s * (E.y + r * cosf(a)), E.z + r * sinf(a)); }; Mesh t; Pen p{&t, {}, M_INK_BLACK}; if (s > 0) p.at(0, .0f, 0).text("4", .0220f, 0, .18f); else { p.mt(M_INK_YELLOW).at(0, .001f, .0003f).face(rrect(.030f, .0150f, .001f)); p.mt(M_INK_BLACK).at(0, .0040f, .0004f).text("OPTICS", .0044f, 0, .16f); p.mt(M_INK_BLACK).at(0, -.0030f, .0004f).text("DO NOT WIPE DRY", .0026f, 0, .15f); } wrapTo(g, t, cyl); }
    // chips on the crown, cheeks and brow line, then soft dust: thick on top, trapped along the parting seam, streaks down the cheeks
    for (int s = -1; s <= 1; s += 2) { auto cyl = [=](vec3 q) { float a = q.y / .0475f, r = .0475f + q.z; return v3(q.x, s * (E.y + r * sinf(a)), E.z + r * cosf(a)); }; Mesh t; Pen p{&t, {}, M.chip}; const vec4 bx = v4(-.034f, -.020f, .0095f, .110f); const float cx[] = {.0088f, .0091f, -.0320f, .0080f, -.0180f}, cy[] = {.0400f, .0760f, .0560f, .0110f, .0880f}, cr[] = {.0024f, .0015f, .0022f, .0013f, .0010f}; for (int i = 0; i < 5; i++) if (i == 0 || (s < 0 && i == 2)) chip(p, M, {cx[i], cy[i] + .006f * (s > 0)}, cr[i], i == 2 ? 20.f : 88.f, 1.8f, 820 + i + 9 * s, bx); if (s < 0) for (size_t i = 0; i < t.M.size(); i++) std::swap(t.I[3 * i + 1], t.I[3 * i + 2]); wrapTo(g, t, cyl); }
    enamel(sc.meshes[id], M, [E](vec3 p, vec3 n) { float a = soft(p, 27.f, 3.f), b = soft(p, 70.f, 6.f), run = soft(v3(p.x * 3.2f, p.y * 1.4f, p.z * .22f), 40.f, 8.f), top = smoothstep(.35f, .98f, n.z), seam = fmaxf2(expf(-fabsf(p.x - .0122f) / .0032f), 1.5f * expf(-fmaxf2(0.f, fabsf(p.x + .0285f) - .0008f) / .0016f)), under = smoothstep(-.2f, -.9f, n.z), pad = p.x < -.0495f ? expf(-fabsf(fmaxf2(fabsf(p.y) - .0295f, fabsf(p.z - E.z - .004f) - .0325f)) / .0030f) : 0.f; return top * (.16f + .42f * a * b) + .34f * seam * (.4f + .8f * b) + .34f * powf(run, 3.f) * smoothstep(.95f, .2f, fabsf(n.z)) + .22f * under * a + .40f * pad * b + .05f; }, [](vec3 p) { return .75f * smoothstep(-.05f, .4f, gnoise(p * 38.f)); });
    return id;
}

// glare hood, frame = eye centre with +X forward; rotates about Y like an eyelid
int lidMesh(Scene& sc, const Mats& M, int side) {
    int id = sc.mesh(side > 0 ? "bot_lid_l" : "bot_lid_r"); Pen g = sc.pen(id, M.yellow); const float R = .0470f, F0 = 33.f, F1 = 102.f;
    auto lid = [=](vec3 q) { float la = q.x / R, ph = q.y / R, k = saturate((F0 + 15.f - ph / DEG) / 15.f), r = R + q.z + .0085f * k * k * cosf(la); return v3(cosf(la) * cosf(ph), sinf(la), cosf(la) * sinf(ph)) * r; };
    Mesh t; Pen p{&t, {}, M.yellow}; float W = 158 * DEG * R, H = (F1 - F0) * DEG * R; p.at(0, (F0 + F1) * .5f * DEG * R, .0009f).plate(rrect(W, H, .016f, 8), .0018f, .0006f); wrapTo(g, t, lid, .00003f);
    { Path b; for (int i = 0; i <= 60; i++) { float la = lerp(-71.f, 71.f, i / 60.f) * DEG; b.push_back(lid({la * R, (F0 + .8f) * DEG * R, .0009f})); } std::vector<vec2> c; for (int i = 0; i < 12; i++) c.push_back(v2(cosf(TAU * i / 12), sinf(TAU * i / 12)) * .0015f); g.sweep(b, prof(c, 0, true, 60)); std::vector<vec2> c3 = c; for (auto& q : c3) q = q * 1.045f; const int rb[][2] = {{23, 35}, {47, 49}}; for (auto& r : rb) { Path w(b.begin() + (side > 0 ? r[0] : 60 - r[1]), b.begin() + (side > 0 ? r[1] : 60 - r[0])); g.mt(M.bare).sweep(w, prof(c3, 0, true, 60), false, {0, 0, 0}, true, [](float t) { return .93f + .07f * sinf(PI * saturate(t)); }); } }   // rolled wire edge, bright where fingers tilt it
    { Mesh c; Pen q{&c, {}, M.chip}; const vec4 bx = v4(-.05f, (F0 + 3) * DEG * R, .05f, (F1 - 2) * DEG * R); chip(q, M, {side * .0150f, (F0 + 5) * DEG * R}, .0021f, 4, 2.1f, 860 + side, bx);  wrapTo(g, c, [=](vec3 v) { return lid({v.x, v.y, v.z + .0018f}); }, .00003f); }
    enamel(sc.meshes[id], M, [](vec3 p, vec3 n) { float a = soft(p, 34.f, 2.f), b = soft(p, 80.f, 5.f), top = smoothstep(.3f, .95f, n.z); return top * (.12f + .40f * a * b) + .22f * (1 - top) * a * b + .04f; }, [=](vec3 p) { float el = atan2f(p.z, p.x) / DEG, rim = smoothstep(F0 + 17.f, F0 + 3.f, el), crown = smoothstep(16.f, 5.f, fabsf(el - 74.f)); float b = .80f * rim * smoothstep(-.10f, .45f, gnoise(p * 42.f + v3(side * 3.f))) + .52f * crown * smoothstep(.05f, .5f, gnoise(p * 30.f + v3(side * 5.f))); return b > .06f ? 1.1f + b : .9f * smoothstep(-.1f, .4f, gnoise(p * 45.f)); }, .0032f);
    for (int s = -1; s <= 1; s += 2) { Pen k = lat(g, 0, s * .0466f, 0, s); k.mt(M.yellow).at(0, .0020f, .0009f).plate(rrect(.0135f, .0165f, .0060f), .0020f, .0006f); k.mt(M_STEEL_DARK).at(0, 0, .0019f).cyl(.0050f, .0010f, .0003f, 24); screwPan(k.at(0, 0, .0022f), .0032f); }
    return id;
}
// emitters only: brightness follows RobotPose.eye through Inst::emit
int eyeMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_eye"); Pen g = fwd(sc.pen(id, M.eye), 0, 0, 0); g.mt(M.eye).lathe({{.0086f, -.0218f}, {.0084f, -.0200f}, {.0068f, -.0180f}, {.0042f, -.0167f}, {0, -.0162f}}, 0, 40);
    g.mt(M.eyeRing).patch(288, 8, [](float u, float v) { float a = u * TAU, rib = .5f + .5f * cosf(a * 72), r = lerp(.0316f, .0286f, v), z = .0042f + .0022f * sinf(PI * lerp(.15f, 1.f, v)) - .0007f * rib; return v3(r * cosf(a), r * sinf(a), z); }, {.2f, .004f}, true);
    for (int i = 0; i < 36; i++) if (i != 23) g.mt(M.eyeBead).at(Rz(i * 10.f + 5) * T(.0301f, 0, .0058f)).ellipsoid({.0008f, .0011f, .0007f}, 10);
    return id;
}

// ================================================================ arm
// Cast joint housing, axis = local Z, centred; capMat closes the +Z end with a bolted motor cap.
static void pod(const Pen& g, float r, float h, int bodyMat, int capMat, const char* tag) {
    float t = h * .5f; g.mt(bodyMat).lathe({{r * .80f, -t}, {r * .95f, -t}, {r, -t + .0025f}, {r, t - .0100f}, {r * .965f, t - .0090f}, {r * .965f, t - .0075f}, {r, t - .0065f}, {r, t - .0010f}, {r * .94f, t}, {0, t}}, .0008f, 64);
    g.mt(M_ALU_DARK).at(0, 0, -t - .0010f).cyl(r * .86f, .0034f, .0005f, 56);
    g.mt(capMat).lathe({{r * .80f, t - .001f}, {r * .80f, t + .0030f}, {r * .72f, t + .0050f}, {r * .34f, t + .0056f}, {r * .30f, t + .0046f}, {0, t + .0046f}}, .0008f, 56);
    boltsCircle(g.at(0, 0, t), r * .885f, 6, r * .072f, F_SOCKET, -1, 12); if (tag) g.mt(capMat == M_ALU_DARK || capMat == M_STEEL_DARK ? M_INK_WHITE : M_INK_BLACK).at(0, 0, t + .0046f).text(tag, r * .24f, 0, .16f);
    for (int i = 0; i < 3; i++) g.mt(capMat).at(Rz(i * 120.f + 40) * T(r * .56f, 0, t + .0052f)).box(r * .30f, r * .09f, .0012f, .0004f);
}
static void limb(const Pen& g, float x0, float x1, float y, vec2 ra, vec2 rm, vec2 rb, int mat) {   // elliptical cast tube along X, radii (y,z) at start, middle, end
    g.mt(mat).patch(64, 40, [=](float u, float v) { float a = u * TAU, x = lerp(x0, x1, v); auto w = [&](float A, float Mi, float B) { return v < .5f ? lerp(A, Mi, smootherstep(0, .72f, v * 2)) : lerp(Mi, B, smootherstep(.28f, 1, v * 2 - 1)); }; float c = cosf(a), s = sinf(a); float ry = w(ra.x, rm.x, rb.x), rz = w(ra.y, rm.y, rb.y), e = powf(powf(fabsf(c), 2.5f) + powf(fabsf(s), 2.5f), -1 / 2.5f); return v3(x, y + ry * c * e, rz * s * e); }, {.12f, x1 - x0}, true);
}
// Cast limb as one implicit body: superelliptic tube, bolted split flange along -Z, weight-saving pockets on the flanks.
// Spatter on the flank of a limb: (distance along, height, lift) laid on the superelliptic side
template <class F> static void onFlank(const Pen& g, float x0, float x1, float y, int side, vec2 ra, vec2 rm, vec2 rb, F draw) {
    auto w = [](float A, float Mi, float B, float v) { return v < .5f ? lerp(A, Mi, smootherstep(0, .72f, v * 2)) : lerp(Mi, B, smootherstep(.28f, 1, v * 2 - 1)); }; Mesh t; Pen p{&t, {}, M_INK_BLACK}; draw(p);
    if (side < 0) {} else for (size_t i = 0; i < t.M.size(); i++) std::swap(t.I[3 * i + 1], t.I[3 * i + 2]);
    wrapTo(g, t, [=](vec3 q) { float v = saturate((q.x - x0) / (x1 - x0)), ry = w(ra.x, rm.x, rb.x, v), rz = w(ra.y, rm.y, rb.y, v), k = clampf(fabsf(q.y) / rz, 0.f, .96f); return v3(q.x, y + side * (ry * powf(1 - powf(k, 2.5f), .4f) + .00035f + q.z), q.y); });
}
struct Pocket { float x0, x1, half; int side; };
static void castLimb(const Pen& g, float x0, float x1, float y, vec2 ra, vec2 rm, vec2 rb, int mat, const std::vector<Pocket>& pk, const std::vector<float>& lugs) {
    auto w = [](float A, float Mi, float B, float v) { return v < .5f ? lerp(A, Mi, smootherstep(0, .72f, v * 2)) : lerp(Mi, B, smootherstep(.28f, 1, v * 2 - 1)); };
    std::function<float(vec3)> f = [=, &pk, &lugs](vec3 p) {
        float v = saturate((p.x - x0) / (x1 - x0)), ry = w(ra.x, rm.x, rb.x, v), rz = w(ra.y, rm.y, rb.y, v), qy = fabsf(p.y - y) / ry, qz = fabsf(p.z) / rz; float e = powf(powf(qy, 2.5f) + powf(qz, 2.5f), 1 / 2.5f); float d = (e - 1) * lerp(ry, rz, qz / (qy + qz + 1e-5f));
        for (auto& k : pk) if ((p.y - y) * k.side > 0) { float cx = (k.x0 + k.x1) * .5f, h = (k.x1 - k.x0) * .5f - k.half; float s2 = length(v2(fmaxf2(fabsf(p.x - cx) - h, 0.f), p.z)) - k.half; d = smax(d, -smax(s2, -(d + .0024f), .0008f), .0011f); }
        d = smin(d, smax(fabsf(p.z + .0092f) - .0008f, d - .0012f, .0004f), .0008f);                                       // mould parting fin on the flanks
        if (p.z < 0) { d = smin(d, smax(fabsf(p.y - y) - .0030f, d - .0021f, .0006f), .0012f); for (float lx : lugs) { float lv = saturate((lx - x0) / (x1 - x0)), lz = w(ra.y, rm.y, rb.y, lv); d = smin(d, sdBox(p - v3(lx, y, -lz - .0012f), v3(.0052f, .0062f, .0040f), .0014f), .0016f); } }
        return fmaxf2(d, fmaxf2(x0 - p.x, p.x - x1)); };
    float R = fmaxf2(fmaxf2(ra.y, rb.y), fmaxf2(ra.x, rb.x)) + .010f; sdfMesh(*g.m, g.xf, {x0 - .002f, y - R, -R}, {x1 + .002f, y + R, R}, .00115f, f, [&](vec3 p, vec3 n) { return SdfAttr{planar(p, n), {curvEdge(f, p, .0018f, 260, 620), 0}, mat}; }, 1.6f);
    // the split line itself, a bolt and nut through every lug
    { std::vector<vec3> c; for (int i = 0; i <= 40; i++) { float v = lerp(.05f, .95f, i / 40.f); c.push_back({lerp(x0, x1, v), y, -w(ra.y, rm.y, rb.y, v) - .0020f}); } Prof q = prof({{-.00035f, -.0004f}, {.00035f, -.0004f}, {.00035f, .0004f}, {-.00035f, .0004f}}, 0, true); g.mt(M_GASKET).sweep(c, q, false, {0, 1, 0}); }
    for (float lx : lugs) { float lz = w(ra.y, rm.y, rb.y, saturate((lx - x0) / (x1 - x0))); screwSocket(lat(g, lx, y - .0060f, -lz - .0018f, -1), .0026f); lat(g, lx, y + .0060f, -lz - .0018f, 1).mt(M_STEEL_DARK).at(0, 0, .0010f).plate(ngon(.0025f, 6, lx * 900), .0022f, .0004f); }
}
static void collar(const Pen& g, float x, float y, float ry, float rz, float w, int mat) {   // clamp band around a limb, ears and screw on the +Z shoulder
    Poly o, i; for (int k = 0; k < 64; k++) { float a = TAU * k / 64, c = cosf(a), s = sinf(a), e = powf(powf(fabsf(c), 2.5f) + powf(fabsf(s), 2.5f), -1 / 2.5f); float lift = s < 0 && fabsf(c) < .30f ? .0024f * (1 - fabsf(c) / .30f) : 0; o.push_back({(ry + .0016f) * c * e, (rz + .0016f + lift) * s * e}); i.push_back({(ry - .0006f) * c * e, (rz - .0006f) * s * e}); } Pen k = fwd(g.mt(mat), x, y, 0); k.edgeW = .0004f; k.plate(o, w, .0005f, {i});
}
// open coil of spiral wrap round a hose pair given as two matching polylines
static void spiral(const Pen& g, const Path& a, const Path& b, float turns, float rh, int from = 0, int to = -1) {   // one continuous flat band, about 60 % coverage
    if (to < 0) to = (int)a.size() - 1; float len = 0; for (int i = from; i < to; i++) len += length((a[i + 1] + b[i + 1] - a[i] - b[i]) * .5f); const float hw = .30f * len / turns, th = .0011f; const int S = 20, n = (int)(turns * S); std::vector<uint32_t> prev;
    for (int i = 0; i <= n; i++) { float u = from + (to - from) * (float)i / n; int k = std::min((int)a.size() - 2, (int)u); float fr = u - k; vec3 pa = lerp(a[k], a[k + 1], fr), pb = lerp(b[k], b[k + 1], fr), c = (pa + pb) * .5f, t = normalize((a[k + 1] + b[k + 1]) - (a[k] + b[k])), sd = pb - pa; float hs = length(sd) * .5f; sd = normalize(sd - t * dot(sd, t)); vec3 nn = cross(t, sd); float an = TAU * i / S, A = hs + rh + .0003f, B = rh + .0004f;
        vec3 o = sd * (cosf(an) * A) + nn * (sinf(an) * B), rd = normalize(sd * (cosf(an) * B) + nn * (sinf(an) * A)); vec3 p[4] = {c + o - t * hw, c + o + t * hw, c + o + rd * th + t * hw * .86f, c + o + rd * th - t * hw * .86f}; vec3 nr[4][2] = {{-rd, -t}, {t, -rd}, {rd, t}, {-t, rd}}; std::vector<uint32_t> cur; for (int q = 0; q < 4; q++) for (int e = 0; e < 2; e++) cur.push_back(g.v(p[q], nr[q][e], {i * .002f, q * .001f}, {0, 0}));
        if (i) { const int f[4][2] = {{0, 2 + 1}, {2, 4 + 1}, {4, 6 + 1}, {6, 1}}; for (auto& e : f) { uint32_t v0 = prev[e[0]], v1 = prev[e[1]], v2_ = cur[e[1]], v3_ = cur[e[0]]; vec3 fn = cross(g.m->P[v1] - g.m->P[v0], g.m->P[v3_] - g.m->P[v0]); if (dot(fn, g.m->N[v0]) > 0) g.q(v0, v1, v2_, v3_); else g.q(v0, v3_, v2_, v1); } } prev = cur; }
}
// saddle clip holding hose + cable on a limb's +Z side. Local: x along the limb, z out.
static void clip(const Pen& g) {   // folded bracket, two rubber-lined P-loops, one cap screw. Hose centres sit CZ above the mounting face
    g.mt(M_ALU_DARK).at(0, 0, .0006f).plate(rrect(.0125f, .0290f, .0022f), .0020f, .0005f); for (int s = -1; s <= 1; s += 2) { g.mt(M_ALU_DARK).at(T(0, s * .0052f, .0086f) * Ry(90)).ring(.0062f, .0050f, .0100f, .0006f, 32); g.mt(M_RUBBER_BLACK).at(T(0, s * .0052f, .0086f) * Ry(90)).ring(.0051f, .0033f, .0116f, .0007f, 28); screwPan(g.at(0, s * .0118f, .0016f), .0024f); g.mt(M_ALU_DARK).at(0, s * .0052f, .0023f).box(.0098f, .0064f, .0030f, .0006f); }
    screwSocket(g.at(0, 0, .0118f), .0028f); g.mt(M_ALU_DARK).at(0, 0, .0095f).box(.0098f, .0050f, .0050f, .0008f);
}
// Grime on a limb: greasy near the joints, runs along the casting, dust on whatever faces up when folded
static std::function<float(vec3, vec3)> limbField(float L, float s, float sealY, float dir) { return [=](vec3 p, vec3 n) { float a = soft(p, 24.f, s), b = soft(p, 62.f, s + 3), run = soft(v3(p.x * .30f, p.y * 2.4f, p.z * 2.4f), 46.f, s + 5), e = expf(-fmaxf2(0.f, p.x - .030f) / .022f) + expf(-fmaxf2(0.f, L - .030f - p.x) / .022f); float pod = smoothstep(.034f, .026f, fminf2(fabsf(p.x), fabsf(p.x - L))), weep = pod * expf(-fmaxf2(0.f, (p.y - sealY) * dir) / (.0060f + .0100f * a)); float clampx = fminf2(fabsf(p.x - .056f), fabsf(p.x - L + .050f)), collarD = expf(-fmaxf2(0.f, clampx - .0052f) / .0028f); return .85f * collarD * (.35f + .8f * b) + 1.15f * weep * (.55f + .6f * b) + .75f * e * (.20f + a * b * 1.5f) + .55f * expf(-fabsf(p.z + .0092f) / .0011f) * b + .30f * powf(run, 2.f) + .16f * a + .10f * smoothstep(.2f, .9f, fabsf(n.z)) * b; }; }
static const float CZ = .0086f, HS = .0052f;                          // clip geometry: hose height, half spacing
static const float UA = .0205f, UM = .0176f, UB = .0198f, FA = .0176f, FB = .0142f;   // flat of the limb under each clip
static const float HR = .0032f, CR = .0036f;   // hose and cable radii

int turretMesh(Scene& sc, const Mats& M) {   // frame: yaw axis at the deck, +X = where the arm "points"
    int id = sc.mesh("bot_turret"); Pen g = sc.pen(id, M_ALU_DARK); g.lathe({{0, .0118f}, {.0345f, .0118f}, {.0345f, .0165f}, {.0310f, .0190f}, {.0285f, .0200f}, {.0275f, .0290f}, {.0240f, .0310f}, {0, .0310f}}, .0012f, 72);
    g.mt(M_RUBBER_BLACK).at(0, 0, .0110f).ring(.0338f, .0290f, .0022f, .0006f, 64); boltsCircle(g.at(0, 0, .0188f), .0305f, 6, .0024f, F_SOCKET);
    // cast web from the drum up to the shoulder housing
    { Poly o = {{-.0230f, -.0400f}, {.0230f, -.0400f}, {.0262f, -.006f}}; for (int i = 0; i <= 12; i++) { float a = lerp(-10, 190, i / 12.f) * DEG; o.push_back(v2(cosf(a), sinf(a)) * .0262f); } lat(g, 0, .0150f, ZS, 1).mt(M.white).plate(o, .0230f, .0030f); lat(g, 0, .0270f, ZS - .030f, 1).mt(M_ALU_DARK).box(.0240f, .0120f, .0030f, .0010f); }
    pod(lat(g, 0, .0220f, ZS, 1), .0288f, .0460f, M.castW, M_ALU_DARK, "J2"); 
    { Pen b = back(g, -.0250f, .0215f, ZS + .0020f); b.mt(M_GASKET).at(0, 0, .0038f).plate(rrect(.0366f, .0326f, .0050f), .0076f, .0004f); b.mt(M.castY).at(0, 0, .0092f).plate(rrect(.0350f, .0310f, .0045f, 7), .0040f, .0011f); for (int i = 0; i < 4; i++) boltHex(b.at((i & 1 ? 1 : -1) * .0136f, (i & 2 ? 1 : -1) * .0116f, .0112f), .0030f); connector(b.at(-.0045f, -.0030f, .0112f), .0044f, M_ALU, M_RUBBER_BLACK); b.mt(M.inkB).at(.0090f, -.0010f, .0112f).at(Rz(90)).text("28 V", .0044f, 0, .17f); b.mt(M.inkB).at(0, .0118f, .0112f).text("SHLDR", .0040f, 0, .17f);
      vec3 e = v3(-.0560f, .0260f, ZS - .0010f); cable(g, {e, e + v3(-.0080f, .0010f, -.0040f), e + v3(-.0090f, .0000f, -.0180f), e + v3(.0060f, -.0030f, -.0300f), e + v3(.0230f, -.0060f, -.0345f), e + v3(.0320f, -.0080f, -.0350f)}, .0022f, M_CABLE_BLACK); }
    { Pen t = g.at(0, .0215f, ZS + .0262f); t.mt(M.castW).at(0, 0, .0015f).plate(rrect(.0300f, .0270f, .0040f), .0050f, .0010f); t.mt(M_ALU_BRUSHED).at(0, 0, .0045f).plate(rrect(.0250f, .0200f, .0020f), .0012f, .0003f); for (int i = 0; i < 4; i++) screwPan(t.at((i & 1 ? 1 : -1) * .0105f, (i & 2 ? 1 : -1) * .0080f, .0050f), .0020f); t.mt(M.inkB).at(T(0, .0020f, .0051f) * Rz(-90)).text("J2", .0072f, 0, .18f); }
    for (int i = 0; i < 4; i++) lat(g, 0, .0330f + i * .0024f, ZS, 1).mt(M.castW).ring(.0301f, .0280f, .0011f, .0003f, 64);
    // cable exit block at the back
    { Pen b = g.at(T(-.0245f, -.0140f, .0235f) * Rz(180 + 18) * Ry(-14)); b.mt(M_ALU_DARK).at(.0010f, 0, 0).box(.0120f, .0230f, .0140f, .0018f); for (int s = -1; s <= 1; s += 2) { Pen c = b.at(T(.0070f, s * .0052f, 0) * Ry(90)); c.mt(M_STEEL_DARK).at(0, 0, .0016f).plate(ngon(.0052f, 6, 15), .0034f, .0005f); c.mt(M_RUBBER_BLACK).lathe({{.0044f, .003f}, {.0040f, .0070f}, {.0030f, .0080f}}, .0004f, 20); } }
    { auto drum = [](vec3 v) { float a = v.x / .0286f, r = .0286f - .0010f * (v.y / .0045f) * .5f + v.z; return v3(r * cosf(a), r * sinf(a), .0246f + v.y); }; for (int q = 0; q < 2; q++) { Mesh t; Pen k{&t, {}, M_INK_WHITE}; k.at((q ? 2.35f : -.60f) * .0286f, 0, .0003f).text("J1", .0066f, 0, .17f); wrapTo(g, t, drum); } } enamel(sc.meshes[id], M, [](vec3 p, vec3 n) { float a = soft(p, 30.f, 4.f), b = soft(p, 75.f, 2.f); return .75f * expf(-fmaxf2(0.f, p.y + .0010f) / (.0030f + .0050f * a)) * (.5f + .6f * b) + .55f * expf(-fmaxf2(0.f, p.z - .030f) / .014f) * (.4f + .8f * a) + .28f * a * b + .05f; }, [](vec3 p) { float rim = fmaxf2(expf(-fabsf(p.y - .0010f) / .0040f), expf(-fabsf(p.y - .0420f) / .0035f)) * smoothstep(.034f, .040f, p.z), b = .95f * rim * smoothstep(-.15f, .35f, gnoise(p * 46.f)); return b > .06f ? 1.1f + b * (.6f + .7f * soft(p, 120.f, 3.f)) : .9f * smoothstep(-.05f, .4f, gnoise(p * 40.f)); }, .004f); return id;
}
int upperMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_upper"); Pen g = sc.pen(id, M.yellowLow); Pen p2 = lat(g, 0, YU, 0, -1), p3 = lat(g, L1, YU, 0, -1); pod(p2, .0295f, .0460f, M.castY, M_ALU_DARK, "J2"); pod(p3, .0275f, .0440f, M.castY, M_ALU_DARK, "J3"); 
    castLimb(g, .0180f, L1 - .0160f, YU, {.0205f, .0255f}, {.0170f, .0195f}, {.0195f, .0235f}, M.castY, {{.0720f, .1010f, .0066f, -1}, {L1 - .1010f, L1 - .0660f, .0066f, -1}, {.0760f, .1080f, .0070f, 1}, {L1 - .1080f, L1 - .0700f, .0070f, 1}}, {.0740f, .1180f, .1960f, L1 - .0720f});
    collar(g, .0560f, YU, .0192f, .0236f, .0100f, M_ALU_DARK); collar(g, L1 - .0390f, YU, .0191f, .0228f, .0070f, M_ALU_DARK); collar(g, .2070f, YU, .0174f, .0202f, .0130f, M_STRAP_ORANGE); g.mt(M_STEEL).at(.2070f, YU + .0202f, .0020f).box(.0170f, .0024f, .0120f, .0008f); for (float x : {.056f, L1 - .039f}) { float z = x < .1f ? .0272f : .0264f; g.mt(M_ALU_DARK).at(x, YU, -z - .0010f).box(.0098f, .0140f, .0052f, .0010f); g.mt(M_GASKET).at(x, YU, -z - .0012f).box(.0100f, .0008f, .0054f, .0001f); screwSocket(lat(g, x, YU - .0070f, -z - .0010f, -1), .0026f); }
    // service plate and labels on the outer flank (reads upright when the arm is folded or upright)
    { Pen p = lat(g, L1 * .5f, YU - .0168f, 0, -1).at(Rz(180)); p.mt(M_ALU_DARK).at(0, 0, .0004f).plate(rrect(.0860f, .0190f, .0040f), .0026f, .0007f); for (int s = -1; s <= 1; s += 2) screwPan(p.at(s * .0385f, 0, .0017f), .0030f); warnTriangle(p.at(-.0270f, -.0006f, .0018f), .0130f, M_INK_YELLOW); p.mt(M_INK_YELLOW).at(.0085f, .0028f, .0018f).text("CAUTION PINCH POINT", .0043f, 0, .16f); p.mt(M_INK_WHITE).at(.0085f, -.0042f, .0018f).text("MOVES WITHOUT WARNING", .0027f, 0, .15f); }
    { Pen p = lat(g, L1 * .5f + .0095f, YU + .0171f, 0, 1); p.mt(M.inkB).text("UNIT 4", .0110f, 0, .17f); }
    // break-up on the inner flank: greasing port, inspection cover, earth strap to an odd lug, embossed casting ribs
    { Pen c = lat(g, .1270f, YU + .0166f, .0005f, 1); c.mt(M_ALU_DARK).lathe({{.0088f, -.0010f}, {.0088f, .0014f}, {.0076f, .0024f}, {.0050f, .0024f}, {.0044f, .0016f}, {0, .0016f}}, .0005f, 40); boltsCircle(c.at(0, 0, .0020f), .0063f, 3, .0013f, F_PAN, -1, 30); c.mt(M_BRASS).at(0, 0, .0014f).lathe({{.0018f, 0}, {.0018f, .0014f}, {.0010f, .0020f}, {.0014f, .0028f}, {0, .0032f}}, .0002f, 16); }
    for (int q = -1; q <= 1; q += 2) for (int i = 0; i < 2; i++) { float x = i ? L1 - .1100f : .1130f; if (q > 0 && !i) continue; Path r; for (int k = 0; k <= 10; k++) { float z = lerp(-.0130f, .0130f, k / 10.f), ry = .0172f * powf(1 - powf(fabsf(z) / .0197f, 2.5f), .4f); r.push_back({x, YU + q * (ry + .0004f), z}); } std::vector<vec2> c; for (int k = 0; k < 10; k++) c.push_back(v2(cosf(TAU * k / 10) * .0016f, sinf(TAU * k / 10) * .0011f)); g.mt(M.yellowLow).sweep(r, prof(c, 0, true, 60)); }
    { vec3 l = {.1960f, YU - .0082f, -.0225f}; boltHex(lat(g, l.x, l.y + .0010f, l.z + .0014f, -1), .0036f); cable(g, {l + v3(.0010f, -.0012f, .0005f), l + v3(.012f, -.0040f, -.0030f), l + v3(.030f, -.0030f, -.0040f), l + v3(.0480f, .0010f, -.0006f)}, .0013f, M_CABLE_YELLOW); }
    // splash marks: the arm works under its own spray
    for (int q = -1; q <= 1; q += 2) onFlank(g, .0180f, L1 - .0160f, YU, q, {.0205f, .0255f}, {.0170f, .0195f}, {.0195f, .0235f}, [&](Pen& p) { spray(p, {L1 - .035f, .003f}, 184, .075f, 22, 14, .0008f, 401 + q, M.soilInk); spray(p, {.036f, -.004f}, 5, .060f, 24, 9, .0008f, 405 + q, M.soilInk); });
    { Pen p = lat(g, .0865f, YU - .0175f, 0, -1).at(Rz(180)); p.mt(M_INK_GREY).at(0, 0, .0004f).text("U4-02", .0040f, 0, .15f); }
    // hose and cable along the +Z side, carried on three brackets with a little slack between them
    const float cx[3] = {.0850f, .1500f, L1 - .0700f}, cz[3] = {UA, UM, UB}; for (int i = 0; i < 3; i++) clip(g.at(cx[i], YU, cz[i])); Path hp[2]; for (int s = 0; s < 2; s++) { float y = YU + (s ? HS : -HS); Path c = {{.0790f, y, UA + CZ}, {.0910f, y, UA + CZ}, {.1160f, y + (s ? .0012f : -.0006f), UM + CZ + .0052f + s * .0012f}, {.1440f, y, UM + CZ}, {.1560f, y, UM + CZ}, {.1910f, y + (s ? -.0004f : -.0016f), UM + CZ + .0060f - s * .0016f}, {L1 - .0760f, y, UB + CZ}, {L1 - .0640f, y, UB + CZ}}; hp[s] = spline(c, 10); g.mt(s ? M.hose : M_CABLE_BLACK).tube(hp[s], s ? HR : CR, 14); }
    spiral(g.mt(M_PLASTIC_GREY), hp[0], hp[1], 5.f, CR, 43, 58); g.mt(M_CABLE_WHITE).at(frame(hp[1][25], hp[1][26] - hp[1][25])).cyl(HR + .0004f, .0085f, .0002f, 20);
    enamel(sc.meshes[id], M, limbField(L1, 2.f, YU + .0225f, -1), [](vec3 p) { float jn = fmaxf2(expf(-fabsf(p.x - .034f) / .010f), fmaxf2(expf(-fabsf(p.x - L1 + .030f) / .012f), .8f * expf(-fabsf(p.x - .066f) / .007f))); float b = fmaxf2(0.f, .92f * smoothstep(.10f, .55f, gnoise(p * 13.f + v3(2.f))) * (.45f + .55f * smoothstep(.006f, -.016f, p.z))); b = fmaxf2(b, .95f * jn * smoothstep(-.12f, .38f, gnoise(p * 44.f + v3(2.f)))); return b > .06f ? 1.1f + b * (.6f + .7f * soft(p, 120.f, 3.f)) : .25f + .85f * smoothstep(-.05f, .45f, gnoise(p * 33.f)); }, .006f);
    return id;
}
int foreMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_fore"); Pen g = sc.pen(id, M.whiteLow); Pen p4 = lat(g, 0, YF, 0, 1); pod(p4, .0268f, .0440f, M.castW, M_ALU_DARK, "J3"); 
    castLimb(g, .0160f, L2 - .0330f, YF, {.0185f, .0225f}, {.0150f, .0170f}, {.0150f, .0134f}, M.castW, {{.0650f, .1080f, .0062f, -1}, {.2580f, .2920f, .0050f, -1}}, {.0720f, .1260f, .1980f, .2820f});
    collar(g, .0480f, YF, .0177f, .0212f, .0100f, M_ALU_DARK); { float z = .0246f; g.mt(M_ALU_DARK).at(.048f, YF, -z - .0010f).box(.0098f, .0140f, .0052f, .0010f); g.mt(M_GASKET).at(.048f, YF, -z - .0012f).box(.0100f, .0008f, .0054f, .0001f); screwSocket(lat(g, .048f, YF + .0070f, -z - .0010f, 1), .0026f); }
    // old repair: three turns of tape over a crack, end lifting
    g.mt(M_TAPE_GREY).patch(150, 10, [](float u, float v) { float a = u * TAU * 2.6f, x = .150f + (v - .5f) * .019f + u * .010f; float r = .0006f + .00028f * u * 2.6f + .0007f * fmaxf2(0, gnoise(v3(a * 2.2f, v * 3, 7.f))) + (u > .97f ? (u - .97f) * .12f : 0); float c = cosf(a), s = sinf(a), e = powf(powf(fabsf(c), 2.5f) + powf(fabsf(s), 2.5f), -1 / 2.5f); r += s < -.75f ? .0020f * smoothstep(-.75f, -.97f, s) : 0; return v3(x, YF + (.0151f + r) * c * e, (.0171f + r) * s * e); }, {.25f, .019f});
    for (int q = -1; q <= 1; q += 2) onFlank(g, .0160f, L2 - .0330f, YF, q, {.0185f, .0225f}, {.0150f, .0170f}, {.0150f, .0134f}, [&](Pen& p) { spray(p, {L2 - .040f, 0}, 180 + 5 * q, .130f, 11, 22, .0008f, 410 + q, M.soilInk); });
    { Pen q = lat(g, .2110f, YF - .0153f, .0012f, -1); q.mt(M.inkB).text("HORT SVC", .0074f, 0, .17f); }
    { Pen c = lat(g, .0900f, YF + .0150f, .0010f, 1); c.mt(M_GASKET).at(0, 0, .0006f).plate(rrect(.0560f, .0266f, .0050f), .0030f, .0004f); c.mt(M_ALU_DARK).at(0, 0, .0030f).plate(rrect(.0540f, .0246f, .0045f, 7), .0030f, .0009f); for (int i = 0; i < 6; i++) if (i != 4) screwPan(c.at((i % 3 - 1) * .0228f, i < 3 ? -.0090f : .0090f, .0045f), .0032f); c.mt(M_INK_YELLOW).at(.0020f, 0, .0048f).face(rrect(.0360f, .0100f, .0010f)); c.mt(M.inkB).at(.0020f, 0, .0049f).text("U4-03", .0072f, 0, .18f); }                                                        // drive service cover, one screw lost
    auto band = [&](float x0, float w, int mat, float lift) { g.mt(mat).patch(96, 2, [=](float u, float v) { float a = u * TAU, c = cosf(a), q = sinf(a), e = powf(powf(fabsf(c), 2.5f) + powf(fabsf(q), 2.5f), -1 / 2.5f), up = q < -.85f ? .0026f * smoothstep(-.85f, -.97f, q) : 0.f; return v3(x0 + v * w, YF + (.0154f + lift) * c * e, (.0174f + lift + up) * q * e); }, {.1f, w}, true); };
    band(.1240f, .0130f, M_INK_YELLOW, .0005f); band(.1385f, .0030f, M_INK_BLACK, .0005f); collar(g, .1800f, YF, .0151f, .0171f, .0060f, M_ALU_DARK); collar(g, .2430f, YF, .0151f, .0158f, .0110f, M_RUBBER_BLACK); collar(g, .2530f, YF, .0150f, .0152f, .0045f, M_ALU_DARK);
    { Pen c = g.at(T(.1880f, YF, 0) * Rx(-53.f)); c.mt(M_ALU_DARK).at(0, 0, .0170f).box(.0120f, .0200f, .0090f, .0012f); clip(c.at(0, 0, .0206f)); }                                       // odd bracket on a stand-off block
    { Pen c = fwd(g, .1170f, YF + .0180f, -.0030f); c.mt(M_STEEL_DARK).at(0, 0, .0020f).plate(ngon(.0050f, 6, 10), .0050f, .0006f); c.mt(M_RUBBER_BLACK).lathe({{.0042f, .004f}, {.0038f, .0090f}, {.0024f, .0100f}}, .0004f, 20); cable(g, {{.1260f, YF + .0180f, -.0030f}, {.1360f, YF + .0225f, -.0060f}, {.1520f, YF + .0330f, -.0150f}, {.1720f, YF + .0360f, -.0170f}, {.1900f, YF + .0290f, -.0110f}, {.2040f, YF + .0205f, -.0060f}, {.2180f, YF + .0186f, -.0050f}, {.2360f, YF + .0180f, -.0060f}, {.2620f, YF + .0160f, -.0085f}, {.2960f, YF + .0140f, -.0090f}, {.3120f, YF + .0130f, -.0080f}}, .0024f, M_CABLE_BLACK); zipTie(g.at(T(.2360f, YF + .0180f, -.0060f) * Ry(90)), .0025f, M_PLASTIC_WHITE); }
    // wrist fork, pitch motor on the inner side
    { g.mt(M_ALU_DARK).at(L2 - .0335f, YF, 0).box(.0130f, .0420f, .0270f, .0040f, 2); for (int s = -1; s <= 1; s += 2) { Poly o = {{-.0360f, -.0125f}}; for (int i = 0; i <= 14; i++) { float a = lerp(-90, 90, i / 14.f) * DEG; o.push_back(v2(cosf(a), sinf(a)) * .0145f); } o.push_back({-.0360f, .0125f}); Pen f = g.at(T(L2, YF + s * .0178f, 0) * Rx(-90)); f.mt(M_ALU_DARK).plate(o, .0056f, .0012f); Pen e = lat(g, L2, YF + s * .0206f, 0, s); if (s > 0) { e.mt(M_STEEL).lathe({{.0100f, -.0006f}, {.0100f, .0016f}, {.0084f, .0026f}, {0, .0026f}}, .0005f, 36); boltHex(e.at(0, 0, .0024f), .0034f); } else { e.mt(M_STEEL_DARK).lathe({{.0135f, -.0006f}, {.0135f, .0120f}, {.0122f, .0135f}, {0, .0135f}}, .0009f, 40); e.mt(M_INK_WHITE).at(0, 0, .0135f).text("J4", .0060f, 0, .16f); } } }
    // hose and cable: arrive on top, roll round to the +Y flank before the wrist
    clip(g.at(.0720f, YF, FA)); clip(g.at(T(L2 - .0650f, YF, 0) * Rx(-90)).at(0, 0, FB)); Path hp[2];
    for (int k = 0; k < 2; k++) { float s = k ? 1.f : -1.f; Path p = {{.0660f, YF + s * HS, FA + CZ}, {.0780f, YF + s * HS, FA + CZ}}; for (int i = 1; i < 7; i++) { float t = i / 7.f, a = 90 - 90 * smoothstep(0.f, 1.f, t), x = lerp(.0780f, L2 - .0710f, t), r = lerp(FA + CZ, FB + CZ, t) + (.0042f + .0010f * s) * sinf(PI * t); vec2 d = {cosf(a * DEG), sinf(a * DEG)}, w = {-d.y, d.x}, o = d * r - w * (s * HS); p.push_back({x, YF + o.x, o.y}); } p.push_back({L2 - .0710f, YF + FB + CZ, -s * HS}); p.push_back({L2 - .0590f, YF + FB + CZ, -s * HS}); hp[k] = spline(p, 10); g.mt(k ? M.hose : M_CABLE_BLACK).tube(hp[k], k ? HR : CR, 14); }
    spiral(g.mt(M_PLASTIC_GREY), hp[0], hp[1], 11.f, CR, 32, 60);
    enamel(sc.meshes[id], M, limbField(L2, 6.f, YF - .0215f, 1), [](vec3 p) { float jn = fmaxf2(expf(-fabsf(p.x - .034f) / .010f), fmaxf2(expf(-fabsf(p.x - L2 + .030f) / .012f), .8f * expf(-fabsf(p.x - .066f) / .007f))); float b = fmaxf2(0.f, .92f * smoothstep(.10f, .55f, gnoise(p * 13.f + v3(7.f))) * (.45f + .55f * smoothstep(.006f, -.016f, p.z))); b = fmaxf2(b, .95f * jn * smoothstep(-.12f, .38f, gnoise(p * 44.f + v3(7.f)))); return b > .06f ? 1.1f + b * (.6f + .7f * soft(p, 120.f, 3.f)) : .25f + .85f * smoothstep(-.05f, .45f, gnoise(p * 33.f)); }, .006f);
    return id;
}
int wristMesh(Scene& sc, const Mats& M) {   // between pitch and roll
    int id = sc.mesh("bot_wrist"); Pen g = sc.pen(id, M.whiteS); lat(g, 0, YF, 0, 1).mt(M_ALU_DARK).cyl(.0138f, .0292f, .0010f, 44); lat(g, 0, YF, 0, 1).mt(M_STEEL).cyl(.0060f, .0350f, .0005f, 24);
    fwd(g, 0, YF, 0).mt(M.whiteS).lathe({{0, .0040f}, {.0125f, .0040f}, {.0142f, .0130f}, {.0168f, .0165f}, {.0168f, .0270f}, {.0150f, .0290f}, {0, .0290f}}, .0010f, 52); fwd(g, 0, YF, .0f).mt(M_ALU_DARK).at(0, 0, .0215f).ring(.0174f, .0160f, .0030f, .0005f, 52); boltsCircle(fwd(g, .0290f, YF, 0), .0118f, 4, .0017f, F_SOCKET, -1, 45); for (int q = 0; q < 2; q++) { Mesh t; Pen k{&t, {}, M.inkB}; k.at((q ? .5f : -.5f) * PI * .0168f, 0, .0003f).text("J5", .0052f, 0, .17f); wrapTo(g, t, [](vec3 v) { float a = v.x / .0168f, r = .0168f + v.z; return v3(.0247f - v.y * 0 + v.y, YF + r * sinf(a) * -1.f, r * cosf(a)); }); } return id;
}
static Poly smoothPoly(const Poly& p, float r, int seg = 7) { Path q = fillet(to3(p), r, seg, true); Poly o; for (auto v : q) if (o.empty() || length(o.back() - v2(v.x, v.y)) > 1e-5f) o.push_back({v.x, v.y}); return o; }
// Clear pendant drop hanging along -Z from the point p: narrow neck, round belly of radius r, not touching anything but p
static void pendant(const Pen& g, vec3 p, float r) { const int nu = 36, nv = 30; float w = p.x * 900.f; g.mt(M_WATER).at(p.x, p.y, p.z + r * .85f).patch(nu, nv, [=](float u, float v) { float t = v * PI, a = u * TAU, q = r * 1.22f * sinf(t) * powf(cosf(t * .5f) * .92f + .08f, .75f) * (1 + .05f * cosf(a * 2 + w)), z = -r * 1.75f - r * cosf(t) * (t < PI * .5f ? .92f : 1.75f); return v3(q * cosf(a) + r * .10f * sinf(t) * sinf(w), q * sinf(a), z); }, {1, 1}, true); }
int handMesh(Scene& sc, const Mats& M) {    // rolls; +X = out through the fingers
    int id = sc.mesh("bot_hand"); Pen g = sc.pen(id, M_ALU_DARK); fwd(g, 0, 0, 0).lathe({{0, -.0014f}, {.0152f, -.0014f}, {.0165f, .0002f}, {.0165f, .0056f}, {.0145f, .0074f}, {0, .0074f}}, .0008f, 52); boltsCircle(fwd(g, .0070f, 0, 0), .0150f, 6, .0013f, F_SOCKET, -1, 30);
    // palm: machined spine between two cast halves, gasket in the split, steel nose plate
    g.mt(M_ALU).at(.0330f, 0, 0).box(.0530f, .0286f, .0050f, .0006f); g.mt(M_GASKET).at(.0330f, 0, 0).box(.0520f, .0280f, .0066f, .0002f); for (int s = -1; s <= 1; s += 2) { Poly o = smoothPoly({{.0070f, -.0140f}, {.0590f, -.0140f}, {.0590f, .0140f}, {.0070f, .0140f}}, .0034f, 6); g.mt(M.aluD).at(0, 0, s * .00935f).plate(o, .0121f, .0016f);
        for (int q = 0; q < 4; q++) lat(g, .0165f + q * .0110f, 0, s * .0094f, -1).mt(M_ALU_DARK).at(0, 0, .0142f).box(.0024f, .0082f, .0012f, .0004f); }                                                   // cooling ribs on the bare flank
    for (int s = -1; s <= 1; s += 2) { Pen p = g.at(T(.0330f, 0, s * .0154f) * (s > 0 ? Rx(0) : Rx(180))); p.edgeW = .0011f; p.mt(M.yellowS).at(0, 0, .0010f).plate(rrect(.0450f, .0236f, .0045f, 8), .0030f, .0010f, {movePoly(slot(.0150f, .0030f, 8), {.0105f, .0066f}), movePoly(slot(.0150f, .0030f, 8), {.0105f, -.0066f})}); p.mt(M_PLASTIC_BLACK).at(.0105f, 0, .0004f).face(rrect(.0180f, .0180f, 0)); for (int q = 0; q < 4; q++) screwPan(p.at((q & 1 ? 1 : -1) * .0192f, (q & 2 ? 1 : -1) * .0085f, .0025f), .0021f); if (s > 0) p.mt(M.inkB).at(T(-.0080f, .0f, .0026f)).text("MIST", .0066f, 0, .18f, 1, .0002f); else { warnTriangle(p.at(-.0110f, 0, .0025f), .0085f, M.inkB); } }
    // finger drive on the -Y flank: geared motor in a cradle, end cap, its cable looping back over the roll joint
    { Pen m = fwd(g, 0, -.0192f, 0); m.mt(M_STEEL_DARK).lathe({{0, .0120f}, {.0066f, .0120f}, {.0074f, .0128f}, {.0074f, .0400f}, {.0062f, .0410f}, {.0062f, .0440f}, {0, .0440f}}, .0005f, 40); m.mt(M_ALU).lathe({{.0074f, .0402f}, {.0083f, .0402f}, {.0083f, .0504f}, {.0076f, .0512f}, {0, .0512f}}, .0004f, 40); m.mt(M_STEEL_DARK).lathe({{.0072f, .0510f}, {.0072f, .0526f}, {.0066f, .0532f}, {.0032f, .0532f}, {.0030f, .0524f}, {0, .0524f}}, .0003f, 40); for (int i = 0; i < 3; i++) screwPan(m.at(Rz(i * 120.f + 20) * T(.0050f, 0, .0532f)), .0013f); m.mt(M_STEEL).at(0, 0, .0528f).cyl(.0016f, .0016f, .0002f, 20); m.mt(M_INK_RED).at(T(.0050f, 0, .0533f)).face(rrect(.0022f, .0006f, 0)); for (float x : {.0190f, .0340f}) { g.mt(M_ALU_DARK).at(x, -.0192f, 0).at(Ry(90)).ring(.0088f, .0073f, .0052f, .0006f, 40); for (int s = -1; s <= 1; s += 2) { g.mt(M_ALU_DARK).at(x, -.0150f, s * .0098f).box(.0052f, .0034f, .0048f, .0007f); screwSocket(lat(g, x, -.0167f, s * .0102f, -1), .0017f); } }
      for (int i = 0; i < 4; i++) g.mt(M_ALU).at(T(.0430f + i * .0020f, -.0192f, 0) * Ry(90)).ring(.0087f, .0080f, .0008f, .0002f, 40); lat(g, .0265f, -.0267f, 0, -1).mt(M_INK_WHITE).at(0, 0, .0001f).text("G1", .0034f, 0, .16f);
      m.mt(M_RUBBER_BLACK).lathe({{.0040f, .0122f}, {.0040f, .0090f}, {.0026f, .0070f}, {.0020f, .0070f}}, .0003f, 20); cable(g, {{.0095f, -.0192f, 0}, {.0060f, -.0194f, .0002f}, {.0030f, -.0202f, .0030f}, {.0030f, -.0190f, .0082f}, {.0085f, -.0160f, .0108f}, {.0130f, -.0135f, .0108f}}, .0017f, M_CABLE_BLACK); lat(g, .0128f, -.0140f, .0108f, -1).mt(M_RUBBER_BLACK).lathe({{.0040f, 0}, {.0036f, .0014f}, {.0018f, .0018f}}, .0003f, 20); }
    // nose plate with the crank slots, finger clevises with rounded lugs, torsion springs
    { Poly n = smoothPoly({{-.0125f, -.0235f}, {.0125f, -.0235f}, {.0125f, .0235f}, {-.0125f, .0235f}}, .0050f, 8); std::vector<Poly> sl; for (int s = -1; s <= 1; s += 2) sl.push_back(movePoly(rrect(.0070f, .0080f, .0015f, 4), {0, s * .0065f})); Pen f = fwd(g, .0618f, 0, 0); f.edgeW = .0008f; f.mt(M_STEEL).plate(n, .0040f, .0007f, sl); f.mt(M_PLASTIC_BLACK).at(0, 0, -.0016f).face(rrect(.0180f, .0300f, 0)); for (int s = -1; s <= 1; s += 2) screwSocket(f.at(0, s * .0205f, .0020f), .0021f); }
    for (int s = -1; s <= 1; s += 2) { for (int q = -1; q <= 1; q += 2) { Poly l; l.push_back({.0636f, -.0066f}); for (int i = 0; i <= 14; i++) { float a = lerp(-90, 90, i / 14.f) * DEG; l.push_back({.0720f + .0056f * cosf(a), .0056f * sinf(a)}); } l.push_back({.0636f, .0066f}); g.at(T(0, q * .0127f, s * .0125f) * Rx(90)).mt(M_ALU_DARK).plate(l, .0032f, .0007f); Pen h = lat(g, .0720f, q * .0143f, s * .0125f, q); h.mt(M_STEEL).lathe({{.0040f, 0}, {.0040f, .0006f}, {.0030f, .0014f}, {0, .0016f}}, .0002f, 24); if (q < 0) h.mt(M_STEEL_DARK).at(0, 0, .0004f).torus(.0037f, .0004f, 24, 6); }
        g.mt(M_STEEL).at(T(.0720f, 0, s * .0125f) * Rx(90)).cyl(.0022f, .0290f, .0004f, 18); springCoil(g.at(T(.0720f, .0111f, s * .0125f) * Rx(90) * T(0, 0, 0)), .0030f, .0004f, .0030f, 4.f, M_STEEL); }
    // mist head on the +Y flank: hose barb, solenoid valve, stainless lance, brass nozzle in a guard ring
    { Pen b = g.at(0, NOZZLE.y, 0); b.mt(M_ALU).at(.0540f, -.0050f, 0).box(.0110f, .0120f, .0110f, .0014f); screwSocket(b.at(.0540f, -.0010f, .0055f), .0020f); Pen a = fwd(b, 0, 0, 0); a.mt(M_PLASTIC_BLACK).at(0, 0, .0420f).plate(smoothPoly({{-.0066f, -.0066f}, {.0066f, -.0066f}, {.0066f, .0066f}, {-.0066f, .0066f}}, .0018f, 5), .0160f, .0008f); a.mt(M_STEEL_DARK).at(T(.0062f, 0, .0420f) * Ry(90)).lathe({{.0054f, 0}, {.0054f, .0062f}, {.0046f, .0072f}, {0, .0072f}}, .0005f, 32); a.at(T(.0135f, 0, .0420f) * Ry(90)).mt(M_STEEL).plate(ngon(.0022f, 6), .0014f, .0003f);
      a.mt(M_BRASS).at(0, 0, .0315f).plate(ngon(.0052f, 6), .0050f, .0006f); a.mt(M_BRASS).lathe({{.0030f, .0240f}, {.0038f, .0255f}, {.0030f, .0268f}, {.0038f, .0282f}, {.0032f, .0296f}}, .0002f, 20); a.mt(M_BRASS).at(0, 0, .0530f).plate(ngon(.0056f, 6, 14), .0060f, .0006f); a.mt(M_STEEL).at(0, 0, .0245f).ring(.0043f, .0034f, .0030f, .0004f, 24);
      a.mt(M_STEEL).at(0, 0, .0955f).cyl(.0030f, .0810f, .0003f, 28); a.mt(M_ALU_DARK).at(0, 0, .0900f).ring(.0046f, .0029f, .0060f, .0006f, 28); Pen br = b.at(.0900f, 0, 0); br.mt(M_ALU_DARK).at(-.0085f, -.0062f, 0).at(Rz(24)).box(.0220f, .0022f, .0050f, .0005f); a.mt(M_BRASS).at(0, 0, .1390f).plate(ngon(.0068f, 6, 6), .0070f, .0008f);
      a.mt(M_BRASS).lathe({{.0054f, .1420f}, {.0054f, .1510f}, {.0046f, .1522f}, {.0046f, .1560f}, {.0038f, .1574f}, {.0024f, .1574f}, {.0019f, .1562f}, {0, .1562f}}, .0003f, 40); a.mt(M_STEEL).at(0, 0, .1566f).cyl(.0010f, .0030f, .0003f, 14); for (int i = 0; i < 24; i++) a.mt(M_BRASS).at(Rz(i * 15.f) * T(.0054f, 0, .1466f)).box(.0007f, .0008f, .0064f, .0002f); a.mt(M_RUBBER_BLACK).at(0, 0, .1428f).torus(.0058f, .0008f, 32, 8);
      a.mt(M_STEEL).at(0, 0, .1560f).torus(.0090f, .0007f, 48, 8); for (int i = 0; i < 3; i++) { Pen q = a.at(Rz(i * 120.f + 90)); q.mt(M_STEEL).tube(fillet({{.0055f, 0, .1405f}, {.0090f, 0, .1420f}, {.0090f, 0, .1560f}}, .003f, 5), .0007f, 8); }
      cable(g, {{.0110f, NOZZLE.y, -HS}, {.0160f, NOZZLE.y, -.0046f}, {.0210f, NOZZLE.y, -.0012f}, {.0270f, NOZZLE.y, 0}}, HR, M.hose); cable(g, {{.0110f, NOZZLE.y, HS}, {.0200f, NOZZLE.y, .0066f}, {.0300f, NOZZLE.y - .0010f, .0100f}, {.0380f, NOZZLE.y - .0010f, .0104f}, {.0410f, NOZZLE.y, .0062f}}, .0022f, M_CABLE_BLACK);
      // water gathers on the ring and the nut
      pendant(g, {.1560f, NOZZLE.y, -.0097f}, .0027f); pendant(g, {.1430f, NOZZLE.y + .0004f, -.0067f}, .0021f); pendant(g, {.1562f, NOZZLE.y + .0086f, -.0046f}, .0014f); }
    { Pen c = g.at(T(.0130f, .0140f, 0) * Rx(-90)); c.mt(M_ALU_DARK).at(0, 0, .0044f).box(.0072f, .0230f, .0020f, .0006f); c.mt(M_ALU_DARK).at(0, 0, .0010f).box(.0060f, .0100f, .0060f, .0008f); for (int s = -1; s <= 1; s += 2) { c.mt(M_RUBBER_BLACK).at(T(0, -s * HS, .0105f) * Ry(90)).ring(.0050f, .0032f, .0072f, .0006f, 24); c.mt(M_ALU_DARK).at(T(0, -s * HS, .0105f) * Ry(90)).ring(.0060f, .0049f, .0058f, .0005f, 28); } }
    return id;
}
int fingerMesh(Scene& sc, const Mats& M) {  // compliant rib finger in cast silicone: contact face at z=0 looking to -Z, back tapers to the tip
    int id = sc.mesh("bot_finger"); Pen g = sc.pen(id, M.silicone); auto top = [](float x) { return lerp(.0166f, .0058f, saturate(x / .060f)); };
    Poly o = smoothPoly({{-.0060f, 0}, {.0672f, 0}, {.0690f, .0036f}, {.0610f, .0066f}, {.0300f, .0119f}, {.0020f, .0172f}, {-.0060f, .0150f}}, .0030f, 9); std::vector<Poly> h; float x0 = .0066f; for (int i = 0; i < 5; i++) { float w = .0096f - i * .0005f, x1 = x0 + w; h.push_back(smoothPoly({{x0 + .0008f, .0022f}, {x1, .0022f}, {x1 + .0020f, top(x1 + .002f) - .0020f}, {x0 + .0030f, top(x0 + .003f) - .0020f}}, .0011f, 5)); x0 = x1 + .0016f; }
    { Pen k = g.at(Rx(90)); k.edgeW = .0004f; k.plate(o, .0210f, .0017f, h); }
    // moulding: parting line round the edge, size mark, thumb-worn overmoulded pad with sipes, green sap at the tip
    { Path e; for (auto q : o) e.push_back({q.x, 0, q.y}); std::vector<vec2> c; for (int i = 0; i < 8; i++) c.push_back(v2(cosf(TAU * i / 8), sinf(TAU * i / 8)) * .00028f); g.tube(e, .00028f, 6, true); }
    { Pen q = g.at(T(.0170f, 0, .0144f) * Ry(10.6f)); q.at(0, 0, .0003f).plate(rrect(.0150f, .0090f, .0020f), .0008f, .0003f); q.mt(M.pad).at(0, 0, .0007f).text("S-4", .0046f, 0, .18f, 1, .0002f); }
    size_t pv = g.m->P.size(), pv0 = pv; g.mt(M.padS).at(.0345f, 0, -.0003f).plate(rrect(.0610f, .0186f, .0030f, 6), .0014f, .0005f); for (int i = 0; i < 17; i++) { float x = .0072f + i * .0034f, wear = expf(-sqr((x - .046f) / .012f)), hh = .0011f - .0007f * wear; Path r; for (int k = 0; k <= 12; k++) { float t = k / 12.f - .5f; r.push_back({x + .0012f * cosf(t * PI) * 1.f, t * .0172f, -.0010f}); } std::vector<vec2> c = {{-.0010f, 0}, {.0010f, 0}, {.0006f, hh}, {-.0006f, hh}}; g.mt(M.padS).sweep(r, prof(c, .0004f, true, 28, 2), false, {0, 0, -1}); } for (size_t i = pv; i < g.m->P.size(); i++) { vec3 q = g.m->P[i]; g.m->A[i] = {clampf(1.25f * smoothstep(.012f, .050f, q.x) * (.30f + 1.0f * soft(q, 105.f, 3.f)) * smoothstep(.0100f, .0055f, fabsf(q.y)) + .12f, 0.f, 1.f), 0}; }   // sap and soil worked into the tip, fading towards the root

    // outer faces: two moulded rails; edges and tip rubbed paler and glossier (A.x drives the shader's soft wear)
    for (int q = -1; q <= 1; q += 2) { Path r; for (int i = 0; i <= 14; i++) { float x = lerp(.0290f, .0600f, i / 14.f); r.push_back({x, q * .0062f, lerp(.0121f, .0069f, (x - .0300f) / .0310f) + .0002f}); } std::vector<vec2> c; for (int i = 0; i < 10; i++) c.push_back(v2(cosf(TAU * i / 10), sinf(TAU * i / 10)) * .0009f); g.sweep(r, prof(c, 0, true, 60)); }
    // cast silicone is thickest at the root and thin at walls, edges and tip, where light gets through: A.x lifts and glosses those parts. The finger narrows to a rounded tip.
    { Mesh fine; { Pen fp{&fine, {}, 0}; wrapTo(fp, sc.meshes[id], [](vec3 q) { return q; }, 1.f, .0030f); } fine.name = sc.meshes[id].name; sc.meshes[id] = std::move(fine); (void)pv0; std::vector<uint8_t> sil(sc.meshes[id].P.size(), 0); { Mesh& mm = sc.meshes[id]; for (size_t t = 0; t < mm.M.size(); t++) if (mm.M[t] == M.silicone) for (int k = 0; k < 3; k++) sil[mm.I[3 * t + k]] = 1; }
      Mesh& fm = sc.meshes[id]; for (size_t i = 0; i < fm.P.size(); i++) { vec3& q = fm.P[i]; if (sil[i]) { float back = lerp(.0166f, .0058f, saturate(q.x / .060f)), rim = fminf2(fabsf(q.z), fabsf(back - q.z)); fm.A[i].x = saturate(.34f + .52f * smoothstep(.018f, .066f, q.x) + .40f * smoothstep(.0034f, .0006f, rim) + .30f * smoothstep(.0080f, .0104f, fabsf(q.y))); } float k = smoothstep(.022f, .068f, q.x); q.y *= 1 - .34f * k * k; if (sil[i]) { const vec4 nick[] = {{.0480f, .0105f, .0004f, .0017f}, {.0585f, -.0098f, .0062f, .0014f}, {.0300f, -.0105f, .0118f, .0021f}, {.0390f, .0100f, .0098f, .0013f}}; for (auto& c : nick) { vec3 d = (q - v3(c.x, c.y, c.z)) / v3(.45f, 1.f, 1.f); float l = length(d); if (l < c.w) q.y -= signf(c.y) * (c.w - l) * .85f; } } } sc.meshes[id].renormal(44); }
    for (int i = 0; i < 5; i++) { float x = .0320f + i * .0062f; g.at(T(x, 0, lerp(.0118f, .0068f, (x - .0300f) / .0310f) + .0002f) * Ry(9.5f)).box(.0016f, .0106f, .0010f, .0004f); }
    // carrier, crank heel that disappears into the nose plate
    g.mt(M_ALU_DARK).at(T(-.0012f, 0, .0078f)).box(.0104f, .0218f, .0112f, .0014f, 2); for (int s = -1; s <= 1; s += 2) { screwSocket(lat(g, .0012f, s * .0108f, .0105f, s), .0019f); screwSocket(lat(g, -.0032f, s * .0108f, .0060f, s), .0019f); } g.mt(M_STEEL).at(T(0, 0, 0) * Rx(90)).cyl(.0040f, .0200f, .0006f, 24); g.mt(M_STEEL).at(-.0062f, 0, -.0034f).box(.0130f, .0050f, .0052f, .0009f);
    return id;
}

// ================================================================ flexible runs between moving parts
static Path bez(vec3 a, vec3 da, vec3 b, vec3 db, float ha, float hb, int n) { Path p; vec3 c0 = a + da * ha, c1 = b - db * hb; for (int i = 0; i <= n; i++) { float t = (float)i / n, u = 1 - t; p.push_back(a * (u * u * u) + c0 * (3 * u * u * t) + c1 * (3 * u * t * t) + b * (t * t * t)); } return p; }
void dress(Mesh& m, const ArmFrames& f, int hoseMat) {
    m.P.clear(); m.N.clear(); m.UV.clear(); m.A.clear(); m.I.clear(); m.M.clear(); Pen g{&m, {}, M_CABLE_BLACK}; Path sh[2], el[2], wr[2];
    for (int i = 0; i < 2; i++) {
        float s = i ? 1.f : -1.f, r = i ? HR : CR; g.mat = i ? hoseMat : M_CABLE_BLACK;
        // turret exit -> upper arm
        { Xf ex = f.turret * T(-.0245f, -.0140f, .0235f) * Rz(198) * Ry(-14) * T(.0130f, -s * HS, 0); vec3 a = ex.pos(), da = ex.dir({1, 0, 0}), b = f.upper.pt({.0790f, YU + s * HS, UA + CZ}), db = f.upper.dir({1, 0, 0}); float L = length(b - a); sh[i] = bez(a, da, b, db, .30f * L + .004f, .40f * L, 30); g.tube(sh[i], r, 14, false, false); }
        // round the outside of the elbow
        { vec3 a = f.upper.pt({L1 - .0640f, YU + s * HS, UB + CZ}), da = f.upper.dir({1, 0, 0}), b = f.fore.pt({.0660f, YF + s * HS, FA + CZ}), db = f.fore.dir({1, 0, 0}), zu = f.upper.dir({0, 0, 1}), zf = f.fore.dir({0, 0, 1}); vec3 bis = normalize((zu + zf) * .9f + (da - db) * .5f), y = f.upper.dir({0, 1, 0}), c = f.upper.pt({L1, (YU + YF) * .5f + s * HS, 0});
          float open = saturate(length(da + db) * .5f); vec3 k = c + bis * (.0540f + .0130f * open + .0020f * s), t = normalize(cross(y, bis)); t = normalize(t + y * .55f); float h1 = length(k - a) * .50f, h2 = length(b - k) * .50f; Path p = bez(a, da, k, t, h1, h1, 20), q = bez(k, t, b, db, h2, h2, 20); p.insert(p.end(), q.begin() + 1, q.end()); el[i] = p; g.tube(p, r, 14, false, false); }
        // past the wrist on the +Y flank
        { vec3 a, da = f.fore.dir({1, 0, 0}), b = f.hand.pt({.0110f, NOZZLE.y, -s * HS}), db = f.hand.dir({1, 0, 0}); a = f.fore.pt({L2 - .0600f, YF + FB + CZ, s * -HS}); vec3 y = f.fore.dir({0, 1, 0}), k = f.fore.pt({L2, YF + .0430f, 0}) + (f.fore.dir({0, 0, -1}) + f.wrist.dir({0, 0, -1})) * (s * .0010f), t = normalize(da + db * .999f + y * .001f); float h = .47f * length(k - a), h2 = .47f * length(b - k); Path p = bez(a, da, k, t, h, h, 16), q = bez(k, t, b, db, h2, h2, 16); p.insert(p.end(), q.begin() + 1, q.end()); wr[i] = p; g.tube(p, i ? r : .0030f, 14, false, false); }
    }
    g.mat = M_PLASTIC_GREY; spiral(g, sh[0], sh[1], 11, CR, 3, 27); spiral(g, el[0], el[1], 21, CR, 4, 37);
    // body gland -> back of the head, with enough slack to look round
    { vec3 a = {.108f, -.046f, DECK + .0140f}, b = f.head.pt({-.0660f, 0, EYE.z - .0205f}), db = f.head.dir({1, 0, 0}); float L = length(b - a); g.mat = M_CABLE_BLACK; g.tube(bez(a, normalize(v3(-.25f, -.12f, 1)), b, db, .044f + .12f * L, .050f, 34), .0031f, 14, false, false); }
}
}  // namespace bot
static void one(Scene& sc, int m, Xf x = Xf{}) { int i = sc.add(m, x, 3.1f); sc.inst[i].tint = 0; }
namespace bot { Mats mats(Scene& sc); }
static void demoHead(Scene& sc) { using namespace bot; Mats M = mats(sc); one(sc, neckMesh(sc, M)); Xf h = T(0, 0, ZP); one(sc, headMesh(sc, M), h); int e = eyeMesh(sc, M); for (int s = 1; s >= -1; s -= 2) { Xf x = h * T(EYE.x, s * EYE.y, EYE.z); one(sc, lidMesh(sc, M, s), x * Ry(s < 0 ? 2.5f : 0)); one(sc, e, x); } }
static void armFrames(bot::ArmFrames& f, const float* q) { using namespace bot; float a1 = 180 - q[1]; f.neck = T(5, 0, 0); f.head = f.neck; f.turret = Rz(q[0]); f.upper = f.turret * T(0, 0, ZS) * Ry(-a1); f.fore = f.upper * T(L1, 0, 0) * Ry(180 - q[2]); f.wrist = f.fore * T(L2, 0, 0) * Ry(q[3] - W0); f.hand = f.wrist * T(WX, YF, 0) * Rx(q[4]); }
static void demoArm(Scene& sc) {
    using namespace bot; Mats M = mats(sc); ArmFrames f; float q[5] = {0, 78, 118, 152, 0}; armFrames(f, q); one(sc, turretMesh(sc, M), f.turret); one(sc, upperMesh(sc, M), f.upper); one(sc, foreMesh(sc, M), f.fore); one(sc, wristMesh(sc, M), f.wrist); one(sc, handMesh(sc, M), f.hand); int k = fingerMesh(sc, M); one(sc, k, f.hand * T(.072f, 0, .0125f) * Ry(-10)); one(sc, k, f.hand * T(.072f, 0, 0) * Rx(180) * T(0, 0, .0125f) * Ry(-10));
    int d = sc.mesh("dress"); f.neck = T(NX - AX, 0, -DECK); f.head = f.neck; dress(sc.meshes[d], f, M.hose); Mesh& m = sc.meshes[d]; size_t keep = m.M.size() - 34 * 28; m.M.resize(keep); m.I.resize(keep * 3); one(sc, d);
}
static void demoGrip(Scene& sc) { using namespace bot; Mats M = mats(sc); one(sc, wristMesh(sc, M), T(-WX, -YF, 0)); one(sc, handMesh(sc, M)); int k = fingerMesh(sc, M); one(sc, k, T(.072f, 0, .0125f) * Ry(-13)); one(sc, k, T(.072f, 0, 0) * Rx(180) * T(0, 0, .0125f) * Ry(-13)); }
REGISTER_ASSET("robot/head", demoHead)
REGISTER_ASSET("robot/arm", demoArm)
REGISTER_ASSET("robot/gripper", demoGrip)
