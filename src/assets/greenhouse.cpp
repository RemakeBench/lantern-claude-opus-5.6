// Greenhouse assembly: racks, crops, lights, vines, droplets, registry entries.
#include <algorithm>
#include "../core/font.h"
#include "greenhouse_parts.h"
int floatLeafMesh(Scene& sc, int k);   // plants_vine.cpp: a real shed leaf with veins, cup and stalk
using namespace gh;
static void demoRack(Scene& sc) { GM m = gmats(sc); int l = ladderMesh(sc, m, false), b = bayMesh(sc, m, 15, 1), f = fixtureMesh(sc, m, 0), d = diffuserMesh(sc), g0 = gutterMesh(sc, m, 6, 0), g1 = gutterMesh(sc, m, 6, 3), g2 = gutterMesh(sc, m, 6, 1);
    sc.add(l, T(-.625f, 0, 0)); sc.add(l, T(.625f, 0, 0)); sc.add(b, Xf{}); for (int t = 0; t < 4; t++) { sc.add(f, T(0, 1.07f, tierZ(t + 1) - .111f)); sc.add(d, T(0, 1.07f, tierZ(t + 1) - .111f)); for (int j = 0; j < 3; j++) sc.add((t * 3 + j) % 5 == 1 ? g1 : j == 2 ? g2 : g0, T(0, GY[j], tierZ(t)) * Ry(.5f)); } }
REGISTER_ASSET("greenhouse/rack", demoRack)
static void demoTray(Scene& sc) { GM m = gmats(sc); for (int k = 0; k < 4; k++) { int g = gutterMesh(sc, m, k == 2 ? 4 : 6, k); sc.add(g, T(0, k * .16f, 0)); sc.add(gutterEnd(sc, m), T(.625f, k * .16f, 0) * Rz(180)); if (k == 0) sc.add(gutterEnd(sc, m), T(-.625f, 0, 0)); for (int i = 0; i < 6; i += 2) sc.add(plantMesh(sc, k, i % 3), T(-.47f + .188f * i, k * .16f, 0)); } }
REGISTER_ASSET("greenhouse/tray", demoTray)
static void demoLight(Scene& sc) { GM m = gmats(sc); sc.add(fixtureMesh(sc, m, 1), Xf{}); sc.add(diffuserMesh(sc), Xf{}, -1, "grow_0"); int o = sc.add(fixtureMesh(sc, m, 0), T(0, .75f, .3f) * Rx(150)); (void)o; int d = sc.add(diffuserMesh(sc), T(0, .75f, .3f) * Rx(150)); sc.inst[d].emit = 0; }
REGISTER_ASSET("greenhouse/grow_light", demoLight)
static void demoNursery(Scene& sc) { GM m = gmats(sc); addNursery(sc, m, Xf{}); }
REGISTER_ASSET("greenhouse/nursery", demoNursery)
static void demoShell(Scene& sc) { GM m = gmats(sc); buildShell(sc, m, Xf{}); buildFloor(sc, m, Xf{}); buildOverhead(sc, m, Xf{}); { int id = sc.mesh("transport_cover"); Pen g = sc.pen(id, m.wallSage).at(T(10.052f, 0, 1.35f) * Ry(-90)); g.plate(circle(1.06f, 96), .020f, .003f); g.at(0, 0, .010f).mt(M_ALU_DARK).ring(1.0f, .965f, .012f, .003f, 128); for (int i = 0; i < 6; i++) g.mt(M_ALU).at(T(0, 0, .016f) * Rz(i * 30.f)).box(1.86f, .040f, .014f, .003f); g.mt(M_ALU_DARK).at(0, 0, .024f).cyl(.13f, .016f, .003f, 48); boltsCircle(g.at(0, 0, .032f), .105f, 12, .008f); placard(g.at(T(0, .34f, .0110f) * Rz(-90)), .34f, .090f, {"TRANSPORT COVER", "REMOVE BEFORE FITTING CUPOLA"}, {M_PLASTIC_YELLOW, M_INK_BLACK}); g.at(T(0, 0, 10.115f) * T(-.30f, 0, 0)).mt(M_CREAM_INT).box(1.70f, 1.30f, .02f, .003f); sc.add(id, Xf{}); } sc.ambient = v3(.02f); for (int i = 0; i < 5; i++) sc.rectLight({1.f + 2.f * i, 0, 2.3f}, {0, 0, -1}, {1, 0, 0}, .5f, 1.4f, v3(9, 7.5f, 5.5f)); }
REGISTER_ASSET("greenhouse/shell", demoShell)
static void demoRail(Scene& sc) { GM m = gmats(sc); buildFloor(sc, m, Xf{}); }
REGISTER_ASSET("greenhouse/robot_rail", demoRail)
static void demoPlumb(Scene& sc) { GM m = gmats(sc); buildServiceBay(sc, m, Xf{}); int l = ladderMesh(sc, m, false); sc.add(l, T(-.625f, 0, 0)); sc.add(l, T(.625f, 0, 0)); }
REGISTER_ASSET("greenhouse/plumbing", demoPlumb)
static void demoProps(Scene& sc) { GM m = gmats(sc); demoPropsLayout(sc, m); }
REGISTER_ASSET("greenhouse/props", demoProps)
static void demoShelf(Scene& sc) { GM m = gmats(sc); sc.add(harvestShelf(sc, m), Xf{}); }
REGISTER_ASSET("greenhouse/harvest_shelf", demoShelf)
static void demoFan(Scene& sc) { addFan(sc, Rx(90), 0, 1); addFan(sc, T(.32f, 0, 0) * Rx(-90), 1, 2); }
REGISTER_ASSET("greenhouse/fan", demoFan)
static void demoDock(Scene& sc) { GM m = gmats(sc); buildDock(sc, m, Xf{}); int id = sc.mesh("backdrop"); Pen g = sc.pen(id, M_CREAM_INT); g.at(T(.712f, .20f, .24f) * Ry(90)).box(.48f, 1.25f, .024f, .003f); g.mt(m.deckDark).at(.25f, .20f, -.0060f).box(.90f, 1.25f, .010f, .002f); sc.add(id, Xf{}); }
REGISTER_ASSET("greenhouse/robot_dock", demoDock)

