// Station exterior: assembly and registration of the spine families.
#include "ext_spine_util.h"
using namespace ext;
// hard sun for the stand-alone views, so relief reads the way it does in orbit
static void sun(Scene& sc, vec3 d = {.45f, -.62f, .50f}) { sc.sunDir = normalize(d); sc.sunL = v3(3.6f, 3.5f, 3.35f); }
static void aBoxes(Scene& sc) { Ctx c(sc); sun(sc); for (int k = 0; k < BOX_KINDS; k++) c.add(boxMesh(c, k, k == 0 ? 2 : k % 3 == 1 ? 3 : 0), T((k % 5 - 2) * 1.75f, (1 - k / 5) * 1.6f, 0), k * 3.1f); c.add(boxMesh(c, 10, 1), T(3.5f, -1.6f, 0), 4); int f = c.mesh("deck", [&](Pen g) { g.mt(M_GREY_EXT).at(0, 0, -.03f).box(9.4f, 5.4f, .06f, .01f); }); c.add(f, Xf{}, 0); }
REGISTER_ASSET("ext/greeble_box", aBoxes)
static void aTank(Scene& sc) { Ctx c(sc); sun(sc); c.add(tankMesh(c, 0), T(0, 1.6f, 0), 1); c.add(tankMesh(c, 1), T(-1.9f, -1.6f, -.65f), 2); c.add(tankMesh(c, 2), T(2.f, -1.6f, -.25f), 3); }
REGISTER_ASSET("ext/tank", aTank)
static void aAnt(Scene& sc) { Ctx c(sc); sun(sc); buildAntennaDish(c, T(-3.4f, 0, 0), -60, 35, 1); buildAntennaMast(c, T(0, 0, 0), 2); buildWhips(c, T(3.6f, 0, 0), 3); }
REGISTER_ASSET("ext/antenna", aAnt)
static void aPod(Scene& sc) { Ctx c(sc); sun(sc); buildThrusterPod(c, Xf{}, 1); }
REGISTER_ASSET("ext/thruster_pod", aPod)
static void truss3(Ctx& c, int n, float x0) { c.add(trussFrame(c), T(x0 + 4 * n, 0, 0), 9); for (int i = 0; i < n; i++) { float x = x0 + 4 * i; c.add(trussBay(c, i % 3), T(x, 0, 0), i * 2.3f); c.add(trussTray(c, i % 3), T(x, -.6f, TR + .19f), i * 1.7f); c.add(trussTray(c, (i + 1) % 3), T(x, 0, 0) * Rx(90) * T(0, .3f, TR + .19f), i * 1.9f); c.add(railRun(c), T(x, .75f, TR + .10f), i); } }
static void aTruss(Scene& sc) { Ctx c(sc); sun(sc); truss3(c, 3, -6); c.add(boxMesh(c, 0), T(-3.9f, -TR - .16f, -.95f) * Rx(90), 1); c.add(boxMesh(c, 9), T(.4f, -TR - .16f, -.95f) * Rx(90), 2); c.add(c.mesh("keel_hangers", [&](Pen g) { for (int i = 0; i < 4; i++) { float x = -6 + 3.f * i + (i == 3 ? -.0f : 0); for (int s = -1; s <= 1; s += 2) { vec3 lo = {x, s * .5f, -3.5f}; bx(g.mt(M_TITANIUM).at(x, s * .5f, -3.44f), {.20f, .17f, .14f}, .014f); for (int e = 0; e < 2; e++) { float tx = -6 + 4.f * std::clamp((int)roundf((x + 6 + (e ? 1.6f : -1.6f)) / 4.f), 0, 3); vec3 up = {tx, s * 1.62f, -2.06f}; if (e && fabsf(tx - (-6 + 4.f * std::clamp((int)roundf((x + 6 - 1.6f) / 4.f), 0, 3))) < .1f) up = {x, s * .55f, -1.92f}; strut(g, lo + v3(0, 0, .10f), up, .045f, c.bw[e]); bx(g.mt(M_ALU_DARK).at(up.x, up.y, up.z + .06f), {.18f, .16f, .14f}, .012f); } } } }), Xf{}, 5); c.add(keelBay(c, 0), T(-6, 0, -4.f), 1); c.add(keelBay(c, 1), T(-3, 0, -4.f), 2); c.add(keelBay(c, 0), T(0, 0, -4.f), 3); }
REGISTER_ASSET("ext/truss", aTruss)
static void aRad(Scene& sc) { Ctx c(sc); sun(sc); buildRadiator(c, Xf{}, 1, 1); }
REGISTER_ASSET("ext/radiator", aRad)
static void aSolar(Scene& sc) { Ctx c(sc); sun(sc); buildSolarWing(c, Xf{}, 1); }
REGISTER_ASSET("ext/solar_wing", aSolar)
static void aCore(Scene& sc) { Ctx c(sc); sun(sc, {.45f, -.75f, .35f}); buildCoreModules(c, Xf{}); }
REGISTER_ASSET("ext/core_module", aCore)
static void aPower(Scene& sc) { Ctx c(sc); sun(sc, {-.35f, -.72f, .5f}); for (int i = 0; i < 7; i++) c.add(trussBay(c, i % 3), T(-36.f + 4 * i, 0, 0), i * 2.3f); c.add(trussFrame(c), T(-8.f, 0, 0), 9); buildPowerModule(c, Xf{}); }
REGISTER_ASSET("ext/power_module", aPower)

