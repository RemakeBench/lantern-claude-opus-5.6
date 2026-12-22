// Rugged maintenance tablet held in two gloved hands, its button rig and its UI.
// Frame: glass centre = origin, screen faces +Z, +Y up. Body x +-0.131 (0.136 with bumpers), y +-0.0885 (0.0935), z -0.0315 .. +0.003.
#include <algorithm>
#include "../core/font.h"
#include "modules.h"

struct SuitTabletHand { Mesh glove, sleeve, rest; };
void suitTabletHand(SuitTabletHand& out, bool left, vec3 press, vec3 hover, vec3 restAt, const std::function<float(vec3)>& body);   // suit.cpp
void suitMaterials(Scene& sc, Mesh& m);

// Pen::plate insets its rims by the wear width; with holes close together that must stay small or the loops cross.
static Pen fine(Pen p, float w = .0004f) { p.edgeW = w; return p; }
namespace {
constexpr float SW = .208f, SH = .130f;                       // visible screen
constexpr float BX = .1190f, ABY = -.0400f;                   // side button column, ABORT centre
constexpr float CAPZ = .0080f, TRAVEL = .0046f;                // ABORT cap: height at rest (just above its collar) and stroke
const vec3 HOVER_AT = {BX - .0032f, ABY - .0016f, CAPZ + .0170f};   // right thumb raised to strike: its pulp 17 mm above the middle of the key
constexpr float BUMPZ = .0050f; const vec3 REST_AT = {.0975f, -.0790f, .0036f};                // right thumb at ease, stretched out along the corner bumper below the key
const float KEYY[3] = {.0495f, .0240f, -.0015f};

float bodyD(vec3 p) {   // held-object field for the gloves
    vec3 q = p - v3(0, 0, -.0142f); float d = sdBox(q, {.1312f, .0887f, .0172f}, .006f);
    vec3 c = v3(fabsf(p.x) - .1150f, fabsf(p.y) - .0730f, q.z); d = fminf2(d, sdBox(c, {.0212f, .0206f, .0184f}, .008f)); d = fminf2(d, sdBox(v3(fabsf(p.x) - .1315f, p.y, q.z), {.0032f, .0445f, .0110f}, .002f));
    d = fminf2(d, sdBox(p - v3(BX, ABY, .0040f), {.0118f, .0165f, .0036f}, .002f)); return d;
}
Poly roundPoly(const Poly& p, float r, int seg = 5) { Path q = fillet(to3(p), r, seg, true); Poly o; for (auto& v : q) o.push_back({v.x, v.y}); return o; }

void body(Scene& sc, Mesh& m, int screenMat, int imgAspect) {
    Pen g; g.m = &m; Mat sm = sc.mats[M_DARK_INT]; sm.bump = .00003f; sm.bumpScale = 2400.f; sm.wear = .27f; sm.scratch = .75f; sm.grime = .75f; sm.noise = 1.8f; sm.rough = .62f; sm.color = {.115f, .120f, .118f}; sm.color2 = {.075f, .078f, .078f}; sm.metal = {.50f, .49f, .46f}; Mat rm = sc.mats[M_RUBBER_BLACK]; rm.color = {.030f, .031f, .033f}; rm.rough = .60f; rm.wear = .6f; rm.scratch = .5f; rm.grime = .7f; Mat km = sc.mats[M_PLASTIC_GREY]; km.color = {.25f, .255f, .255f}; km.scratch = .5f; km.grime = .55f; Mat kp = km; kp.color = {.34f, .335f, .32f}; kp.rough = .24f; kp.scratch = .9f; const int shell = sc.mat(sm), rub = sc.mat(rm), key = sc.mat(km), keyWorn = sc.mat(kp); Mat lg; lg.kind = MK_EMIT; lg.emit = v3(.62f, .74f, .78f); lg.color = {.80f, .80f, .76f}; const int legend = sc.mat(lg); const float W = .264f, H = .177f;
    // ---- back shell, gasket line, front frame
    g.mt(shell).at(0, 0, -.0235f).plate(rrect(W, H, .014f, 8), .0160f, .0026f); g.mt(M_GASKET).at(0, 0, -.0149f).plate(rrect(W - .0016f, H - .0016f, .0135f, 8), .0016f, .0003f);
    std::vector<Poly> holes{rrect(.2136f, .1356f, .0042f, 14)};
    holes.push_back(movePoly(slot(.0220f, .0030f), {.0520f, -.0775f})); holes.push_back(movePoly(slot(.0220f, .0030f), {.0520f, -.0825f}));
    fine(g.mt(shell).at(0, 0, -.0056f), .0013f).plate(rrect(W, H, .014f, 8), .0170f, .0010f, holes);
    // dark well under every opening, speaker mesh
    g.mt(M_PLASTIC_BLACK).at(0, 0, -.0100f).plate(rrect(W - .008f, H - .008f, .010f), .0050f, .0004f); for (float s : {-1.f, 1.f}) { Prof p = prof({{-.0007f, -.0010f}, {.0007f, -.0010f}, {.0007f, .0005f}, {-.0007f, .0005f}}, .0003f, true); g.mt(M_RUBBER_BLACK).at(s * BX, KEYY[1], .0029f).sweep(resample(to3(rrect(.0222f, .0725f, .0040f, 6)), .003f, true), p, true, {0, 0, 1}); } for (int i = 0; i < 2; i++) for (int k = 0; k < 9; k++) g.mt(M_STEEL_DARK).at(.0520f + (k - 4) * .0022f, -.0775f - i * .005f, .0004f).box(.0005f, .0034f, .0006f, .0002f);
    // stepped inner bezel with a soft lip against the glass
    { Prof p = prof({{-.0015f, -.0040f}, {.0012f, -.0040f}, {.0012f, .0010f}, {.0002f, .0022f}, {-.0015f, .0022f}}, .0004f, true); Path q = resample(to3(rrect(.2122f, .1342f, .0040f, 14)), .0006f, true); g.mt(M_RUBBER_BLACK).sweep(q, p, true, {0, 0, 1}); }
    // glass: black border print around the active area, then the emitting picture area
    g.mt(M_PLASTIC_BLACK).at(0, 0, -.0006f).face(rrect(.2115f, .1335f, .0035f, 12));
    { Pen s = g.mt(screenMat); uint32_t a = s.v({-SW / 2, -SH / 2, 0}, {0, 0, 1}, {0, 0}, {0, 0}), b = s.v({SW / 2, -SH / 2, 0}, {0, 0, 1}, {1, 0}, {0, 0}), c = s.v({SW / 2, SH / 2, 0}, {0, 0, 1}, {1, 1}, {0, 0}), d = s.v({-SW / 2, SH / 2, 0}, {0, 0, 1}, {0, 1}, {0, 0}); s.q(a, b, c, d); }
    // ---- overmoulded corner bumpers: wrap front, side and back; three grip ribs round the corner
    { Poly c{{.0905f, .0936f}, {.0925f, .0815f}, {.1085f, .0765f}, {.1235f, .0615f}, {.1290f, .0490f}, {.1362f, .0470f}}; Poly full = c; const float R = .019f; Path arc; for (int i = 0; i <= 12; i++) { float a = i * 7.5f * DEG; full.push_back({.1362f - R + R * cosf(a), .0936f - R + R * sinf(a)}); arc.push_back({.1362f - R + (R + .0002f) * cosf(a), .0936f - R + (R + .0002f) * sinf(a), 0}); }
      for (int k = 0; k < 4; k++) { float sx = k & 1 ? -1 : 1, sy = k & 2 ? -1 : 1; Poly q; for (auto v : full) q.push_back({v.x * sx, v.y * sy}); if (sx * sy < 0) std::reverse(q.begin(), q.end()); g.mt(rub).at(0, 0, -.0140f).plate(q, .0372f, .0044f);
        for (int z = 0; z < 4; z++) { Path e{{.1364f * sx, .0560f * sy, 0}}; for (auto v : arc) e.push_back({v.x * sx, v.y * sy, 0}); e.push_back({.0990f * sx, .0938f * sy, 0}); g.mt(rub).at(0, 0, -.0228f + z * .0060f).tube(e, .0013f, 8); }
        Pen b = g.at(.1115f * sx, .0835f * sy, .0046f); g.mt(rub).at(.1115f * sx, .0835f * sy, .0044f).ring(.0062f, .0042f, .0012f, .0004f, 32); if (k != 2) screwSocket(b.at(0, 0, -.0002f), .0040f, M_STEEL_DARK); else { b.mt(M_PLASTIC_BLACK).at(0, 0, .0001f).cyl(.0038f, .0003f, .0001f, 24); } } }
    // side grips between the bumpers: ribbed rubber
    for (float s : {-1.f, 1.f}) { g.mt(rub).at(s * .1318f, 0, -.0142f).box(.0050f, .0880f, .0210f, .0018f, 2); for (int i = 0; i < 17; i++) g.mt(rub).at(s * .1342f, -.0400f + i * .0050f, -.0142f).box(.0020f, .0022f, .0180f, .0008f); }
    // frame screws along the top and bottom rails
    for (float x : {-.0600f, .0f, .0560f, -.0760f, .0790f}) { float s = fabsf(x) > .07f ? -1.f : 1.f; Pen q = g.at(x, s * .0815f, .0029f); q.mt(M_PLASTIC_BLACK).ring(.0032f, .0024f, .0005f, .0001f, 24); screwSocket(q.at(0, 0, -.0006f), .0026f, M_STEEL); }
    // ---- side keys (soft keys next to the screen) with printed numbers, raised frames
    for (float s : {-1.f, 1.f}) for (int i = 0; i < (s < 0 ? 4 : 3); i++) { float y = i < 3 ? KEYY[i] : ABY; Pen k = g.at(s * BX, y, .0028f); fine(k.mt(M_ALU_DARK).at(0, 0, .0004f), .0003f).plate(rrect(.0202f, .0162f, .0040f), .0014f, .0004f, {rrect(.0172f, .0132f, .0027f)}); const bool used = s < 0 ? i == 2 : i == 2; const int km2 = used ? keyWorn : key; k.mt(km2).at(0, 0, .0001f).box(.0160f, .0120f, .0060f, used ? .0020f : .0014f, 3); if (!used) k.mt(km2).at(0, -.0036f, .0031f).box(.0060f, .0008f, .0006f, .0002f);
        static const char* nm[8] = {"BRT+", "BRT-", "LOG", "LOCK", "MAP", "SYS", "COMM", ""}; k.mt(legend).at(0, .0003f, .0031f).text(nm[(s < 0 ? 0 : 4) + i], .0031f, 0, .18f, 1.f, .0002f); }
    // ---- ABORT guard: raised collar, warning corners, hazard ticks
    { Pen a = g.at(BX, ABY, .0028f); { Prof p = prof({{-.0012f, -.0012f}, {.0012f, -.0012f}, {.0012f, .0036f}, {.0004f, .0047f}, {-.0012f, .0047f}}, .0005f, true); a.mt(M_ALU_DARK).sweep(resample(to3(rrect(.0212f, .0304f, .0040f, 8)), .0020f, true), p, true, {0, 0, 1}); } for (float s : {-1.f, 1.f}) hazardBar(a.at(0, s * .0154f, .0048f), .0150f, .0015f, .0030f); }
    // ---- top rail: camera, ambient sensor, status LEDs, engraved name; bottom rail: asset label
    { Pen t = g.at(0, 0, .0029f); led(t.at(-.0300f, .0800f, -.0002f), .0014f, M_LED_GREEN, M_ALU_DARK); led(t.at(-.0245f, .0800f, -.0002f), .0014f, M_LED_OFF, M_ALU_DARK); t.mt(M_ALU_DARK).at(.0250f, .0800f, .0001f).ring(.0036f, .0022f, .0010f, .0003f, 32); t.mt(M_GLASS_LENS).at(.0250f, .0800f, .0001f).cyl(.0022f, .0005f, .0001f, 24);
      t.mt(M_INK_WHITE).at(-.0400f, .0800f, 0).text("PWR", .0028f, 0, .16f, 1.f, .0002f);
      PlacardStyle ps; ps.fast = F_RIVET; ps.r = .0015f; ps.plate = M_ALU_BRUSHED; Pen l = t.at(-.0290f, -.0800f, 0); l.mt(M_ALU_BRUSHED).at(0, 0, .0003f).plate(rrect(.0640f, .0108f, .0012f), .0007f, .0002f); l.mt(M_INK_BLACK).at(-.0295f, .0020f, .0007f).text("LANTERN-4 MAINT / TUG 9", .0030f, -1, .16f, 1.f, .0002f); l.mt(M_INK_BLACK).at(-.0295f, -.0029f, .0007f).text("ASSET 0417  REV C", .0019f, -1, .15f, 1.f, .0002f);
      Rng r(9); float x = .0125f; while (x < .0290f) { float w = r.r(.0003f, .0010f); l.mt(M_INK_BLACK).at(x + w * .5f, -.0029f, .0009f).face({{-w / 2, -.0013f}, {w / 2, -.0013f}, {w / 2, .0013f}, {-w / 2, .0013f}}); x += w + r.r(.0004f, .0009f); } }
    // field repairs: grey tape over the cracked upper left frame, a strip of yellow tape with the crew's own label
    tape(g.at(-.0860f, .0795f, .0031f).at(Rz(8)), .0330f, .0125f, M_TAPE_GREY, 4); { Pen y = g.at(.0830f, .0798f, .0031f).at(Rz(-1.5f)); tape(y, .0360f, .0095f, M_TAPE_YELLOW, 8); y.mt(M_INK_BLACK).at(0, 0, .0009f).text("TUG 9", .0046f, 0, .17f, 1.05f, .0003f); }
    // ---- bottom edge: hinged connector door with pull tab; top edge: power key and stylus garage
    { Pen b = g.at(xf_cols({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {0, -.0885f, -.0150f})); b.mt(rub).at(-.0250f, 0, .0008f).plate(rrect(.0520f, .0150f, .0030f), .0026f, .0008f); b.mt(rub).at(.0035f, 0, .0014f).box(.0070f, .0090f, .0016f, .0006f); hinge(b.at(-.0500f, 0, .0004f).at(Rz(90)), .0130f, .0060f, M_STEEL); b.mt(M_INK_WHITE).at(-.0250f, 0, .0021f).text("DATA / PWR", .0034f, 0, .16f, 1.f, .0002f); connector(b.at(.0400f, 0, 0), .0055f, M_ALU, M_RUBBER_BLACK, false); }
    { Pen b = g.at(xf_cols({-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0, .0885f, -.0150f})); b.mt(M_ALU_DARK).at(-.0400f, 0, .0006f).ring(.0062f, .0046f, .0016f, .0004f, 40); b.mt(M_PLASTIC_RED).at(-.0400f, 0, .0004f).cyl(.0043f, .0022f, .0006f, 36); b.mt(rub).at(.0300f, 0, .0010f).plate(rrect(.0700f, .0120f, .0050f), .0030f, .0010f); b.mt(M_PLASTIC_YELLOW).at(-.0060f, 0, .0014f).at(Ry(90)).cyl(.0036f, .0080f, .0010f, 32); }
    // ---- back: battery door with quarter turns, ribs, kickstand hinge, two elastic hand straps
    { Pen b = g.at(xf_cols({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, -.0315f})); b.mt(shell).at(0, .0100f, .0006f).plate(rrect(.1050f, .0820f, .0060f), .0022f, .0007f); for (float x : {-.045f, .045f}) for (float y : {-.024f, .044f}) quarterTurn(b.at(x, y, .0017f), .0050f); for (int i = 0; i < 6; i++) b.mt(shell).at(0, -.0100f + i * .0085f, .0020f).box(.0640f, .0030f, .0012f, .0005f);
      placard(b.at(0, -.0480f, 0), .0700f, .0200f, {"LANTERN-4 MAINT", "TUG 9  BATTERY 14.4 V"}); }
    // wrist lanyard: ring in the lower left bumper, orange cord falling away under the tablet
    { Pen l = g.at(-.1235f, -.0905f, -.0140f); l.mt(M_STEEL).at(0, -.0045f, 0).at(Ry(90)).torus(.0050f, .0009f, 40, 10); Path c{{0, -.0085f, 0}, {.0040f, -.0200f, .0040f}, {.0180f, -.0340f, .0100f}, {.0380f, -.0400f, .0060f}, {.0560f, -.0310f, .0020f}, {.0615f, -.0170f, 0}, {.0605f, .0030f, 0}}; l.mt(M_STEEL).at(.0605f, .0014f, 0).at(Rx(90)).cyl(.0042f, .0024f, .0006f, 28); l.mt(M_RUBBER_BLACK).at(.0605f, -.0012f, 0).at(Rx(90)).cyl(.0025f, .0044f, .0008f, 24); l.mt(M_STRAP_ORANGE).tube(spline(c, 12), .0014f, 10); l.mt(M_PLASTIC_BLACK).at(.0018f, -.0145f, .0020f).at(Rx(70)).cyl(.0032f, .0085f, .0010f, 24); }
}
// Lamp of the ABORT key: lit while armed, flares as it is pressed, dead within 0.3 s once the burn is cancelled.
float abortLamp(const TabletState& s, float down) { if (s.screen == 0) return 1.f + .8f * down; return lerp(.012f, 1.8f, sqr(1 - saturate(s.t / .28f))); }
int abortCap(Scene& sc) {   // own mesh: moves down by TRAVEL when pressed. Origin = centre of the cap top at rest height.
    int id = sc.mesh("tablet_abort"); Mat gm; gm.kind = MK_EMIT; gm.emit = v3(3.4f, .36f, .025f); gm.color = {.13f, .022f, .010f}; gm.rough = .3f; gm.flags = MF_CLAYKEEP; int glow = sc.mat(gm); Pen g = sc.pen(id);
    g.mt(M_PLASTIC_RED).at(0, 0, -.0040f).plate(rrect(.0174f, .0270f, .0027f, 6), .0080f, .0011f); g.mt(glow).at(0, 0, .0001f).plate(rrect(.0152f, .0244f, .0019f, 6), .0006f, .0002f, {}); { Mat lm; lm.kind = MK_EMIT; lm.emit = v3(4.2f, 3.7f, 3.0f); lm.color = {.86f, .82f, .74f}; lm.rough = .5f; int legend = sc.mat(lm); g.mt(M_PLASTIC_RED).at(0, 0, .0005f).plate(rrect(.0146f, .0056f, .0010f), .0006f, .0002f); g.mt(legend).at(0, 0, .0008f).text("ABORT", .0033f, 0, .22f, 1.0f, .0001f); } for (float y : {.0058f, .0086f, -.0058f, -.0086f}) g.mt(glow).at(0, y, .0005f).box(.0118f, .0013f, .0011f, .0005f, 2); return id;
}

// ------------------------------------------------------------------------------------------------ UI, 2560 x 1600
const vec3 BG = {.030f, .055f, .080f}, WHITE = {.93f, .97f, 1.f}, DIM = {.62f, .72f, .80f}, AMBER = {1.f, .66f, .10f}, RED = {1.f, .30f, .10f}, GREEN = {.36f, 1.f, .56f}, CYAN = {.36f, .86f, 1.f}, PANEL = {.075f, .115f, .155f};
inline float sstep01(float x) { return smoothstep(0.f, 1.f, x); }
// Coarse land map, 10 x 10 degree cells from 80N to 80S, 180W to 180E ('#' land, '+' partly land).
const char* const LAND[16] = {"      +###  ###+    ++     +##+     ", " ###+#####+ +# +   +############### ", " ++  ####+##+    ++############# +  ", "     +#####+     ########+######+   ", "     +####+      ++ +#########++    ", "       #++      #######++#####      ", "        #+      ######++ # +# +     ", "         +##+   +++####  +  +#      ", "          #####    ###+     +++#+   ", "          +###+    ###+       +#+   ", "           ##+     ##++      ####+  ", "          +#+      ++        ++##  +", "          #+                    + + ", "          ++                        ", "           ++                       ", "+++++++++###########################"};
float landAt(float lat, float lon) { float y = (75 - lat) / 10.f, x = (lon + 175) / 10.f; int j = (int)floorf(y), i = (int)floorf(x); float fy = y - j, fx = x - i; auto g = [](int j, int i) { j = std::clamp(j, 0, 15); i = ((i % 36) + 36) % 36; char c = LAND[j][i]; return c == '#' ? 1.f : (c == '+' ? .5f : 0.f); }; return lerp(lerp(g(j, i), g(j, i + 1), fx), lerp(g(j + 1, i), g(j + 1, i + 1), fx), fy); }
void globe(Canvas& c, vec2 o, float R, float lon0, vec3 ink) {
    Image& im = c.im; const float lat0 = 22 * DEG; int y0 = std::max(0, (int)(o.y - R - 2)), y1 = std::min(im.h, (int)(o.y + R + 3)), x0 = std::max(0, (int)(o.x - R - 2)), x1 = std::min(im.w, (int)(o.x + R + 3));
    parallelFor(y1 - y0, [&](int k) { int y = y0 + k; for (int x = x0; x < x1; x++) {
        vec2 q = {(x + .5f - o.x) / R, (o.y - y - .5f) / R}; float rr = dot(q, q), in = saturate((1 - sqrtf(rr)) * R + .5f); if (in <= 0) continue; float z = sqrtf(fmaxf2(0.f, 1 - rr)); vec3 n = v3(q.x, q.y * cosf(lat0) + z * sinf(lat0), z * cosf(lat0) - q.y * sinf(lat0)); float lat = asinf(clampf(n.y, -1, 1)) / DEG, lon = lon0 + atan2f(n.x, n.z) / DEG; while (lon > 180) lon -= 360; while (lon < -180) lon += 360;
        float l = landAt(lat, lon) * smoothstep(80.f, 70.f, lat) + .16f * gnoise(v3(n.x * 9, n.y * 9, n.z * 9)), px = 1.6f * 57.3f / R / fmaxf2(.25f, z); vec3 a = lerp(v3(.035f, .085f, .130f), ink * .34f + v3(.01f, .02f, .03f), smoothstep(.50f - .012f * px, .50f + .012f * px, l)); float coast = 1 - smoothstep(.0f, .055f * px, fabsf(l - .5f)); a = lerp(a, ink, .75f * coast);
        float cl = fmaxf2(.12f, cosf(lat * DEG)), gl = fminf2(fabsf(lat / 30 - floorf(lat / 30 + .5f)) * 30, fabsf(lon / 30 - floorf(lon / 30 + .5f)) * 30 * cl); a = lerp(a, ink * .55f, .45f * (1 - smoothstep(px * .5f, px * 1.2f, gl))); a = a * lerp(.55f, 1.f, smoothstep(-.35f, .55f, dot(v3(q.x, q.y, z), normalize(v3(-.6f, .45f, .6f)))));
        uint8_t* p = &im.px[4 * ((size_t)y * im.w + x)]; for (int i = 0; i < 3; i++) p[i] = (uint8_t)(saturate(lerp(p[i] / 255.f, a[i], in)) * 255.f + .5f); } });
    c.alpha = 1; c.col = ink * .8f; c.circle(o, R, 5); c.alpha = .30f; c.circle(o, R * 1.07f, 4); c.alpha = 1;
}
// What a working screen looks like: gloved thumb prints, a wiping smear, a soft reflection of the room. Adds haze over the finished picture.
void smudges(Image& im) {
    parallelFor(im.h, [&](int y) { for (int x = 0; x < im.w; x++) { vec2 p = {x / 1600.f, y / 1600.f}; float m = 0; const float F[7][4] = {{1.34f, .80f, .075f, .6f}, {.21f, .62f, .070f, -.5f}, {1.02f, .30f, .060f, .3f}, {.62f, .86f, .066f, 1.1f}, {1.44f, .22f, .058f, -.2f}, {.36f, .24f, .055f, .9f}, {1.18f, .70f, .070f, .1f}};
        for (auto& f : F) { vec2 d = {p.x - f[0], p.y - f[1]}; float c = cosf(f[3]), q = sinf(f[3]); vec2 e = {(d.x * c + d.y * q) / (f[2] * .72f), (d.y * c - d.x * q) / f[2]}; float r = length(e); if (r > 1.3f) continue; float rib = .5f + .5f * sinf(e.y * 26 + 2.0f * gnoise(v3(e.x * 2, e.y * 2, f[0] * 9))); r += .30f * gnoise(v3(e.x * 1.7f, e.y * 1.7f, f[0] * 13)); m += (1 - smoothstep(.35f, 1.15f, r)) * (.80f + .20f * rib) * saturate(.55f + .85f * gnoise(v3(e.x * 2.2f, e.y * 1.3f, f[1] * 7))); }
        float wipe = fmaxf2(0.f, gnoise(v3((p.x + p.y * .55f) * 1.6f, (p.y - p.x * .55f) * 11, 4.4f))) * smoothstep(.0f, .5f, gnoise(v3(p.x * 1.5f, p.y * 1.5f, 8.8f)) + .15f); float di = p.x * .55f + p.y, refl = .55f * smoothstep(.30f, .0f, fabsf(di - .42f) - .06f) + .40f * smoothstep(.05f, .0f, fabsf(di - .93f) - .035f) + .55f * sqr(saturate(1 - p.y * 1.5f)); const float edge = fminf2(fminf2(p.x, 1.6f - p.x), fminf2(p.y, 1 - p.y)), fall = .84f + .16f * smoothstep(0.f, .16f, edge); float h = saturate(.55f * m + .50f * wipe) * .120f, g = refl * .060f;
        uint8_t* q = &im.px[4 * ((size_t)y * im.w + x)]; const float add[3] = {.80f, .92f, 1.f}; for (int i = 0; i < 3; i++) { float v = q[i] / 255.f; v = v * fall * (1 - 1.2f * h) + (h + g) * add[i]; q[i] = (uint8_t)(saturate(v) * 255.f + .5f); } } });
}
void orbit(Canvas& c, vec2 o, float R, float stable, float phase, float spin) {   // stable 0: spiral into the atmosphere, 1: closed circle
    globe(c, o, R, spin, lerp(CYAN, GREEN, stable * .7f)); c.alpha = 1;
    auto rad = [&](float a) { float k = saturate((a - 40) / 560.f); float dec = R * (1.62f - .60f * powf(k, 1.6f)); return lerp(dec, R * 1.62f, stable); };
    vec3 col = lerp(RED, GREEN, stable); float aEnd = lerp(600.f, 400.f, stable); std::vector<vec2> p; for (float a = 40; a <= aEnd; a += 3) { float q = a * DEG; p.push_back({o.x + rad(a) * cosf(q), o.y - rad(a) * sinf(q)}); }
    size_t n = p.size(); for (size_t i = 0; i + 1 < n; i++) { float u = (float)i / n; if (stable < .5f && u > .42f && (i / 3) % 2) continue; c.col = stable < .5f ? lerp(AMBER, RED, smoothstep(0.f, 1.f, u)) : col; c.line(p[i], p[i + 1], 14); }
    if (stable < .5f) { vec2 e = p.back(); c.col = RED; c.line(e - v2(32, 32), e + v2(32, 32), 14); c.line(e - v2(32, -32), e + v2(32, -32), 14); }
    float a = 40 + phase; vec2 s = {o.x + rad(a) * cosf(a * DEG), o.y - rad(a) * sinf(a * DEG)}; c.col = BG; c.circle(s, 50); c.col = WHITE; c.circle(s, 24); c.circle(s, 44, 7);
}
void leafIcon(Canvas& c, vec2 b, float h) {   // seedling: stem and two leaves
    auto leaf = [&](vec2 a, vec2 d, float w) { for (int i = 0; i <= 40; i++) { float t = i / 40.f; c.circle(a + d * t, fmaxf2(1.5f, w * powf(sinf(PI * powf(t, .8f)), .8f))); } }; c.line(b, b - v2(0, h * .62f), h * .075f); leaf(b - v2(0, h * .55f), {h * .46f, -h * .36f}, h * .155f); leaf(b - v2(0, h * .40f), {-h * .42f, -h * .28f}, h * .135f);
}
}  // namespace
static float fitCap(const std::string& s, float cap, float maxW) { float W = textWidth(s) * cap; return W > maxW ? cap * maxW / W : cap; }
static void field(Canvas& c, const char* label, const std::string& value, float x, float y, vec3 col, float cap = 60) { c.col = DIM; c.text(label, x, y, 34, -1, .15f); c.col = col; c.text(value, x, y + 26 + cap, cap, -1, .15f); }   // small caption over a value
static void footer(Canvas& c, const char* t) { c.col = {.16f, .24f, .31f}; c.fill(80, 1514, 1600, 3); c.col = DIM * .85f; c.text(t, 80, 1573, fitCap(t, 42, 1600), -1, .15f); }   // housekeeping line
static void drawUi(Image& im, const TabletState& s) {
    Canvas c(im); c.clear(BG); for (int y = 150; y < 1600; y++) { float k = 1.18f - .36f * (y - 150) / 1450.f; uint8_t v[3] = {(uint8_t)(BG.x * k * 255), (uint8_t)(BG.y * k * 255), (uint8_t)(BG.z * k * 255)}; for (int x = 0; x < im.w; x++) { uint8_t* q = &im.px[4 * ((size_t)y * im.w + x)]; q[0] = v[0]; q[1] = v[1]; q[2] = v[2]; } }
    c.col = {.10f, .20f, .27f}; c.fill(0, 0, 2560, 150); c.col = WHITE; c.text("LANTERN-4 / STATION CONTROL", 80, 105, 62, -1, .15f); c.col = GREEN; c.circle({1960, 76}, 17); c.col = WHITE; c.text("LINK TUG 9", 2004, 101, 50, -1, .14f); c.rrect(2400, 48, 84, 54, 10, 6); c.fill(2410, 58, 46, 34); c.fill(2488, 64, 10, 22);
    if (s.screen == 0) {
        c.col = AMBER; c.text("DEORBIT BURN", 80, 330, 112, -1, .17f); c.col = WHITE; { std::string t = "T-" + s.clock; c.text(t, 74, 690, fitCap(t, 290, 1610), -1, .15f); }
        // two cards: who is aboard, what is alive
        c.col = PANEL; c.rrect(60, 785, 500, 320, 26); c.rrect(590, 785, 1110, 320, 26); c.col = DIM; c.text("CREW ABOARD", 105, 872, 46, -1, .15f); c.text("LIFE SUPPORT LOAD", 640, 872, 46, -1, .15f); c.col = WHITE; c.text("0", 105, 1050, 112, -1, .17f); c.col = GREEN; c.text("1,204 PLANTS", 640, 1050, fitCap("1,204 PLANTS", 112, 1010), -1, .175f);
        c.col = AMBER; c.text("AUTO SEQUENCE ARMED", 80, 1215, 46, -1, .15f); c.rrect(80, 1255, 1600, 44, 12, 5); c.fill(92, 1267, 1310, 20);
        field(c, "ALTITUDE", "312 KM", 80, 1385, WHITE); field(c, "DECAY", "4.6 KM/H", 640, 1385, WHITE); field(c, "PERIGEE", "94 KM", 1230, 1385, RED); footer(c, "INC 51.6°    CABIN 101.2 kPa    BUS 28.1 V    LOAD 6.4 kW");
        orbit(c, {2125, 535}, 205, 0, 14, -18.f); c.col = AMBER; c.text("ENTRY 1.6 ORBITS", 2125, 985, 50, 0, .16f); c.col = DIM; c.text("AFTER BURN", 2125, 1062, 42, 0, .15f);
        c.col = {.30f, .085f, .035f}; c.rrect(1800, 1165, 860, 254, 34); c.col = RED; c.rrect(1800, 1165, 860, 254, 34, 9); c.col = {1.f, .80f, .68f}; c.text("ABORT →", 2175, 1350, 118, 0, .19f); c.col = AMBER; c.text("PRESS TO CANCEL BURN", 2160, 1500, 38, 0, .15f);
    } else {
        const float k = smootherstep(.10f, 1.3f, s.t); const vec3 hue = lerp(AMBER, GREEN, saturate(s.t * 6));
        // 1. the message
        c.col = hue * .30f + v3(.005f, .015f, .02f); c.rrect(60, 190, 2440, 440, 38); c.col = hue; c.rrect(60, 190, 380, 440, 38); c.fill(400, 190, 40, 440); c.rrect(60, 190, 2440, 440, 38, 9); c.col = {.012f, .055f, .035f}; { float e = saturate((s.t - .05f) * 5); vec2 a = {142, 420}, b = {215, 494}, d = {352, 326}; c.line(a, lerp(a, b, saturate(e * 2)), 46); if (e > .5f) c.line(b, lerp(b, d, e * 2 - 1), 46); }
        c.col = lerp(hue, WHITE, .75f); { float cap = fitCap("DEORBIT CANCELLED", 260, 1800); c.text("DEORBIT CANCELLED", 1462, 368 + cap * .5f, cap, 0, .185f); } c.col = hue * .55f; c.fill(500, 520, 1930, 4); c.col = lerp(hue, WHITE, .35f); c.text("SEQUENCE DISARMED", 500, 588, 44, -1, .15f); c.text("THRUSTERS SAFE", 2430, 588, 44, 1, .15f);
        // 2. the tow request: one plain line that completes itself word by word
        const std::string part[3] = {"TOW REQUEST SENT", " · TUG 9", " · ACK"}; const float at[3] = {.55f, 1.15f, 1.70f}; const float cap = 88, base = 790; if (s.t < at[0]) { c.col = DIM; c.text("CONTACTING TUG 9", 80, base, cap * .8f, -1, .15f); }
        std::string pre; for (int i = 0; i < 3; i++) { if (s.t >= at[i]) { c.alpha = saturate((s.t - at[i]) * 6); c.col = lerp(i == 2 ? GREEN : v3(.80f, .88f, .93f), v3(1), saturate(1 - (s.t - at[i]) * 2.5f)); c.text(part[i], 80 + (textWidth(pre + part[i]) - textWidth(part[i])) * cap, base, cap, -1, i == 2 ? .18f : .150f); } pre += part[i]; } c.alpha = 1; c.col = {.16f, .24f, .31f}; c.fill(80, 868, 1600, 4);
        // 3. what it was for
        const vec3 leaf = {.27f, .74f, .43f}; c.col = leaf; leafIcon(c, {190, 1190}, 230); c.text("LIFE SUPPORT ON", 350, 995, 46, -1, .15f); c.text("1,204 PLANTS", 350, 1175, 118, -1, .160f);
        { std::string t = "T-" + s.clock; const vec3 grey = {.40f, .46f, .51f}; c.col = DIM; c.fill(84, 1300, 12, 40); c.fill(108, 1300, 12, 40); c.text("BURN TIMER STOPPED", 145, 1338, 40, -1, .16f); c.col = grey; c.text(t, 80, 1462, 92, -1, .13f); field(c, "CREW ABOARD", "0", 830, 1335, WHITE * .85f, 92); field(c, "ALTITUDE", "312 KM", 1230, 1335, WHITE * .85f, 92); footer(c, "INC 51.6°    CABIN 101.2 kPa    BUS 28.1 V    LOAD 6.4 kW"); }
        orbit(c, {2120, 1150}, 152, k, 14 + 14 * s.t, -18.f + 1.5f * s.t); c.col = lerp(AMBER, GREEN, k); c.alpha = k; c.text("ORBIT HOLDING", 2120, 1512, 50, 0, .16f); c.alpha = 1;
    }
    c.glow(9, .16f); smudges(im); im.dirty = true;
}
static uint32_t uiKey(const TabletState& s) { uint32_t h = hash2(s.screen + 1, s.screen ? (uint32_t)(clampf(s.t, 0, 8) * 30 + .5f) : 0u); for (char ch : s.clock) h = hash2(h, (uint32_t)ch); return h & 0x3fffffff; }

TabletRig buildTablet(Scene& sc, const Xf& root) {
    TabletRig r; r.image = sc.image(2560, 1600); Mat sm; sm.kind = MK_SCREEN; sm.tex = r.image; sm.emit = v3(2.3f); sm.rough = .08f; sm.grime = .85f; sm.flags = MF_CLAYKEEP; int smat = sc.mat(sm);
    int b = sc.mesh("tablet_body"); body(sc, sc.meshes[b], smat, 0); r.body = sc.add(b, root, 3, "tablet_body"); r.button = sc.add(abortCap(sc), root * T(BX, ABY, CAPZ), 4, "tablet_abort");
    for (int k = 0; k < 2; k++) { SuitTabletHand H; const vec3 left = {BX + .0010f, -.0212f, .0030f}; suitTabletHand(H, k == 1, k == 0 ? v3(BX + .0008f, ABY - .0010f, CAPZ - TRAVEL - .0010f) : left, k == 0 ? HOVER_AT : left, k == 0 ? REST_AT : left, k == 0 ? std::function<float(vec3)>(bodyD) : [](vec3 p) { return bodyD({-p.x, p.y, p.z}); }); suitMaterials(sc, H.glove); suitMaterials(sc, H.sleeve);
        int g = sc.mesh(k ? "tablet_glove_l" : "tablet_glove_r"); sc.meshes[g] = std::move(H.glove); int s = sc.mesh(k ? "tablet_sleeve_l" : "tablet_sleeve_r"); sc.meshes[s] = std::move(H.sleeve); (k ? r.handL : r.handR) = sc.add(g, root, 5 + k, k ? "tablet_hand_l" : "tablet_hand_r"); sc.add(s, root, 7 + k, k ? "tablet_arm_l" : "tablet_arm_r");
        if (k == 0) { int q = sc.mesh("tablet_thumb_rest"); sc.meshes[q] = std::move(H.rest); sc.names["tablet_rest_mesh#"] = q; } }
    poseTablet(sc, r, root, TabletState{}); return r;
}
void poseTablet(Scene& sc, const TabletRig& r, const Xf& root, const TabletState& s) {
    for (const char* n : {"tablet_body", "tablet_hand_l", "tablet_hand_r", "tablet_arm_l", "tablet_arm_r"}) { int i = sc.find(n); if (i >= 0) sc.inst[i].xf = root; }
    // right thumb: at ease on the bumper, raised over the key, down on the key, and back to the bumper once the burn is cancelled.
    // Every joint blends the rotation vectors of the raised and the pressing pose; the key goes down exactly as far as the pulp pushes it.
    // It is over the key a second into the beat, stays down 0.35 s after the screen has answered, and only then lets go.
    const float p = fmaxf2(saturate(s.press), s.screen ? 1 - smootherstep(.35f, .72f, s.t) : 0.f), h = s.screen ? 1 - smootherstep(.80f, 1.75f, s.t) : smootherstep(.68f, 1.12f, s.t); const Mesh& q = sc.meshes[sc.names["tablet_rest_mesh#"]];
    vec3 rot[3]; for (int k = 0; k < 3; k++) rot[k] = q.N[k] * p + q.N[k + 4] * ((1 - h) * (1 - p)); auto joint = [&](int k, float w) { float an = length(rot[k]); return an * w > 1e-6f ? Raxis(rot[k], an * w / DEG) : Xf{}; };
    vec3 tip = q.P[3]; for (int k = 2; k >= 0; k--) tip = q.P[k] + joint(k, 1).dir(tip - q.P[k]); const float down = clampf(CAPZ - (tip.z - q.UV[3].x), 0.f, TRAVEL), top = CAPZ - down;
    sc.inst[r.button].xf = root * T(BX, ABY, top); sc.inst[r.button].emit = abortLamp(s, down / TRAVEL);
    int key = (int)uiKey(s); int& last = sc.names["tablet_ui_state#"]; if (last != key) { drawUi(sc.images[r.image], s); last = key; }
    int pk = 1 + (int)(p * 20000) + 20001 * (int)(h * 20000); int& lp = sc.names["tablet_press_state#"]; if (lp == pk) return; lp = pk;
    int hm = sc.inst[r.handR].mesh; Mesh& m = sc.meshes[hm]; if (q.P.size() != m.P.size() + 8) return;
    parallelFor((int)(m.P.size() / 4096 + 1), [&](int b) { size_t e = std::min(m.P.size(), (size_t)(b + 1) * 4096); for (size_t i = (size_t)b * 4096; i < e; i++) { const size_t j = i + 8; const float w[3] = {q.UV[j].x, q.UV[j].y, q.A[j].x}; if (w[0] <= 1e-4f && w[1] <= 1e-4f) { m.P[i] = q.P[j]; m.N[i] = q.N[j]; continue; } vec3 P = q.P[j], N = q.N[j]; for (int k = 2; k >= 0; k--) if (w[k] > 0) { Xf R = joint(k, w[k]); P = q.P[k] + R.dir(P - q.P[k]); N = R.dir(N); }
        if (P.z < top + .0006f && fabsf(P.x - BX) < .0085f && fabsf(P.y - ABY) < .0132f && w[2] > .5f) { P.z = top + .0006f; N = normalize(N + v3(0, 0, -1)); }   // the pad flattens on the key
        if (P.z < BUMPZ && w[2] > .3f && P.x > .0890f && P.x < .1362f && P.y < -.060f && P.y > -.094f) { P.z = BUMPZ; N = normalize(N + v3(0, 0, -1)); }                       // and on the bumper
        m.P[i] = P; m.N[i] = N; } });
    // where the cloth of the web stretches between palm and thumb, rotated normals are wrong: take them from the deformed surface
    const size_t nc = std::min((size_t)q.UV[7].x, m.P.size()); std::vector<float> mix(nc); parallelFor((int)(nc / 8192 + 1), [&](int b) { size_t e = std::min(nc, (size_t)(b + 1) * 8192); for (size_t i = (size_t)b * 8192; i < e; i++) { float g = 0; for (float w : {q.UV[i + 8].x, q.UV[i + 8].y, q.A[i + 8].x}) g = std::max(g, 6 * w * (1 - w)); mix[i] = saturate(g); } });
    std::vector<vec3> acc(nc, v3(0)); for (size_t t = 0; t + 2 < m.I.size(); t += 3) { const uint32_t a = m.I[t], b = m.I[t + 1], c = m.I[t + 2]; if (a >= nc || b >= nc || c >= nc || mix[a] + mix[b] + mix[c] <= 0) continue; vec3 n = cross(m.P[b] - m.P[a], m.P[c] - m.P[a]); acc[a] += n; acc[b] += n; acc[c] += n; }
    parallelFor((int)(nc / 8192 + 1), [&](int b) { size_t e = std::min(nc, (size_t)(b + 1) * 8192); for (size_t i = (size_t)b * 8192; i < e; i++) if (mix[i] > 0 && length2(acc[i]) > 1e-24f) m.N[i] = normalize(lerp(m.N[i], normalize(acc[i]), mix[i])); });
    sc.touch(hm);
}

static void vBody(Scene& sc) { int img = sc.image(2560, 1600); Mat sm; sm.kind = MK_SCREEN; sm.tex = img; sm.emit = v3(2.3f); sm.grime = .55f; sm.flags = MF_CLAYKEEP; int smat = sc.mat(sm); drawUi(sc.images[img], TabletState{}); int b = sc.mesh("tablet_body"); body(sc, sc.meshes[b], smat, 0); sc.add(b, Xf{}, 3); sc.add(abortCap(sc), T(BX, ABY, CAPZ), 4); }
static void vHands(Scene& sc) { buildTablet(sc, Xf{}); }
static void vHover(Scene& sc) { TabletRig r = buildTablet(sc, Xf{}); TabletState s; s.t = 1.50f; poseTablet(sc, r, Xf{}, s); }
static void vRelease(Scene& sc) { TabletRig r = buildTablet(sc, Xf{}); TabletState s; s.screen = 1; s.t = .62f; poseTablet(sc, r, Xf{}, s); }
static void posed(Scene& sc, float press, int screen, float t) { TabletRig r = buildTablet(sc, Xf{}); TabletState s; s.press = press; s.screen = screen; s.t = t; poseTablet(sc, r, Xf{}, s); }
static void vPress(Scene& sc) { posed(sc, 1, 0, 2.4f); }
static void vHalf(Scene& sc) { posed(sc, .5f, 0, 2.2f); }
static void vAfter(Scene& sc) { posed(sc, 0, 1, 2.6f); }
static void screenOnly(Scene& sc, const TabletState& s) { int img = sc.image(2560, 1600); Mat sm; sm.kind = MK_SCREEN; sm.tex = img; sm.emit = v3(1.f); sm.flags = MF_CLAYKEEP; int smat = sc.mat(sm); drawUi(sc.images[img], s); int b = sc.mesh("tablet_body"); body(sc, sc.meshes[b], smat, 0); sc.add(b, Xf{}, 3); int k = sc.add(abortCap(sc), T(BX, ABY, CAPZ), 4); sc.inst[k].emit = abortLamp(s, 0); }
static void vScr0(Scene& sc) { screenOnly(sc, TabletState{}); }
static void vScr1(Scene& sc) { TabletState s; s.screen = 1; s.t = 2.6f; screenOnly(sc, s); }
static void vScr1a(Scene& sc) { TabletState s; s.screen = 1; s.t = .75f; screenOnly(sc, s); }
REGISTER_ASSET("tablet/body", vBody)
REGISTER_ASSET("tablet/in_hands", vHands)
REGISTER_ASSET("tablet/in_hands_pressed", vPress)
REGISTER_ASSET("tablet/in_hands_hover", vHover)
REGISTER_ASSET("tablet/in_hands_half", vHalf)
REGISTER_ASSET("tablet/in_hands_release", vRelease)
REGISTER_ASSET("tablet/in_hands_cancelled", vAfter)
REGISTER_ASSET("tablet/screen_decision", vScr0)
REGISTER_ASSET("tablet/screen_cancelled", vScr1)
REGISTER_ASSET("tablet/screen_cancelled_early", vScr1a)