// ---------------------------------------------------------------- assembly
// what grows where: [row][bay][tier][gutter front, middle, back]; -1 = tier not used
enum { LE = PL_LETTUCE, RL = PL_RED_LETTUCE, CH = PL_CHARD, BA = PL_BASIL, HE = PL_HERB, ST = PL_STRAWBERRY, PE = PL_PEPPER, TO = PL_TOMATO };
static const signed char CROP[2][NB][NT][3] = {
    {{{CH, RL, LE}, {LE, RL, LE}, {BA, BA, BA}, {ST, ST, HE}}, {{HE, HE, HE}, {TO, TO, -1}, {-1, -1, -1}, {LE, LE, RL}}, {{RL, LE, CH}, {ST, ST, ST}, {CH, CH, CH}, {HE, BA, BA}},
     {{BA, BA, HE}, {RL, LE, RL}, {PE, PE, PE}, {CH, LE, LE}}, {{LE, CH, RL}, {PE, PE, -1}, {-1, -1, -1}, {ST, ST, LE}}, {{LE, LE, LE}, {HE, HE, BA}, {HE, LE, LE}, {TO, TO, TO}}},
    {{{LE, LE, CH}, {-1, -1, -1}, {ST, ST, BA}, {CH, CH, HE}}, {{BA, BA, LE}, {CH, CH, RL}, {LE, LE, RL}, {TO, TO, PE}}, {{PE, PE, CH}, {BA, BA, BA}, {HE, HE, LE}, {RL, RL, LE}},
     {{-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {ST, ST, ST}}, {{HE, HE, LE}, {LE, LE, LE}, {ST, ST, CH}, {BA, BA, PE}}, {{CH, RL, LE}, {-1, -1, -1}, {BA, LE, LE}, {PE, PE, TO}}}};
static const int SITES[PL_COUNT] = {6, 6, 4, 6, 8, 6, 4, 4};
static const float TARGET[PL_COUNT] = {.155f, .150f, .33f, .25f, .17f, .19f, .38f, .41f};     // wanted height in the slot
static bool fixtureAt(int row, int b, int t) { if (row == 0 && (b == 1 || b == 4) && t == 1) return false; if (row == 1 && b == 3 && t < 2) return false; return true; }
static bool fixtureDead(int row, int b, int t) { int k = row * 24 + b * 4 + t; return k == 11 || k == 21 || k == 28 || k == 43; }
static int fixtureId(int row, int b, int t) { return row * 24 + b * 4 + t; }
static float siteXs(int n, int i) { return lerp(-.47f, .47f, (float)i / (n - 1)); }

static void vineHook(const Pen& g, vec3 c, vec3 a) {   // S-hook through a corner eyelet, then a cord to its anchor (all in module or bay space)
    vec3 d = a - c; float L = length(d); if (L < 1e-4f) return; d = d / L; vec3 s, t; onb(d, s, t); float hk = std::min(.034f, L * .7f); Path p; for (int i = 0; i <= 10; i++) { float q = lerp(-150, 0, i / 10.f) * DEG; p.push_back(c + d * (.0045f + .0045f * sinf(q) * 1.f) + s * (.0045f * cosf(q) - .0045f)); }
    p.push_back(c + d * (hk * .5f)); for (int i = 0; i <= 10; i++) { float q = lerp(180, 30, i / 10.f) * DEG; p.push_back(c + d * (hk - .0045f + .0045f * sinf(q)) + s * (.0045f + .0045f * cosf(q))); } g.mt(M_STEEL).tube(p, .0011f, 8);
    if (L > hk + .004f) g.mt(M_CABLE_WHITE).tube(Path{c + d * (hk - .002f) + s * .0045f, lerp(c, a, .6f) + t * .002f, a}, .0014f, 7); g.mt(M_STEEL).at(frame(a - d * .004f, d)).torus(.0058f, .0012f, 16, 6);
}
struct Racks { GM m; int ladderEnd, trellis, service, shelf, back[3], gend, gloop, fixt[2], diff; std::map<int, int> gut; };
static int gutter(Scene& sc, Racks& R, int n, int v) { int k = n * 8 + v; auto i = R.gut.find(k); if (i != R.gut.end()) return i->second; return R.gut[k] = gutterMesh(sc, R.m, n, v); }
static const int FOUR[2][4] = {{0, 1, 3, 5}, {0, 1, 2, 3}};   // variants used for the heavier crops
static const char* HERBS[6] = {"DILL 4", "THYME 1", "CHIVES 6", "CILANTRO 2", "FENNEL 3", "OREGANO 5"};
static int herbKind(uint32_t seed) { return (int)(seed * 7u / 3u) % 6; }
// water beads sitting on the upper leaf faces of one plant mesh, in the plant's own frame
static int dewMesh(Scene& sc, int plant, int n) {
    std::string name = "dew_" + sc.meshes[plant].name; for (size_t i = 0; i < sc.meshes.size(); i++) if (sc.meshes[i].name == name) return (int)i; int id = sc.mesh(name); const Mesh& m = sc.meshes[plant]; Pen g = sc.pen(id, M_WATER); if (m.tris() < 10) return id;
    Rng r(hash1((uint32_t)m.tris())); int made = 0; for (int guard = 0; made < n && guard < n * 60; guard++) { size_t t = r.u() % m.tris(); int kind = sc.mats[m.M[t]].kind; if (kind != MK_LEAF) continue; uint32_t a = m.I[3 * t], b = m.I[3 * t + 1], c = m.I[3 * t + 2]; vec3 nn = cross(m.P[b] - m.P[a], m.P[c] - m.P[a]); if (length2(nn) < 1e-14f) continue; nn = normalize(nn); if (nn.z < .45f) continue; float u = r.f(), v = r.f(); if (u + v > 1) { u = 1 - u; v = 1 - v; } vec3 p = m.P[a] + (m.P[b] - m.P[a]) * u + (m.P[c] - m.P[a]) * v; float q = lerp(.0009f, .0046f, powf(r.f(), 2.1f)); g.at(frame(p + nn * (q * .24f), nn)).ellipsoid({q * r.r(.85f, 1.25f), q * r.r(.85f, 1.15f), q * .56f}, q > .0018f ? 14 : 8); made++; }
    // drops held at the tips of the outer leaves, drawn out along the tip
    vec3 far[14]; float best[14]; for (float& q : best) q = 0; for (size_t t = 0; t < m.tris(); t++) { if (sc.mats[m.M[t]].kind != MK_LEAF) continue; vec3 p = m.P[m.I[3 * t]]; float a = atan2f(p.y, p.x) / TAU + .5f, d = length(v2(p.x, p.y)); int k = std::min(13, (int)(a * 14)); if (d > best[k]) { best[k] = d; far[k] = p; } }
    for (int k = 0; k < 14; k++) { if (best[k] < .03f || !r.p(.62f)) continue; vec3 d = normalize(v3(far[k].x, far[k].y, -.35f * best[k])); float q = lerp(.0024f, .0048f, r.f()); g.at(frame(far[k] + d * (q * .55f), d)).ellipsoid({q * .88f, q * .92f, q * r.r(1.05f, 1.35f)}, 18); }
    return id;
}
static void cropRow(Scene& sc, Racks& R, const Xf& at, int type0, int j, uint32_t seed, float fill, int variant) {   // one gutter with its plants. `at`: gutter centre, lid top
    Rng r(seed); int n = SITES[type0], kind = seed == 1000 + 5 * 60 + 2 * 9 ? 1 : herbKind(seed); Xf g = at * Ry(.5f); sc.add(gutter(sc, R, n, variant), g, r.r(0, 90));
    for (int i = 0; i < n; i++) {
        if (variant == 1 && i == 2) continue; if (variant == 2 && i == 4 % n) continue; if (r.p(1 - fill)) continue;
        int type = type0; { static const int alt[3] = {PL_LETTUCE, PL_RED_LETTUCE, PL_BASIL}; if ((type0 == PL_LETTUCE || type0 == PL_RED_LETTUCE || type0 == PL_BASIL) && hashf(seed, (uint32_t)i + 77u) < .30f) type = alt[hash1(seed * 3u + i) % 3]; }
        int mesh = plantMesh(sc, type, type == PL_HERB ? kind : type == PL_LETTUCE || type == PL_RED_LETTUCE || type == PL_CHARD ? r.i(PLANT_VARIANTS) : FOUR[type == PL_TOMATO][r.i(4)]); vec3 lo, hi; sc.meshes[mesh].bounds(lo, hi); float h = std::max(.02f, hi.z), s = clampf(TARGET[type] / h, .55f, 1.6f) * r.r(.80f, 1.12f); if (r.p(.07f)) s *= .62f; if (j == 0 && r.p(.10f)) s *= 1.14f; s = std::min(s, .425f / h);
        float lean = j == 0 ? 6.f : 0.f; float zoff = variant == 3 && siteXs(n, i) > .02f ? -.002f : .002f;
        Xf px = g * T(siteXs(n, i) + r.r(-.006f, .006f), r.r(-.005f, .005f), zoff) * Rx(lean + r.r(-5, 5)) * Ry(r.r(-5, 5)) * Rz(r.r(0, 360)) * S(s * r.r(.95f, 1.06f), s * r.r(.95f, 1.06f), s); sc.add(mesh, px, r.r(0, 300)); if (j == 0 && (type == PL_LETTUCE || type == PL_RED_LETTUCE || type == PL_CHARD || type == PL_BASIL) && hashf(seed, (uint32_t)i) < .7f) sc.add(dewMesh(sc, mesh, 70), px, 0); else if (seed >= 1120 && seed <= 1131) sc.add(dewMesh(sc, mesh, 120), px, 0);      // bay L3: wet from the spray, all rows
       
    }
}
static const char* tagText(int type, int k, bool second) {
    static const char* A[PL_COUNT][3] = {{"LETTUCE B2", "LETTUCE B5", "LETTUCE A1"}, {"RED OAK 5", "RED OAK 7", "RED OAK 2"}, {"CHARD 7", "CHARD 11", "CHARD 3"}, {"BASIL 14", "BASIL 9", "BASIL 20"}, {"HERB", "HERB", "HERB"}, {"STRAWB 9", "STRAWB 12", "STRAWB 3"}, {"PEPPER 2", "PEPPER 8", "PEPPER 5"}, {"TOM 03", "TOM 07", "TOM 11"}};
    static const char* B[8] = {"SOWN 398", "CUT DAY 431", "SOWN 402", "SAVE SEED", "SOWN 377", "NEW TRAY", "TRIM ME", "SOWN 415"}; return second ? B[k & 7] : A[type][k % 3];
}
static const vec3 HERO_AT = {3.823f, 0.436f, 0.798f};      // the staged drop of beat 5 keeps free space round it
void buildGreenhouse(Scene& sc, const Xf& root) {
    Racks R; R.m = gmats(sc); buildShell(sc, R.m, root); buildFloor(sc, R.m, root); buildOverhead(sc, R.m, root); buildProps(sc, R.m, root); buildDock(sc, R.m, root * T(9.30f, 0, 0));
    int lad[4]; for (int i = 0; i < 4; i++) lad[i] = ladderMesh(sc, R.m, false, i); R.ladderEnd = ladderMesh(sc, R.m, true, 1); int full[4]; for (int i = 0; i < 4; i++) full[i] = bayMesh(sc, R.m, 15, 1 + 2 * i, i & 1); R.trellis = bayMesh(sc, R.m, 11, 2, true); R.service = bayMesh(sc, R.m, 8, 5); R.shelf = bayMesh(sc, R.m, 13, 4); for (int i = 0; i < 3; i++) R.back[i] = backPanels(sc, R.m, i); R.gend = gutterEnd(sc, R.m); R.gloop = gutterLoop(sc, R.m); for (int i = 0; i < 2; i++) R.fixt[i] = fixtureMesh(sc, R.m, i); R.diff = diffuserMesh(sc);
    int tags = sc.mesh("rack_tags"); int vTrel[2] = {vineMesh(sc, 1.06f, 1.30f, 18), vineMesh(sc, 1.06f, 1.30f, 25)}, rig = sc.mesh("vine_rig"), nShelf = harvestShelf(sc, R.m); 
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i <= NB; i++) { bool e = i == 0 || i == NB; Xf x = root * sideXf(BX0 + BW * i, row) ; bool flip = (i == NB) != (row == 1); sc.add(e ? R.ladderEnd : lad[(i + row * 2) & 3], flip && e ? x * T(0, 0, 0) * T(0, YF + YB, 0) * Rz(180) : x, row * 40 + i * 5.3f); }
        for (int b = 0; b < NB; b++) {
            Xf bx = root * sideXf(bayX(b), row); bool tre = row == 0 && (b == 1 || b == 4), srv = row == 1 && b == 3, nur = row == 1 && b == 0, shf = row == 1 && b == 5; float sd = row * 60 + b * 7.7f;
            sc.add(tre ? R.trellis : srv ? R.service : shf || nur ? R.shelf : full[(b + row * 2 + b / 3) & 3], bx, sd); if (srv) buildServiceBay(sc, R.m, bx); { static const signed char bk[2][NB] = {{1, 0, 1, -1, 2, 0}, {2, 1, 0, -1, 2, 1}}; int q = bk[row][b]; if (q >= 0) sc.add(R.back[q], bx, sd + 3); }
            Pen tg = sc.pen(tags, M_PLASTIC_WHITE).at(sideXf(bayX(b), row));
            for (int t = 0; t < NT; t++) {
                if (fixtureAt(row, b, t)) { Xf f = bx * T(0, 1.07f, tierZ(t + 1) - .111f); int k = fixtureId(row, b, t); sc.add(R.fixt[k % 7 == 3], f, sd + t); int d = sc.add(R.diff, f, sd + t, "grow_" + std::to_string(k)); sc.inst[d].emit = fixtureDead(row, b, t) ? 0.f : lerp(.86f, 1.08f, hashf(k, 5u)); }
                if (nur && t == 1) { addNursery(sc, R.m, bx * T(0, 1.07f, tierZ(1) - .050f)); for (int e = -1; e <= 1; e += 2) tg.mt(M_ALU).at(0, 1.07f + e * .26f, tierZ(1) - .062f).box(1.234f, .035f, .020f, .002f); continue; }
                if (shf && t == 1) { sc.add(nShelf, bx, sd); continue; }
                bool any = false; for (int j = 0; j < 3; j++) { int ty = CROP[row][b][t][j]; if (ty < 0) continue; any = true; uint32_t s = 1000 + row * 500 + b * 60 + t * 9 + j; int v = hashf(s) < .16f ? 1 : hashf(s) < .32f ? 2 : hashf(s) < .42f ? 3 : 0; if (j == 0 && v == 3 && t > 1) v = 0; cropRow(sc, R, bx * T(0, GY[j], tierZ(t)), ty, j, s, tre && t == 1 ? 1.f : .91f, v);
                    if (j == 0) { Rng q(s); int n = SITES[ty]; for (int c = 0; c < (t == 1 || t == 2 ? 2 : 1); c++) { int i = c ? n - 1 : q.i(std::max(1, n / 2)); tag(tg.mt(R.m.label).at(T(siteXs(n, i) + .028f, GY[0] - .026f, tierZ(t) + .004f) * Rz(q.r(-16, 16))), ty == HE ? HERBS[s == 1000 + 5 * 60 + 2 * 9 ? 1 : herbKind(s)] : tagText(ty, q.i(3), false), q.p(.7f) ? tagText(ty, q.i(8), true) : "", s + c); } } }
                // drain ends that stand open towards the hatch: capped, plumbed gutter to gutter
                { bool op[3]; for (int j = 0; j < 3; j++) { int pb = b - 1; op[j] = CROP[row][b][t][j] >= 0 && (pb < 0 || CROP[row][pb][t][j] < 0) && !(row == 1 && b == 0 && t >= 2); if (op[j]) sc.add(R.gend, root * sideXf(BX0 + BW * b, row) * T(0, GY[j], tierZ(t)) * (row ? Rz(180) : Xf{}), sd + j * 3 + t); } for (int j = 0; j < 2; j++) if (op[j] && op[j + 1]) sc.add(R.gloop, root * sideXf(BX0 + BW * b, row) * T(0, (GY[j] + GY[j + 1]) * .5f, tierZ(t)) * (row ? Rz(180) : Xf{}), sd + j); }
                if (any || t == 3) placard(tg.at(T(-.06f, YF - .0205f, tierZ(t) - .098f) * Rx(90)), .074f, .026f, {std::string(row ? "R" : "L") + std::to_string(b + 1) + "-" + std::to_string(t + 1)}, {M_PLASTIC_YELLOW, M_INK_BLACK, false});
            }
            if (tre) for (int k = 0; k < 2; k++) {   // two climbing panels, one behind the other, hung from a rod under the lamp rail
                float y = k ? 1.23f : .90f, zr = tierZ(1) + 1.352f; Xf loc = sideXf(bayX(b), row) * T(k ? .02f : -.02f, y, tierZ(1) + .012f) * Rz(180); sc.add(vTrel[(b + k) & 1], root * loc, sd + 13 + k); Pen g = sc.pen(rig, M_ALU).at(sideXf(bayX(b), row));
                g.at(T(0, y, zr) * Ry(90)).cyl(.0065f, 1.22f, .001f, 14); for (int e = -1; e <= 1; e += 2) { g.mt(M_STEEL).at(e * .597f, y, (zr + tierZ(4) - .084f) * .5f).cyl(.0032f, tierZ(4) - .084f - zr, .0004f, 8); g.mt(M_ALU_DARK).at(e * .597f, y, zr).box(.020f, .026f, .026f, .003f); g.mt(M_ALU_DARK).at(e * .600f, y, tierZ(4) - .088f).box(.030f, .036f, .008f, .002f); }
                for (int c = 0; c < 4; c++) { vec3 q = loc.pt({(c & 1 ? .53f : -.53f), 0, c & 2 ? 1.30f : 0.f}); vec3 l = inverse(sideXf(bayX(b), row)).pt(q); if (c == 0) { const float yc = k ? 1.215f : .915f, zt = tierZ(1) + .0050f; std::vector<Poly> hs; for (int q = 0; q < 24; q++) for (int e = -1; e <= 1; e++) hs.push_back(movePoly(slot(.030f, .007f, 5), {-.506f + .044f * q, e * .066f})); g.mt(M_ALU).at(0, yc, zt).plate(rrect(1.09f, .222f, .010f), .0022f, .0006f, hs); g.mt(M_ALU).at(0, yc, 0).sweep(to3(rrect(1.09f, .222f, .010f), zt + .0010f), prof({{-.0010f, 0}, {.0010f, 0}, {.0010f, .0200f}, {.0040f, .0215f}, {.0040f, .0230f}, {-.0010f, .0230f}}, .0004f, true), true, {0, 0, 1}); for (int e = -1; e <= 1; e += 2) g.mt(M_STEEL).at(e * .40f, yc - .1125f, zt + .012f).box(.030f, .0030f, .018f, .0008f); }      // perforated tray across two gutters: the root pouches stand in it
                    vineHook(g, l, c & 2 ? v3(l.x, l.y, zr) : v3(l.x + (l.x > 0 ? .035f : -.035f), l.y + (k ? .10f : -.10f), tierZ(1) + .002f)); }
            }
        }
    }
    sc.add(tags, root);
    // bay L4 has no film: junction boxes and conduit on the bare wall show behind the crops
    { int id = sc.mesh("wall_junctions"); Pen g = sc.pen(id, M_DARK_INT); float x0 = bayX(3); for (int t = 1; t < 4; t++) { Pen b = g.at(T(x0 - .22f + .16f * (t & 1), 1.679f, tierZ(t) + .22f) * Rx(90)); b.mt(M_GREY_INT).at(0, 0, .030f).plate(rrect(.15f, .11f, .008f), .060f, .003f); b.mt(M_GREY_INT).at(0, 0, .0615f).plate(rrect(.158f, .118f, .010f), .004f, .0012f); boltsRect(b.at(0, 0, .0635f), .158f, .118f, .010f, .20f, .0045f, F_PAN); placard(b.at(0, .012f, .0635f), .085f, .030f, {"JB 4-" + std::to_string(10 + t), "TIER " + std::to_string(t + 1)}, {M_PLASTIC_YELLOW, M_INK_BLACK, false}); for (int s = -1; s <= 1; s += 2) b.mt(M_PLASTIC_BLACK).at(T(s * .040f, .062f, .030f) * Rx(90)).cyl(.0125f, .020f, .001f, 18);
        float zt = t < 3 ? tierZ(t + 1) + .16f : 2.10f; vec3 a = {x0 - .22f + .16f * (t & 1) - .04f, 1.649f, tierZ(t) + .285f}; pipe(g, {a, {a.x, a.y, zt - .05f}, {x0 - .22f + .16f * ((t + 1) & 1) + .04f, a.y, zt - .02f + .03f}, {x0 - .22f + .16f * ((t + 1) & 1) + .04f, a.y, zt + .06f}}, .0095f, .03f, M_ALU, false); }
      Path p; for (int i = 0; i <= 14; i++) p.push_back({x0 + .30f + .012f * gnoise(v3(i * .8f, 2, 1)), 1.655f, .25f + 1.95f * i / 14}); loom(g, p, 9, .0046f, {M_CABLE_BLACK, M_CABLE_GREY, M_CABLE_BLUE, M_CABLE_WHITE}, .24f, 21); for (int i = 0; i < 5; i++) { g.mt(M_ALU_DARK).at(x0 + .30f, 1.672f, .45f + .38f * i).box(.060f, .014f, .022f, .002f); } sc.add(id, root); }
    // vine panels crossing the aisle overhead, and beside the cupola; the panels bring their own net and corner eyelets
    { Pen g = sc.pen(rig, M_ALU); auto hang = [&](const Xf& x, int mesh, float w, float h, float seed, const std::function<vec3(vec3)>& anchor) { sc.add(mesh, root * x, seed); for (int c = 0; c < 4; c++) { vec3 q = x.pt({c & 1 ? w * .5f : -w * .5f, 0, c & 2 ? h : 0.f}); vineHook(g, q, anchor(q)); } };
      int vOver = vineMesh(sc, 1.62f, 1.08f, 33), vSide = vineMesh(sc, .34f, 1.85f, 52); auto up = [](vec3 q) { return v3(q.x + .02f, q.y * 1.06f, 2.688f); };
      hang(T(4.20f, -.55f, 2.262f) * xf_cols({1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {0, 0, 0}), vOver, 1.62f, 1.08f, 2, up); hang(T(6.44f, .53f, 2.268f) * xf_cols({-1, 0, 0}, {0, 0, -1}, {0, -1, 0}, {0, 0, 0}), vOver, 1.62f, 1.08f, 77, up);
      for (int s = -1; s <= 1; s += 2) hang(xf_cols({0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {9.86f, s * 1.40f, .38f}), vSide, .34f, 1.85f, 7.f + s * 31, [](vec3 q) { return v3(9.988f, q.y, q.z + (q.z > 1.2f ? .06f : -.05f)); });
      for (int s = 0; s < 2; s++) hang(xf_cols({0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {8.965f, .885f + s * .37f, .36f + s * .03f}), vSide, .34f, 1.85f, 50.f + s * 23, [](vec3 q) { return v3(8.914f, q.y, q.z > 1.2f ? 2.351f : .191f); }); }
    sc.add(rig, root);
    // circulation fans on yokes beside the aisle; air towards the hatch
    { float fx[4] = {2.65f, 5.18f, 7.62f, 8.86f}; for (int i = 0; i < 4; i++) { bool right = i & 1; Xf f = right ? xf_cols({0, 0, -1}, {0, -1, 0}, {-1, 0, 0}, {fx[i], -.494f, 2.20f}) : xf_cols({0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {fx[i], .494f, 2.20f}); const float tl[4] = {-14.f, 9.f, 6.f, -20.f}; addFan(sc, root * f * T(0, .131f, 0) * Ry(tl[i]) * Rx(i == 3 ? 7.f : i == 1 ? -5.f : 0.f) * T(0, -.131f, 0), i, i * 8.f); } }
    // shed leaves drift: nothing settles here, so they hang at every height between the racks, slowly drawn towards the return-air gratings
    { Rng r(99); int lf[12]; for (int k = 0; k < 12; k++) { lf[k] = floatLeafMesh(sc, k); }
      int nl = 0; auto drop = [&](float x, float y, float z) { sc.add(lf[r.p(.62f) ? r.i(5) : r.p(.6f) ? 5 + r.i(2) : 10 + r.i(2)], root * T(x, y, z) * Raxis(r.sph(), r.r(0, 360)) * S(r.r(.34f, .72f)), r.r(0, 90), "leaf_float_" + std::to_string(nl++)); };
      std::vector<vec3> at; for (int g2 = 0; g2 < 3000 && nl < 44; g2++) { const bool low = r.p(.45f); vec3 q = {r.r(1.2f, 9.3f), (r.p(.5f) ? 1.f : -1.f) * r.r(.45f, .66f), low ? r.r(.32f, .90f) : r.r(.45f, 2.05f)}; bool bad = (q.x > 3.6f && q.x < 5.2f && fabsf(q.y) < .56f && q.z < 1.8f) || (q.x > 8.6f && fabsf(q.y) < .40f && q.z < .9f) || (q.x > 7.0f && length(v2(q.y, q.z - 1.35f)) < 1.0f && q.z > .5f);      // clear of the tender, its dock and the cupola window
        for (int c = 0; c <= 8; c++) bad |= length(q - lerp(v3(.9f, -.10f, 1.26f), v3(2.65f, -.18f, 1.22f), c / 8.f)) < .95f; if (q.x > 6.4f && q.x < 9.f && length(v2(q.y - .2f, q.z - 1.45f)) < .45f) bad = true; for (vec3 a : at) bad |= length(a - q) < .16f; if (length(q - HERO_AT) < .30f) bad = true; if (bad) continue; at.push_back(q); drop(q.x, q.y, q.z);
      } }
}
static int greenhouseLights(Scene& sc, const Xf& root, float scale = 1.f, float vol = 0.f) {   // demo only: the film attaches its own rect lights
    int n = 0; for (int row = 0; row < 2; row++) for (int p = 0; p < NB; p += 2) for (int t = 0; t < NT; t++) {
        float x0 = 1e9f, x1 = -1e9f, e = 0; std::vector<int> ids; for (int b = p; b < p + 2; b++) { int id = sc.find("grow_" + std::to_string(fixtureId(row, b, t))); if (id < 0 || sc.inst[id].emit <= 0 || sc.inst[id].hidden) continue; ids.push_back(id); e += sc.inst[id].emit; x0 = std::min(x0, bayX(b) - .526f); x1 = std::max(x1, bayX(b) + .526f); }
        if (ids.empty()) continue; const float W = .469f, lit = 2 * 1.052f * .069f; vec3 L = sc.mats[M_LAMP_GROW].emit * (scale * e * lit / ((x1 - x0) * W)); vec3 c = root.pt({(x0 + x1) * .5f, row ? -1.07f : 1.07f, tierZ(t + 1) - .1155f}); int l = sc.rectLight(c, root.dir({0, 0, -1}), root.dir({0, 1, 0}), x1 - x0, W, L, vol); for (int id : ids) sc.inst[id].light = l; n++;
    }
    { vec3 L = sc.mats[M_LAMP_WARM].emit * (scale * .16f); int id = sc.find("string_lights"); if (id >= 0 && !sc.inst[id].hidden && sc.inst[id].emit > 0) for (int k = 0; k < 2; k++) { sc.tubeLight(root.pt({2.8f + 3.0f * k, 0, 2.13f}), root.pt({5.7f + 3.0f * k, 0, 2.13f}), .004f, L * sc.inst[id].emit, vol); n++; }
      id = sc.find("task_lamp"); if (id >= 0 && !sc.inst[id].hidden && sc.inst[id].emit > 0) { const Xf& x = sc.inst[id].xf; sc.inst[id].light = sc.rectLight(x.pt({0, 0, .0205f}), x.dir({0, 0, 1}), x.dir({0, 1, 0}), .054f, .054f, sc.mats[M_LAMP_WARM].emit * (scale * sc.inst[id].emit), vol); n++; } }
    return n;
}
// ---- water. Every shape is a field built only from smooth functions (log-sum blends, low harmonics), so nothing creases in the refraction; vertices are drawn onto the surface and get the field's own normal
static float blend(std::initializer_list<float> d, float k) { float lo = 1e9f; for (float q : d) lo = std::min(lo, q); float e = 0; for (float q : d) e += expf(-(q - lo) / k); return lo - k * logf(e); }
static float ball(vec3 p, vec3 c, vec3 ax, float r, float el) { vec3 q = p - c; float t = dot(q, ax); float w = sqrtf(length2(q) + (1 / (el * el) - 1) * t * t); return w - r; }      // ellipsoid stretched by el along ax
static float harm(vec3 u, vec3 ph, float a2, float a3) { float x = u.x, y = u.y, z = u.z; return a2 * (.5f * (3 * z * z - 1) * cosf(ph.x) + 1.5f * x * y * sinf(ph.x) + 1.2f * x * z * sinf(ph.y)) + a3 * (.5f * z * (5 * z * z - 3) * cosf(ph.z) + 1.9f * x * y * z * sinf(ph.z) + .8f * x * (x * x - 3 * y * y) * cosf(ph.y)); }
static void waterMesh(Mesh& m, vec3 lo, vec3 hi, float cell, const std::function<float(vec3)>& f) {
    sdfMesh(m, Xf{}, lo, hi, cell, f, [](vec3 p, vec3) { return SdfAttr{{p.x, p.y}, {0, 0}, M_WATER}; }, 2.2f); const float h = cell * .8f; auto gr = [&](vec3 p) { return v3(f(p + v3(h, 0, 0)) - f(p - v3(h, 0, 0)), f(p + v3(0, h, 0)) - f(p - v3(0, h, 0)), f(p + v3(0, 0, h)) - f(p - v3(0, 0, h))) / (2 * h); };
    for (size_t i = 0; i < m.P.size(); i++) { vec3 p = m.P[i], g = gr(p); for (int k = 0; k < 3; k++) { p -= g * (f(p) / fmaxf2(.05f, length2(g))); g = gr(p); } if (length(p - m.P[i]) < cell * 1.2f) m.P[i] = p; m.N[i] = normalize(gr(m.P[i])); }
}
static const int HEROES = 1;
struct Hero { vec3 p; float s; vec3 rot; };      // the staged group of beat 5: right third of the frame, in the zone of sharp focus, lit crops and lamp bars behind it
static const Hero HERO[HEROES] = {{{3.823f, 0.436f, 0.798f}, 1.09f, {12, -10, 34}}};
static int heroMesh(Scene& sc, int k) {   // one large drop, flattened, with a single soft bulge, and two small beads beside it
    int id = sc.mesh("droplet_hero"); (void)k; const float A = .0175f; const vec3 bg = normalize(v3(.62f, .30f, .72f)); waterMesh(sc.meshes[id], {-.034f, -.030f, -.024f}, {.046f, .036f, .030f}, .00068f, [=](vec3 p) { vec3 q = {p.x / 1.10f, p.y / 1.02f, p.z / .80f}; float r = sqrtf(length2(p) + 1e-9f), c = dot(p / r, bg); float m = (sqrtf(length2(q) + 1e-10f) - A) * .85f - .0030f * expf(-(1 - c) / .22f) * smoothstep(.002f, .012f, r); return std::min(m, std::min(ball(p, {.0365f, .0080f, .0060f}, normalize(v3(1, .5f, 0)), .0042f, 1.14f), ball(p, {-.0240f, .0255f, -.0040f}, normalize(v3(.2f, 1, .3f)), .0026f, 1.10f))); }); return id;
}
static int railFilm(Scene& sc, int k) {   // beads hanging on the feed pipe (axis X, radius 6.8 mm): each touches it with a small foot and stands well clear, unequal and unevenly spaced
    int id = sc.mesh("droplet_film"); Rng r(820 + k); float x = -.052f; while (x < .055f) { float q = lerp(.0016f, .0058f, powf(r.f(), 1.6f)); x += q; const float a = r.r(150, 390) * DEG, c = cosf(a), n = sinf(a), y0 = c * (.0066f + q * .86f), z0 = n * (.0066f + q * .86f), ln = r.r(1.f, 1.22f), e0 = r.r(0, 6); Mesh t; const vec3 ct = {x, y0, z0}, od = {0, c, n};
        waterMesh(t, v3(-q * 1.5f), v3(q * 1.5f), q * .085f, [=](vec3 p) { return blend({ball(p, v3(0), {1, 0, 0}, q, ln), ball(p, od * (-q * .80f), {1, 0, 0}, q * .46f, 1.3f)}, q * .10f) + q * .05f * sinf(p.x / q * 1.6f + e0); }); for (auto& v : t.P) v += ct; sc.meshes[id].append(t, Xf{}); x += q + (r.p(.45f) ? r.r(.0005f, .0030f) : r.r(.006f, .024f)); }
    return id;
}
void buildDroplets(Scene& sc, const Xf& root, int n, uint32_t seed) {
    static const int NV = 14, NC = 6; int ms[NV], mc[NC];
    for (int k = 0; k < NV; k++) {   // unit size: radius 1 cm, scaled per instance. 0-2 nearly round, 3-5 wobbling, 6-9 unequal pairs in different states of merging, 10-11 stretched with a neck about to pinch, 12-13 three in a row
        ms[k] = sc.mesh("droplet"); Rng r(500 + k * 3); vec3 ph = {r.r(0, 6), r.r(0, 6), r.r(0, 6)}, ax = {0, 0, 1}; const float qs[4] = {.42f, .62f, .85f, .52f}, gp[4] = {.0118f, .0140f, .0126f, .0104f};
        float a2 = k < 3 ? .09f : .20f, a3 = k < 3 ? .05f : .13f; auto wob = [=](vec3 p, float q) { float l = sqrtf(length2(p) + 1e-9f); return l * harm(p / l, ph, a2 * q, a3 * q) * (1 - expf(-l * 400)); };
        auto f = [=](vec3 p) -> float { if (k >= 6 && k < 10) { int i = k - 6; return blend({ball(p, ax * .0050f, ax, .0088f, 1.05f), ball(p, ax * (.0050f - gp[i]) + v3(.0014f, 0, 0), ax, .0088f * qs[i], 1.08f)}, .0017f) + wob(p, .25f); }
            if (k == 10 || k == 11) return blend({ball(p, ax * .0070f, ax, k == 10 ? .0080f : .0068f, 1.2f), ball(p, ax * -.0050f + v3(.0006f, 0, 0), ax, k == 10 ? .0026f : .0036f, 2.1f), ball(p, ax * -.0155f + v3(.0016f, 0, 0), ax, k == 10 ? .0038f : .0050f, 1.1f)}, .0014f);
            if (k >= 12) return blend({ball(p, ax * .0100f, ax, .0062f, 1.1f), ball(p, v3(.0014f, 0, 0), ax, k == 12 ? .0046f : .0070f, 1.2f), ball(p, ax * -.0110f + v3(0, .0014f, 0), ax, k == 12 ? .0066f : .0042f, 1.1f)}, .0016f);
            return ball(p, v3(0), ax, .0100f, 1.f) + wob(p, 1.f); };
        waterMesh(sc.meshes[ms[k]], v3(-.022f), v3(.022f), .00062f, f);
    }
    for (int k = 0; k < NC; k++) {   // clinging water, wire along X, unit radius 1 cm. 0-3 beads threaded on a wire, sagging to one side; 4-5 flat domes on a surface (z = 0)
        mc[k] = sc.mesh("droplet_cling"); Rng r(700 + k); float ln = r.r(1.05f, 1.6f), off = r.r(.0010f, .0038f), sk = r.r(-.0030f, .0030f); bool dome = k > 3; auto wob = [=](vec3 p) { float l = sqrtf(length2(p) + 1e-9f); return l * harm(p / l, {k * 1.3f, k * 2.1f, k * .7f}, .06f, .05f); };
        waterMesh(sc.meshes[mc[k]], v3(-.026f, -.016f, -.016f), v3(.026f, .016f, .016f), .00075f, [=](vec3 p) -> float { if (dome) return ball(p * v3(1, 1, p.z > 0 ? 1.62f : 1.62f), {0, 0, .0006f}, {1, 0, 0}, .0095f, ln) * .62f + wob(p) * .5f; return blend({ball(p, {0, 0, off}, {1, 0, 0}, .0084f, ln), ball(p, {sk * 2.f, 0, 0}, {1, 0, 0}, .0036f, 4.2f)}, .0016f) + wob(p) * .4f; });
    }
    Rng r(seed); std::vector<vec3> ps; std::vector<float> rs; int made = 0, cl = 0;
    std::vector<vec3> cams; for (int i = 0; i <= 8; i++) cams.push_back(lerp(v3(.9f, -.10f, 1.26f), v3(2.65f, -.18f, 1.22f), i / 8.f)); for (int i = 0; i <= 5; i++) cams.push_back(lerp(v3(7.9f, .16f, 1.40f), v3(9.0f, .05f, 1.43f), i / 5.f));
    auto camDist = [&](vec3 p) { float d = 9; for (vec3 c : cams) d = std::min(d, length(p - c)); return d; };
    // the large foreground drops, each with a few small ones torn from it
    for (int k = 0; k < HEROES; k++) { const Hero& h = HERO[k]; sc.add(heroMesh(sc, k), root * T(h.p) * Rz(h.rot.z) * Ry(h.rot.y) * Rx(h.rot.x) * S(h.s), k * 7.f, "drop_hero_" + std::to_string(k)); ps.push_back(h.p); rs.push_back(.030f); }
    cams.push_back({3.2f, 0, 1.3f});
    // seen from anywhere on the camera tracks, no floating drop may stand before the cupola, the string lights or the tender (margins for the slow drift)
    auto blocks = [&](vec3 p) { if (p.x > 3.75f && p.x < 5.1f && fabsf(p.y) < .50f && p.z < 1.75f) return true; for (vec3 c : cams) { vec3 d = p - c; if (d.x < .12f) continue; float tw = (9.95f - c.x) / d.x; vec3 q = c + d * tw; if (tw > 1 && length(v2(q.y, q.z - 1.35f)) < 1.10f) return true; if (d.z > .01f) { q = c + d * ((2.19f - c.z) / d.z); if (q.x > 2.9f && q.x < 9.2f && fabsf(q.y) < .54f) return true; }
            if (c.x < 3) for (float x : {3.85f, 4.35f, 4.85f}) { float t = (x - c.x) / d.x; if (t < .9f) continue; q = c + d * t; if (fabsf(q.y) < .60f && q.z > .02f && q.z < 1.40f) return true; } } return false; };
    auto place = [&](vec3 p, float rad, bool sat) { if (made + cl >= n) return true; if (fabsf(p.y) > .64f || p.z < .30f || p.z > 2.12f || p.x < 1.3f || p.x > 9.3f || camDist(p) < (rad > .0045f ? .62f : .42f) || blocks(p)) return false;
        const vec3 eye = p.x < 7.4f ? v3(p.x < 3.0f ? 1.4f : 2.2f, -.16f, 1.22f) : v3(7.9f, .16f, 1.4f); for (size_t i = 0; i < ps.size(); i++) { if (length(ps[i] - p) < (rs[i] + rad) * 1.7f) return false; if (!sat && dot(normalize(ps[i] - eye), normalize(p - eye)) > cosf(4.2f * DEG)) return false; }
        float q = r.f(); int k = rad > .0038f ? (q < .40f ? 3 + r.i(3) : q < .66f ? 6 + r.i(4) : 10 + r.i(4)) : q < .55f ? r.i(3) : q < .80f ? 3 + r.i(3) : q < .92f ? 6 + r.i(4) : 10 + r.i(4); if (k >= 6) rad *= .86f; sc.add(ms[k], root * T(p) * Raxis(r.sph(), r.r(0, 360)) * S(rad / .01f), r.r(0, 50), "drop_x" + std::to_string(made));      // sorted after the heroes: the film derives each drop's drift from its place in the name order
        ps.push_back(p); rs.push_back(rad); made++; return true; };
    auto size = [&] { return r.p(.16f) ? r.r(.0070f, .0110f) : lerp(.0026f, .0064f, r.f()); };
    // water held by the racks: two films with a bulge on the feed pipe near the camera, then beads in loose clumps of very different sizes along the wires
    if (n >= 50) { static const vec3 fm[3] = {{3.18f, -1.f, 1.f}, {3.02f, -1.f, 2.f}, {4.06f, 1.f, 1.f}}; for (int k = 0; k < 3; k++) { int id = railFilm(sc, k & 1); sc.add(id, root * T(fm[k].x, fm[k].y * (YF - .0275f), tierZ((int)fm[k].z) - .0700f) * (fm[k].y < 0 ? Rz(180) : Xf{}), k * 5.f, "bead_film_" + std::to_string(k)); } }
    const int nC = n * 2 / 5 + (n >= 50 ? 16 : 0); if (n >= 50) n += 16; int left = 0, row = 0, bb = 0, tt = 0, wk = 0; float cx = 0; for (int guard = 0; cl < nC && guard < 6000; guard++) { if (left <= 0) { row = r.i(2); bb = r.p(.62f) ? r.i(3) : r.i(NB); tt = r.p(.75f) ? 1 + r.i(2) : r.p(.5f) ? 0 : 3; wk = r.i(2); cx = r.r(-.52f, .52f); left = r.p(.35f) ? 1 : 2 + r.i(4); if (n >= 50 && r.p(.42f)) { row = 0; bb = 2; tt = r.p(.75f) ? 1 : 0; } }      // most of it where the spray lands
        left--; int b = bb, t = tt; if ((row == 0 && (b == 1 || b == 4) && t == 2) || (row == 1 && ((b == 3 && t < 3) || (b != 3 && (b == 0 || b == 5) && t == 1)))) { left = 0; continue; }
        float x = cx + (r.f() + r.f() + r.f() - 1.5f) * .085f, Z = tierZ(t); bool wire = r.p(.80f); float rad = wire ? lerp(.0016f, .0066f, powf(r.f(), 1.7f)) : lerp(.0028f, .0064f, r.f()); if (fabsf(x) > .56f) continue; vec3 p = wire ? v3(x, YF - .002f, Z + .050f + .030f * (r.p(.8f) ? wk : 1 - wk)) : v3(x, YF - .0275f, Z - .069f); if (wire && (fabsf(x + .30f) < .010f || fabsf(x - .02f) < .010f || fabsf(x - .33f) < .010f)) continue; if (!wire && (fabsf(x + .20f) < .016f || fabsf(x - .17f) < .016f || fabsf(x - .50f) < .016f || fabsf(fabsf(x) - .36f) < .045f || fabsf(x) > .50f)) continue;
        Xf at = root * sideXf(bayX(b), row); vec3 w = sideXf(bayX(b), row).pt(p); bool near = false; for (size_t i = 0; i < ps.size(); i++) near |= length(ps[i] - w) < (rs[i] + rad) * 1.7f; if (near) continue; Xf o = wire ? T(p) * Rx(r.r(0, 360)) : T(p) * Rx(r.r(20, 160)) * T(0, 0, .0064f); sc.add(mc[wire ? r.i(4) : 4 + r.i(2)], at * o * S(rad / .01f), r.r(0, 50), "bead_" + std::to_string(cl)); ps.push_back(w); rs.push_back(rad); cl++; }
    // the rest floats in loose drifts: strings of fine and middling beads drawn out along the air stream beside the racks, where the grow bars light them; a few strays between
    const int nF = made + (n - cl - made) * (n >= 50 ? 12 : 5) / 5; n = nF + cl; const float nx[3] = {.75f, 1.05f, 1.35f}; for (int guard = 0; made < nF && guard < 900; guard++) { const float sg = r.p(.5f) ? 1.f : -1.f; vec3 c = {2.5f + 5.6f * powf(r.f(), 1.2f), sg * r.r(.40f, .60f), nx[r.i(3)] + r.r(-.12f, .14f) + (r.p(.25f) ? .5f : 0.f)}, d = normalize(v3(1.f, -sg * r.r(-.05f, .25f), r.r(-.35f, .35f))); const float len = r.r(.18f, .55f), wd = r.r(.030f, .080f); const int m = 7 + r.i(12);
        for (int i = 0; i < m && made < nF; i++) { float t = r.f() + r.f() - 1; vec3 p = c + d * (len * t) + r.sph() * (wd * (.4f + .6f * r.f()) * (1 - .5f * fabsf(t))) + v3(0, 0, .05f * sinf(t * 3 + guard)); place(p, r.p(.09f) ? r.r(.0085f, .0125f) : r.p(.24f) ? r.r(.0045f, .0080f) : lerp(.0009f, .0034f, powf(r.f(), 1.4f)), true); } }
}
static void interiorLook(Scene& sc) { sc.ambient = v3(.004f, .0035f, .003f); sc.exposure = 1.0f; sc.bloom = .06f; }
static void demoFull(Scene& sc) {  buildGreenhouse(sc, Xf{}); buildCupola(sc, T(GREENHOUSE_LEN, 0, 1.35f)); buildDroplets(sc, Xf{}, 60, 5); greenhouseLights(sc, Xf{}); interiorLook(sc); }
REGISTER_ASSET("greenhouse/full", demoFull)
static void demoDrops(Scene& sc) {   // the drops in front of a gutter with plants, spaced as a cluster
    GM m = gmats(sc); buildDroplets(sc, Xf{}, 60, 5); Rng r(9); int k = 0, c = 0, h = 0, fl = 0; float cx = -.22f; vec3 dc, dd; for (auto& i : sc.inst) { float s = length(i.xf.col(0)); const std::string& mn = sc.meshes[i.mesh].name;
        if (mn == "droplet_hero") { i.xf = T(-.105f, -.060f, .088f) * Rz(14) * Ry(-20); h++; continue; }
        if (mn == "droplet_film") { i.xf = fl < 2 ? T(fl ? .215f : -.060f, .085f, -.0655f) : T(0, 0, -50.f) * S(.01f); i.hidden = fl >= 2; fl++; continue; }
        if (mn == "droplet_cling") { if (c % 5 == 0) cx = r.r(-.26f, .26f); i.xf = T(clampf(cx + (r.f() + r.f() - 1) * .075f, -.29f, .29f), .088f, r.p(.6f) ? .020f : .050f) * Rx(r.r(0, 360)) * S(s); c++; continue; }
        if (k % 13 == 0) { dc = {r.r(-.24f, .24f), r.r(-.075f, -.02f), r.r(.045f, .165f)}; dd = normalize(v3(1, 0, r.r(-.6f, .6f))); } float t = r.f() + r.f() - 1; i.xf = T(dc + dd * (.13f * t) + r.sph() * (.030f * r.f())) * Raxis(r.sph(), k * 37.f) * S(s); k++; }
    { int id = sc.mesh("wires"); Pen g = sc.pen(id, M_STEEL); for (int q = 0; q < 2; q++) g.rod({-.31f, .088f, .020f + .030f * q}, {.31f, .088f, .020f + .030f * q}, .0016f, 10); for (float x : {-.30f, .02f, .30f}) { g.rod({x, .088f, -.052f}, {x, .088f, .054f}, .0022f, 8); g.mt(M_ALU_DARK).at(x, .088f, -.050f).box(.014f, .010f, .008f, .001f); } g.mt(m.pipeBlack).tube(Path{{-.31f, .085f, -.0650f}, {0, .085f, -.0658f}, {.31f, .085f, -.0650f}}, .0068f, 16); for (float x : {-.18f, .12f}) clampP(g.at(T(x, .092f, -.065f) * Rx(90)), .0068f, M_STEEL); sc.add(id, Xf{}); }
    Racks R; R.m = m; sc.add(gutterMesh(sc, m, 6, 0), T(0, .16f, -.03f)); const int ty[4] = {PL_LETTUCE, PL_RED_LETTUCE, PL_BASIL, PL_LETTUCE}; for (int i = 0; i < 4; i++) { int pm = plantMesh(sc, ty[i], i); Xf x = T(-.282f + .188f * i, .16f, -.028f) * Rz(i * 80.f) * S(.92f); sc.add(pm, x); sc.add(dewMesh(sc, pm, 90), x, 0); }
}
REGISTER_ASSET("greenhouse/droplets", demoDrops)