// ------------------------------------------------------------------ assembly
void ext::spineImpl(Ctx& c, const Xf& r) {
    // pair of beams from a main batten to the mid-bay batten; everything bolted to a truss face stands on one. Centre at bay + 1 or bay + 3.
    auto mount = [&](float y) { return c.mesh("truss_mount" + std::to_string((int)(y * 100)), [&](Pen g) { for (int s = -1; s <= 1; s += 2) { bx(g.mt(M_ALU).at(0, s * y, TR + .135f), {2.16f, .09f, .13f}, .010f); bx(g.mt(M_ALU_DARK).at(0, s * y, TR + .197f), {2.16f, .13f, .012f}, .003f); for (int e = -1; e <= 1; e += 2) { bx(g.mt(M_ALU_DARK).at(e * 1.0f, s * y, TR + .03f), {.17f, .16f, .16f}, .012f); stud(g.at(e * 1.0f + .05f, s * y, TR + .203f), .016f); stud(g.at(e * 1.0f - .05f, s * y, TR + .203f), .016f); } } }); };
    Rng R(77); auto box = [&](int k, vec3 p, int face, float rot, float seed) { c.add(boxMesh(c, k, k == 0 && hashf((uint32_t)seed, 5u) < .30f ? 2 : hashf((uint32_t)seed, 6u) < .5f ? 3 : 0), r * Rx(90.f * face) * T(p.x, p.y, TR + .20f) * Rz(rot), seed, hashf((uint32_t)(seed * 57), 3) * 2 - 1); c.add(mount(.27f), r * Rx(90.f * face) * T(p.x, p.y, 0), seed); };   // face 0 = +Z, 1 = -Y, 2 = -Z, 3 = +Y; p.y along the face
    for (int i = 0; i < 22; i++) { float x = -92.f + 4 * i; int v = hash3(i, 1, 2) % 3; c.add(trussBay(c, v), r * T(x, 0, 0), i * 2.3f, R.r(-.7f, .7f)); bool pm = x > -28 && x < -14.5f;
        if (!pm) { c.add(trussTray(c, hash3(i, 2, 2) % 3), r * T(x, -.65f, TR + .19f), i * 1.7f); c.add(railRun(c), r * T(x, .78f, TR + .10f), i); if (i > 1) c.add(trussTray(c, hash3(i, 3, 2) % 3), r * Rx(90) * T(x, 1.12f, TR + .19f), i * 1.9f); if (i > 1) c.add(trussTray(c, hash3(i, 4, 2) % 3), r * Rx(-90) * T(x, -1.12f, TR + .19f), i * 2.9f); if (i != 20) c.add(railRun(c), r * Rx(180) * T(x, -.3f, TR + .10f), i + 50.f); }
        if (x < -34.5f || x > -12) for (int f = 1; f < 4; f++) for (int h = 0; h < 2; h++) if ((f == 2 ? i != 0 && !(i == 6 && !h) && !(i == 20 && h) : i > 1 && !(i == 20 && h)) && R.p(f == 2 ? .42f : .5f)) { static const int pool[] = {0, 1, 3, 4, 5, 8, 9, 12, 0, 2}; int k = pool[R.i(10)]; box(k, {x + 1.0f + 2.0f * h, f == 2 ? (h ? 1.05f : -1.05f) : (f == 1 ? -.95f : .95f), 0}, f, R.p(.5f) ? 180.f : 0.f, 100.f + i * 9 + f * 3 + h); } }
    int cap = c.mesh("truss_cap", [&](Pen g) { for (int k = 0; k < 4; k++) { float sy = k & 1 ? 1 : -1, sz = k & 2 ? 1 : -1; bx(g.mt(M_ALU).at(0, sy * TR, sz * TR), {.40f, .36f, .36f}, .03f); g.mt(M_STEEL).at(T(-.24f, sy * TR, sz * TR) * Ry(90)).cyl(.11f, .12f, .012f, 24); strut(g, {0, sy * (TR - .15f), sz * (TR - .15f)}, {-.05f, sy * .5f, sz * .5f}, .05f, M_TITANIUM); } bx(g.mt(c.white[1]).at(-.08f, 0, 0), {.16f, 1.5f, 1.5f}, .03f); studRing(g.at(T(-.16f, 0, 0) * Ry(-90)), .62f, 16, .03f); hazardBar(g.at(T(-.161f, 0, -.60f) * Ry(-90) * Rz(-90)), 1.3f, .16f, .2f); Pen p = g.at(T(-.161f, 0, .25f) * Ry(-90) * Rz(-90)); p.mt(M_INK_BLACK).text("AFT", .32f); p.at(0, -.42f, 0).mt(M_INK_BLACK).text("LANTERN-4", .16f); });
    c.add(cap, r * T(-92.f, 0, 0), 2); for (int s = -1; s <= 1; s += 2) { buildThrusterPod(c, r * T(-91.f, s * (TR + .2f), 0) * Rx(-90.f * s), 3.f + s); c.add(mount(.36f), r * Rx(-90.f * s) * T(-91.f, 0, 0), s); } buildThrusterPod(c, r * Rx(180) * T(-91.f, .8f, TR + .20f), 6.f); c.add(mount(.36f), r * Rx(180) * T(-91.f, .8f, 0), 4);
    buildPowerModule(c, r); buildCoreModules(c, r);
    // tanks: gold cluster round the truss between the bus yard and the core, helium spheres and cryo tanks along the core
    const float td[] = {45, 135, 225, 315}; for (int k = 0; k < 4; k++) { c.add(tankMesh(c, 0), r * T(-7.2f, 0, 0) * Rx(td[k] - 90) * T(0, 0, TR * 1.4142f + 1.90f), 11.f * k + 1, R.r(-1, 1)); }
    int cr = c.mesh("tank_corner", [&](Pen g) { for (float x : {-1.17f, 1.17f}) for (int s = -1; s <= 1; s += 2) { bx(g.mt(M_ALU_DARK).at(x, s * .55f, .12f), {.26f, 1.2f, .12f}, .014f); strut(g, {x, s * .98f, .06f}, {x, s * .16f, -.10f}, .05f, M_TITANIUM); strut(g, {x, s * 1.0f, .06f}, {x + .3f, s * .62f, -.52f}, .045f, M_TITANIUM); } }); for (int k = 0; k < 4; k++) c.add(cr, r * T(-7.2f, 0, 0) * Rx(td[k] - 90) * T(0, 0, TR * 1.4142f + .03f), k);
    auto pads = [&](int k) { return c.mesh("tank_pads" + std::to_string(k), [&](Pen g) { struct F { float x, y, z, h; }; std::vector<F> f; if (k == 0) f = {{1.166f, 1.064f, -1.75f, .34f}, {.616f, .616f, -1.71f, .16f}}; else if (k == 1) f = {{1.2f, .45f, -1.11f, .10f}, {.4f, .45f, -1.11f, .10f}}; else f = {{.7425f, .874f, -1.5f, .24f}, {.1925f, .506f, -1.46f, .13f}}; for (auto& q : f) for (int i = 0; i < 4; i++) { Pen p = g.at((i & 1 ? 1 : -1) * q.x, (i & 2 ? 1 : -1) * q.y, q.z - q.h * .5f + .015f); bx(p.mt(M_ALU_DARK), {.26f, .22f, q.h}, .012f); bx(p.mt(M_ALU).at(0, 0, q.h * .5f - .012f), {.30f, .26f, .024f}, .005f); } }); };
    for (int s = -1; s <= 1; s += 2) { c.add(tankMesh(c, s > 0 ? 2 : 3), r * Rx(s * 34.f) * T(53.9f, 0, 2.3f + 1.52f), 71.f + s, .4f * s); c.add(pads(2), r * Rx(s * 34.f) * T(53.9f, 0, 2.3f + 1.52f), s); c.add(tankMesh(c, 1), r * Rx(s * 48.f) * T(80.6f, 0, 2.22f + 1.10f), 81.f + s, .3f * s); c.add(pads(1), r * Rx(s * 48.f) * T(80.6f, 0, 2.22f + 1.10f), s); }
    c.add(tankMesh(c, 0), r * Rx(180) * T(31.f, 0, 2.2f + 1.76f), 91, .5f); c.add(tankMesh(c, 0), r * Rx(180) * T(66.5f, .0f, 2.3f + 1.76f), 95, -.6f); c.add(pads(0), r * Rx(180) * T(31.f, 0, 2.2f + 1.76f), 1); c.add(pads(0), r * Rx(180) * T(66.5f, .0f, 2.3f + 1.76f), 2);
    // radiators: three wings just forward of the power module, in the gaps between the tanks; clear of the mirror at every film attitude
    for (int f = 1; f < 4; f++) c.add(mount(.40f), r * Rx(90.f * f) * T(-9.f, 0, 0), f); buildRadiator(c, r * T(-9.f, -TR - .32f, 0) * Rz(180), 5, 3, 0); buildRadiator(c, r * T(-9.f, TR + .32f, 0), 3, 0, 14); buildRadiator(c, r * T(-9.f, 0, -TR - .32f) * Rx(-90), 7, 1, -30);
    // auxiliary solar wings, turned towards the sun so their faces show from the dock
    int bracket = c.mesh("wing_bracket", [&](Pen g) { for (int s = -1; s <= 1; s += 2) { strut(g, {s * .7f, -1.0f, -.30f}, {s * .22f, -.06f, 0}, .05f, M_TITANIUM); strut(g, {s * .7f, -1.0f, .30f}, {s * .22f, -.06f, 0}, .05f, M_TITANIUM); bx(g.mt(M_ALU).at(s * .7f, -.97f, 0), {.30f, .12f, .74f}, .02f); for (int i = 0; i < 4; i++) stud(g.at(T(s * .7f + (i & 1 ? .10f : -.10f), -.91f, i & 2 ? .30f : -.30f) * Rx(-90)), .018f); } bx(g.mt(M_ALU_DARK).at(0, -.06f, 0), {.95f, .12f, .95f}, .02f); });
    for (int s = -1; s <= 1; s += 2) { Xf W = r * T(72.6f, 0, .14f) * (s > 0 ? Xf{} : Rz(180)) * T(0, 3.28f, 0); c.add(bracket, W, s); buildSolarWing(c, W * Ry(s > 0 ? 33.f : -33.f), 11 + s); }
    // antennas
    buildAntennaDish(c, r * T(40.7f, 0, 3.05f), -36, 20, 5); buildAntennaMast(c, r * Rx(-34.f) * T(63.4f, 0, 2.385f), 6);
    c.add(c.mesh("antenna_pads", [&](Pen g) { g.at(40.7f, 0, 0).mt(M_ALU).lathe({{.66f, 2.86f}, {1.0f, 2.86f}, {1.0f, 2.93f}, {.80f, 3.055f}, {.66f, 3.055f}, {.66f, 2.86f}}, .008f, 64); studRing(g.at(40.7f, 0, 2.93f), .94f, 18, .016f); for (int s = -1; s <= 1; s += 2) bx(g.at(Rx(-34.f)).mt(M_ALU_DARK).at(63.4f, s * .30f, 2.30f), {.80f, .24f, .20f}, .01f); g.at(56.5f, 0, -2.24f).mt(M_ALU_DARK).lathe({{0, -.09f}, {.98f, -.09f}, {1.02f, -.06f}, {.92f, .20f}}, .008f, 48); }), r, 3);
     buildWhips(c, r * radial(75.6f + 1.9f, 2.24f, 90), 7); buildWhips(c, r * Rx(180) * T(-67.f, .90f, TR + .20f), 8); c.add(mount(.18f), r * Rx(180) * T(-67.f, .90f, 0), 5); buildAntennaDish(c, r * Rx(180) * T(56.5f, 0, 2.33f) * S(1.35f), 50, -2, 9);
    // attitude thrusters near the dock, at the four corners
    for (int k = 0; k < 4; k++) buildThrusterPod(c, r * radial(84.4f, 2.24f, 45 + 90.f * k), 20.f + k);
}
void buildSpine(Scene& sc, const Xf& root) { Ctx c(sc); spineImpl(c, root); }
// Stand-ins so the exterior viewer links without the other builders' files.
__attribute__((weak)) void buildMirror(Scene&, const Xf&) {}
__attribute__((weak)) void buildDockPort(Scene&, const Xf&) {}
void buildStationExterior(Scene& sc, const Xf& root) { Ctx c(sc); spineImpl(c, root); ringImpl(c, root); buildMirror(sc, root * T(MIRROR_X, 0, 0)); buildDockPort(sc, root * T(DOCK_X, 0, 0)); }
static void aSpine(Scene& sc) { sun(sc); buildSpine(sc, Xf{}); }
REGISTER_ASSET("ext/spine", aSpine)
// assembled view with the mirror in its film attitude
static void aStation(Scene& sc) { sun(sc, {-.10f, -.72f, .60f}); Ctx c(sc); spineImpl(c, Xf{}); ringImpl(c, Xf{}); buildMirror(sc, T(-88, 0, 0) * Rx(114) * Ry(30)); buildDockPort(sc, T(DOCK_X, 0, 0)); }
REGISTER_ASSET("ext/station", aStation)
