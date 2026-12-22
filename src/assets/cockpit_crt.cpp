// Tug cockpit: the docking CRT, its housing and its picture.
#include "cockpit_parts.h"
namespace ck {
static const float SW = .300f, SH = .210f, SR = .020f;       // visible screen
static float bulge(float x, float y) { const float R = .62f; return sqrtf(R * R - x * x - y * y) - R; }   // 0 at the middle, -26 mm in the corners
static void crtSheet(const Pen& g, float w, float h, float r, int nx, int ny, float lift) {   // spherical faceplate with rounded corners, uv = picture coordinates
    uint32_t b = (uint32_t)g.m->P.size();
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) {
        float y = (-.5f + (float)j / ny) * h, c = fmaxf2(0.f, fabsf(y) - (h * .5f - r)), hw = w * .5f - r + sqrtf(fmaxf2(0.f, r * r - c * c)), x = (-1 + 2.f * i / nx) * hw; const float R = .62f;
        g.v({x, y, bulge(x, y) + lift}, {x / R, y / R, sqrtf(1 - (x * x + y * y) / (R * R))}, {x / SW + .5f, y / SH + .5f}, {0, 0});
    }
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { uint32_t a = b + j * (nx + 1) + i; g.q(a, a + 1, a + nx + 2, a + nx + 1); }
}
int crtUnit(Bld& b) {
    Xf X = frame(CRT_C, -CRT_C); int img = b.sc.image(1600, 1120);
    Mat m; m.kind = MK_SCREEN; m.tex = img; m.emit = {5.5f, 5.5f, 5.5f}; m.rough = .08f; m.grime = .85f; m.flags = MF_CLAYKEEP; int ms = b.sc.mat(m);
    { int id = b.sc.mesh("cp_crt_screen"); crtSheet(b.sc.pen(id, ms), SW + .004f, SH + .004f, SR, 72, 52, 0); b.sc.add(id, b.root * X, 2.2f, "cp_crt"); }
    Pen g = b.part("cp_crt_unit", M_CREAM_INT, 6.6f).at(X);
    // tube face edge: thick ground glass rim between phosphor and gasket (the phosphor sheet itself carries the polished front)
    g.mt(M_PLASTIC_GREY).sweep(to3(rrect(SW + .006f, SH + .006f, SR + .003f, 12)), prof({{-.0035f, -.036f}, {.0015f, -.036f}, {.0015f, -.004f}, {-.0035f, -.010f}}, .0010f, true), true, {0, 0, 1});
    // bezel: deep rounded frame that funnels down to the glass, gasket lip against the tube
    Poly mid = rrect(SW, SH, SR, 12); Path loop = to3(mid);
    g.mt(M_GASKET).sweep(loop, prof({{-.0015f, -.034f}, {.012f, -.034f}, {.012f, .002f}, {.004f, .002f}, {-.0015f, -.004f}}, .0014f, true), true, {0, 0, 1});
    g.mt(M_PLASTIC_BLACK).sweep(loop, pf({{.003f, -.028f}, {.030f, -.028f}, {.030f, .012f}, {.023f, .0205f}, {.014f, .0200f}, {.005f, .002f}}, .0055f, true, 28, 5), true, {0, 0, 1});
    // cast housing face with control columns left and right
    Poly face = filletPoly({{-.213f, -.160f}, {.213f, -.160f}, {.213f, .098f}, {.180f, .134f}, {-.180f, .134f}, {-.213f, .098f}}, .014f, 6); ew(g.mt(M_CREAM_INT), .0055f).at(0, 0, .000f).plate(face, .022f, .0035f, {offsetPoly(mid, .0255f)}); 
    ew(g.mt(M_DARK_INT), .002f).at(0, 0, -.055f).plate(offsetPoly(face, -.008f), .092f, .003f, {offsetPoly(mid, .013f)});   // shell behind the face
    { std::vector<Poly> rings = {offsetPoly(face, -.012f), offsetPoly(face, -.012f)}; for (auto& q : rings[1]) q = v2(q.x * .78f, q.y * .74f); int n = (int)rings[0].size(); Pen gd = g; g.mat = M_DARK_INT; uint32_t v0 = (uint32_t)g.m->P.size(); for (int i = 0; i <= n; i++) for (int k = 0; k < 2; k++) { vec2 p = rings[k][i % n], q0 = rings[k][(i + n - 1) % n], q1 = rings[k][(i + 1) % n]; vec2 d = normalize(q1 - q0); g.v({p.x, p.y, k ? -.215f : -.100f}, {d.y, -d.x, -.3f}, p, {0, 0}); } for (int i = 0; i < n; i++) g.q(v0 + 2 * i, v0 + 2 * i + 1, v0 + 2 * i + 3, v0 + 2 * i + 2); g.at(0, 0, -.214f).plate(rings[1], .008f, .002f); g = gd; }
    // anti-reflection shroud: black cloth-faced sheet over the housing so the display does not mirror in the windshield
    { Pen t = g.at(T(0, .1352f, -.048f) * Rx(-90)); t.mt(M_VELCRO).plate(rrect(.342f, .100f, .010f), .0024f, .0009f); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) rivet(t.at(s * .150f + 0.f * i, -.036f + i * .024f, .0012f), .0040f, M_STEEL_DARK); }
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 9; i++) g.mt(M_ALU_DARK).at(T(s * .170f, -.070f + i * .0165f, -.158f) * Ry(s * 18.3f)).box(.034f, .0026f, .088f, .0008f);    // heat-sink fins on the tube driver
    { Pen r = g.at(T(0, 0, -.2182f) * Ry(180)); panel(r.mt(M_DARK_INT).at(0, -.050f, 0), .230f, .060f, .003f, .006f, .08f, F_PAN, .0045f); placard(r.at(-.045f, -.050f, .003f), .100f, .036f, {"CRT UNIT 2", "14 kV  WAIT 5 MIN"}, {M_PLASTIC_YELLOW}); warnTriangle(r.at(.065f, -.050f, .003f), .032f, M_INK_YELLOW); } connector(g.at(T(.05f, .03f, -.216f) * Ry(180)), .016f); connector(g.at(T(-.05f, .03f, -.216f) * Ry(180)), .012f);
    // face screws, engraved legends
    Pen f = g.at(0, 0, .011f); for (float x : {-.2045f, .2045f}) for (float y : {-.1500f, .0925f}) screwSocket(f.at(x, y, 0), .0048f);
    // left column: five soft keys with engraved captions; right column: brightness, contrast, press-to-test
    const char* L[] = {"DOCK", "NAV", "PROP", "CAM", "TEST"}; for (int i = 0; i < 5; i++) { Pen k = f.at(-.2005f, .070f - i * .0335f, 0); key(b, k, .0125f, .0125f, "", i == 0 ? M_LAMP_AMBER : -1, .30f, X * T(-.2005f, .070f - i * .0335f, .011f), i == 0 ? "cp_lit_crtmode" : ""); label(k.at(-.0008f, -.0130f, 0), L[i], .0036f, M_INK_BLACK); }
    rheostat(f.at(.2005f, .062f, 0), .0062f, .72f, "BRT", M_INK_BLACK); rheostat(f.at(.2005f, .020f, 0), .0062f, .55f, "CON", M_INK_BLACK); roundButton(f.at(.2005f, -.022f, 0), .0055f, M_PLASTIC_RED); label(f.at(.2005f, -.036f, 0), "DEGAUSS", .0026f, M_INK_BLACK);
    { Pen k = f.at(.2005f, -.062f, 0); led(k, .0032f, M_LED_OFF); b.lamp(X * T(.2005f, -.062f, .0113f), [&](const Pen& p) { p.lathe({{.0033f, .0004f}, {.0033f, .0026f}, {.0028f, .0041f}, {.0016f, .0051f}, {0, .0054f}}, 0, 20); }, M_LED_GREEN, .8f, "cp_lit_crtpwr"); label(f.at(.2005f, -.073f, 0), "PWR", .0030f, M_INK_BLACK); }
    // chin below the bezel: engraved legends, serial plate, tape note, all clear of the rubber lip
    label(f.at(-.188f, -.1478f, 0), "DOCKING DISPLAY", .0052f, M_INK_BLACK, -1); { Pen q = f.at(-.040f, -.1478f, 0); ew(q.mt(M_ALU_BRUSHED), .0006f).at(0, 0, .0004f).plate(rrect(.078f, .0115f, .0014f), .0008f, .0002f); label(q.at(0, 0, .0008f), "P/N 4410-09  SER 0117", .0040f, M_INK_BLACK); for (int i = -1; i <= 1; i += 2) rivet(q.at(i * .0362f, 0, .0008f), .0018f); }
    tapeLabel(f.at(T(.052f, -.1478f, 0) * Rz(-1)), .060f, .0112f, "TAP IF BLANK", 21); warnTriangle(f.at(.1015f, -.1476f, 0), .0118f, M_INK_RED); label(f.at(.110f, -.1478f, 0), "CAUTION 14 kV", .0052f, M_INK_RED, -1);
    worn(f.at(-.2005f, .000f, .0f), .012f, .150f, 160, .8f); worn(f.at(.2005f, -.022f, .0f), .018f, .020f, 161, .5f);
    // glare hood: folded sheet with rolled rubber lip, screwed to the housing top and cheeks
    { Prof lip = prof({{-.0032f, -.0032f}, {.0032f, -.0032f}, {.0032f, .0032f}, {-.0032f, .0032f}}, .0026f, true, 28, 3); Path e = fillet({{-.1810f, -.010f, .0125f}, {-.1790f, .045f, .0240f}, {-.1660f, .1215f, .056f}, {.1660f, .1215f, .056f}, {.1790f, .045f, .0240f}, {.1810f, -.010f, .0125f}}, .012f, 6);
      Path r = e; for (auto& p : r) { p.z = .009f; } int n = (int)e.size(); for (int side = 0; side < 2; side++) { uint32_t v0 = (uint32_t)g.m->P.size(); Pen h = g.mt(M_DARK_INT); float t = side ? .0024f : 0; for (int i = 0; i < n; i++) { vec3 d = normalize(e[std::min(n - 1, i + 1)] - e[std::max(0, i - 1)]); vec3 o = normalize(cross(v3(0, 0, 1), v3(d.x, d.y, 0))); vec3 out = o; for (int k = 0; k < 2; k++) h.v((k ? r[i] : e[i]) + out * t, side ? out : -out, {i * .01f, (float)k}, {k ? 0.f : 1.f, 0}); } for (int i = 0; i + 1 < n; i++) { uint32_t a = v0 + 2 * i; if (side) h.q(a, a + 1, a + 3, a + 2); else h.q(a, a + 2, a + 3, a + 1); } }
      g.mt(M_RUBBER_BLACK).sweep(e, lip, false, {0, 0, 1}); for (int i = 0; i < 5; i++) screwPan(g.at(T(-.128f + .064f * i, .1240f, .022f) * Rx(-90)), .0042f, M_STEEL); }
    // trunnion yoke: side cheeks with friction knobs, tie bar, bolted to the dash frame
    for (int s = -1; s <= 1; s += 2) { Pen y = g.at(T(s * .2215f, -.02f, -.055f) * Ry(s * 90.f)); y.mt(M_ALU).at(0, 0, 0).plate(filletPoly({{-.050f, -.140f}, {.050f, -.140f}, {.036f, .018f}, {.018f, .034f}, {-.018f, .034f}, {-.036f, .018f}}, .010f), .007f, .0015f, {movePoly(circle(.016f, 24), {0, -.060f})}); y.mt(M_ALU_DARK).at(0, 0, .005f).cyl(.0165f, .004f, .001f, 32); knob(y.at(0, 0, .007f), .0125f, 40 * s); }
    g.mt(M_ALU).at(0, -.165f, -.060f).box(.450f, .010f, .085f, .0025f); for (int i = 0; i < 4; i++) hexBolt(g.at(T(-.18f + .12f * i, -.160f, -.030f) * Rx(-90)), .0065f);
    // anti-vibration mounts between the tie bar and the pedestal: cup, rubber bellows, spreader plate, earthing braid
    for (int s = -1; s <= 1; s += 2) { vec3 w0 = X.pt({s * .100f, -.1700f, -.060f}); Pen q = g.at(inverse(X) * T(w0)); ew(q.mt(M_ALU_DARK), .0016f).at(0, 0, -.006f).plate(rrect(.074f, .062f, .008f), .008f, .0018f); for (int i = 0; i < 4; i++) hexBolt(q.at((i & 1 ? 1 : -1) * .027f, (i & 2 ? 1 : -1) * .021f, -.002f), .0060f); q.mt(M_STEEL).at(0, 0, -.0135f).cyl(.0225f, .007f, .001f, 40);
        std::vector<vec2> b2; for (int i = 0; i <= 36; i++) { float t = i / 36.f; b2.push_back({.0185f + .0055f * fabsf(sinf(t * PI * 3)), -.052f + .036f * t}); } q.mt(M_RUBBER_BLACK).latheP(prof(b2, 0, false, 60), 44); q.mt(M_STEEL).at(0, 0, -.0535f).cyl(.0245f, .005f, .001f, 40); ew(q.mt(M_ALU), .0016f).at(0, 0, -.060f).plate(rrect(.086f, .074f, .010f), .009f, .002f); for (int i = 0; i < 4; i++) screwSocket(q.at((i & 1 ? 1 : -1) * .032f, (i & 2 ? 1 : -1) * .026f, -.0555f), .0055f); q.mt(M_COPPER).tube(spline({{s * .030f, .022f, -.004f}, {s * .043f, .030f, -.016f}, {s * .044f, .031f, -.042f}, {s * .032f, .026f, -.054f}}, 8), .0022f, 8); }
    loom(g, {{.05f, .03f, -.29f}, {.06f, -.03f, -.32f}, {.03f, -.12f, -.30f}, inverse(X).pt({.838f, -.02f, -.655f}), inverse(X).pt({.850f, -.10f, -.70f})}, 7, .0032f, {M_CABLE_BLACK, M_CABLE_GREY, M_CABLE_RED}, .08f, 3);
    return img;
}
static void aCrt(Scene& sc) { Bld b{sc}; CockpitRig r; r.crtImage = crtUnit(b); weather(sc, 0); DockingState s; s.range = 6.4f; s.speed = 1.88f; s.x = -.14f; s.y = .10f; s.roll = -2.2f; s.pitch = .6f; s.yaw = -1.1f; s.t = .2f; drawCrt(sc, r, s); }
static void aPhases(Scene& sc) {   // the picture in its four film states: approach far, approach near, contact, hard dock
    DockingState S[4]; S[0].range = 8.4f; S[0].speed = 2.37f; S[0].x = .55f; S[0].y = -.32f; S[0].roll = 6; S[0].pitch = -1.4f; S[0].yaw = 2.6f; S[1].range = 2.27f; S[1].speed = .86f; S[1].x = -.06f; S[1].y = .04f; S[1].roll = .7f; S[1].t = 5; S[2].range = .02f; S[2].speed = .12f; S[2].phase = 1; S[2].t = 8.8f; S[3].phase = 2; S[3].range = 0; S[3].speed = 0; S[3].t = 10;
    for (int i = 0; i < 4; i++) { Bld b{sc}; b.root = T(0, i & 1 ? -.225f : .225f, 0) * T(CRT_C) * T(normalize(v3(.545f, 0, .838f)) * (i < 2 ? .16f : -.16f)) * T(-CRT_C); CockpitRig r; r.crtImage = crtUnit(b); drawCrt(sc, r, S[i]); }
}
REGISTER_ASSET("cockpit/crt", aCrt)
REGISTER_ASSET("cockpit/crt_phases", aPhases)
}

// Picture. phase 0 approach, 1 contact, 2 hard dock. x (+left), y (+up) are the lateral offsets of the target in metres, roll in degrees.
// During phase 1 the capture latches close as the residual closing speed dies out (0.30 m/s -> 0/12, 0 m/s -> 12/12).
// The picture changes once per film frame: every time slice of a frame shows what its first slice showed, so digits never smear.
void drawCrt(Scene& sc, const CockpitRig& r, const DockingState& now) {
    if (r.crtImage < 0) return; static const Scene* hs = nullptr; static int hi = -1; static long hf = -1; static DockingState hd; long fr = (long)floorf(now.t * 30.f + .25f);
    if (int ab = sc.find("att_ball"); ab >= 0) sc.inst[ab].xf = ck::ballBase(&sc) * Rz(now.roll) * Rx(now.pitch) * Ry(now.yaw);   // the attitude ball shows the same angles, degree for degree
    { Image& q = sc.images[r.crtImage]; if (hs == &sc && hi == r.crtImage && hf == fr && fabsf(hd.t - now.t) < .5f / 30.f && q.px.size() > 3 && q.px[3] == 255 && hd.t != now.t) return; hs = &sc; hi = r.crtImage; hf = fr; hd = now; }   // later slice of the same frame: keep the picture
    const DockingState& s = hd; Image& im = sc.images[r.crtImage]; Canvas c(im); const float W = 1600, H = 1120; const vec3 G{.40f, 1.f, .58f}, D{.17f, .60f, .31f}, F{.08f, .30f, .16f};
    c.clear({.0035f, .024f, .0125f}); auto pen = [&](vec3 k) { c.col = k; c.alpha = 1; }; char b[64]; bool blink = fractf(s.t * 1.6f) < .62f;
    // header
    pen(G); c.text("LANTERN-4 / DECOM", 84, 142, 62, -1, .17f, 1.1f); c.text("DOCK A", W - 84, 142, 62, 1, .17f, 1.1f); pen(D); c.fill(84, 176, W - 168, 5);
    for (int i = 0; i <= 40; i++) c.fill(84 + (W - 168) * i / 40.f - 1.5f, 181, 3, i % 10 == 0 ? 20 : 9);
    // reticle
    const vec2 C{800, 560}; const float R = 292; pen(D); c.circle(C, R, 4); c.circle(C, R * .5f, 3); for (int i = 0; i < 72; i++) { float a = TAU * i / 72, r0 = R - (i % 9 == 0 ? 34 : (i % 3 == 0 ? 20 : 11)); c.line(C + v2(cosf(a), sinf(a)) * r0, C + v2(cosf(a), sinf(a)) * (R - 3), i % 9 == 0 ? 6.f : 3.f); }
    // capture ring: twelve latches around the reticle, filled when shut
    int shut = s.phase >= 2 ? 12 : (s.phase == 1 ? (int)(12.f * saturate(1.f - fabsf(s.speed) / .30f) + .5f) : 0);
    for (int i = 0; i < 12; i++) { float a0 = i * 30.f + 6, a1 = i * 30.f + 24; if (i < shut) { pen(G); c.circle(C, R + 27, 24, a0, a1); } else { pen(D); c.circle(C, R + 17, 3, a0, a1); c.circle(C, R + 37, 3, a0, a1); for (float a : {a0, a1}) { vec2 d = v2(cosf(a * DEG), -sinf(a * DEG)); c.line(C + d * (R + 17), C + d * (R + 37), 3); } } }
    // fixed own-ship cross
    pen(D); for (int k = 0; k < 4; k++) { vec2 d = k == 0 ? v2(1, 0) : k == 1 ? v2(-1, 0) : k == 2 ? v2(0, 1) : v2(0, -1); c.line(C + d * 26, C + d * (R * .5f - 16), 4); }
    // approach gates: octagons that swell as the port comes closer, rolling with the target
    vec2 off = {clampf(-s.x * 260.f, -R * .78f, R * .78f), clampf(-s.y * 260.f, -R * .78f, R * .78f)}; vec2 tc = C + off; float cr = cosf(s.roll * DEG), sr = sinf(s.roll * DEG); auto rot = [&](vec2 p) { return v2(p.x * cr + p.y * sr, -p.x * sr + p.y * cr); };
    float rng = fmaxf2(s.range, .05f); float port = clampf(250.f / (rng + .9f), 78.f, 230.f);
    for (int k = 0; k < 3; k++) { float q = port * (k == 0 ? 1.f : k == 1 ? .66f : 1.42f); if (q > 262) continue; std::vector<vec2> p; for (int i = 0; i < 8; i++) { float a = (22.5f + 45 * i) * DEG; p.push_back(tc + rot(v2(cosf(a), sinf(a)) * q)); } pen(k == 0 ? G : D); c.poly(p, k == 0 ? 5.f : 3.f, true); }
    pen(G); { float a = 46, w = 8; for (int k = -1; k <= 1; k += 2) { c.line(tc + rot({k * 9.f, 0}), tc + rot({k * a, 0}), w); c.line(tc + rot({0, k * 9.f}), tc + rot({0, k * a}), w); } c.line(tc + rot({-11, -a - 20}), tc + rot({0, -a - 36}), 6); c.line(tc + rot({11, -a - 20}), tc + rot({0, -a - 36}), 6); }
    // alignment ladder: lateral error scales at the left/bottom of the reticle, 0.1 m per rung
    { float x0 = C.x - R - 92, y0 = C.y; pen(D); c.line({x0, y0 - 240}, {x0, y0 + 240}, 3); for (int i = -5; i <= 5; i++) { float l = i == 0 ? 36 : (i % 5 == 0 ? 28 : 16); c.line({x0 - l * .5f, y0 + i * 48.f}, {x0 + l * .5f, y0 + i * 48.f}, i == 0 ? 5 : 3); } float y = y0 + clampf(-s.y * 480.f, -240, 240); pen(G); c.poly({{x0 + 12, y}, {x0 + 40, y - 16}, {x0 + 40, y + 16}}, 7, true); }
    { float x0 = C.x, y0 = C.y + R + 84; pen(D); c.line({x0 - 240, y0}, {x0 + 240, y0}, 3); for (int i = -5; i <= 5; i++) { float l = i == 0 ? 32 : (i % 5 == 0 ? 26 : 14); c.line({x0 + i * 48.f, y0 - l * .5f}, {x0 + i * 48.f, y0 + l * .5f}, i == 0 ? 5 : 3); } float x = x0 + clampf(-s.x * 480.f, -240, 240); pen(G); c.poly({{x, y0 - 12}, {x - 16, y0 - 38}, {x + 16, y0 - 38}}, 7, true); }
    // left column: range, closing speed and the range-dependent speed limit
    char u[16]; pen(D); c.text("RNG", 84, 258, 42, -1, .17f, 1.1f); c.text("M", 366, 258, 38, 1, .17f); pen(G); snprintf(b, 64, rng < .995f ? "%.2f" : "%.1f", s.phase ? 0.f : fmaxf2(0.f, s.range)); c.text(b, 366, 372, 92, 1, .17f, 1.05f);
    { const float v = fabsf(s.speed), lim = .30f + .28f * fmaxf2(0.f, s.range); const bool over = s.phase == 0 && v > lim * 1.02f; pen(over ? G : D); c.text("CLOSE", 84, 446, 42, -1, .17f, 1.1f); c.text("M/S", 366, 446, 34, 1, .17f);
      snprintf(b, 64, v < .995f ? "%.2f" : "%.1f", v); if (over && blink) { pen(G); c.rrect(76, 456, 300, 114, 6); c.col = {.01f, .07f, .035f}; c.text(b, 366, 560, 92, 1, .19f, 1.05f); } else { pen(G); c.text(b, 366, 560, 92, 1, .17f, 1.05f); if (over) c.rrect(76, 456, 300, 114, 6, 5); }
      // speed tape under the figure, limit marker underneath it, then the three small rows
      float x = 84, y = 594, w = 282; auto px = [&](float q) { return x + 7 + (w - 14) * sqrtf(saturate(q / 4.f)); }; pen(D); c.rrect(x, y, w, 32, 4, 3); for (float q : {.3f, 1.f, 2.f, 3.f}) c.line({px(q), y + 6}, {px(q), y + 26}, 3); pen(G); if (v > .002f) c.fill(x + 7, y + 7, px(v) - x - 7, 18);
      c.line({px(lim), y + 40}, {px(lim), y + 48}, 6); c.poly({{px(lim), y + 40}, {px(lim) - 13, y + 60}, {px(lim) + 13, y + 60}}, 6, true); auto row = [&](const char* n, const char* t, float yy) { pen(D); c.text(n, x, yy, 38, -1, .17f, 1.05f); pen(G); c.text(t, x + w, yy, 48, 1, .17f, 1.f); };
      snprintf(u, 16, lim < .995f ? "%.2f" : "%.1f", lim); row("LIM", u, 726); float k = s.range > .02f ? (v - .30f) / s.range : 0, tt = s.phase ? 0 : (k > .01f ? logf(v / .30f) / k : (v > .004f ? s.range / v : 999)); tt = fminf2(tt, 5999); snprintf(b, 64, "%02d:%02d", (int)tt / 60, (int)tt % 60); row("TTC", b, 804); pen(D); c.line({x, 832}, {x + w, 832}, 3); row("DOCK", "0.30", 900); }
    // right column: propellant, attitude errors
    { float x = 1234, w = 282; pen(D); c.text("PROP", x, 262, 44, -1, .17f, 1.1f); pen(G); float pr = 71.4f - .02f * s.t - (s.range < 40 ? (40 - s.range) * .03f : 0); snprintf(b, 64, "%.0f%%", pr); c.text(b, x + w, 262, 52, 1, .17f); pen(D); c.rrect(x, 292, w, 44, 4, 3); for (int i = 0; i < 14; i++) if (i < pr * .14f) { pen(G); c.fill(x + 8 + i * 19.2f, 300, 14, 28); }
      const char* n[] = {"PIT", "YAW", "ROL"}; float v[] = {s.pitch, s.yaw, s.roll}; for (int i = 0; i < 3; i++) { float y = 432 + i * 100; pen(D); c.text(n[i], x, y, 38, -1, .17f, 1.1f); snprintf(b, 64, "%+.1f°", fabsf(v[i]) < .05f ? 0.f : v[i]); pen(G); c.text(b, x + w, y, 46, 1, .17f, 1.05f); pen(D); c.line({x, y + 30}, {x + w, y + 30}, 3); float k = x + w * .5f + clampf(v[i] / 5.f, -1, 1) * w * .48f; c.line({x + w * .5f, y + 24}, {x + w * .5f, y + 36}, 3); pen(G); c.fill(k - 5, y + 22, 10, 16); }
      pen(D); c.text("RCS", x, 740, 34, -1, .17f, 1.1f); pen(G); c.text("VERN", x + w, 740, 40, 1, .17f, 1.05f); pen(D); c.text("LAT", x, 806, 34, -1, .17f, 1.1f); pen(G); snprintf(b, 64, "%d/12", shut); c.text(b, x + w, 806, 46, 1, .17f, 1.05f); }
    // phase banner
    { const char* m = s.phase >= 2 ? "HARD DOCK" : s.phase == 1 ? "CONTACT" : "APPROACH"; float y = 982; pen(G); std::string a = m, e; if (s.phase == 1 || s.phase >= 2) { snprintf(b, 64, "CAPTURE LATCHES %d/12", shut); e = b; } else { e = fabsf(s.speed) > (.30f + .28f * fmaxf2(0.f, s.range)) * 1.02f && s.phase == 0 ? "REDUCE SPEED" : fabsf(s.roll) < .95f && fabsf(s.pitch) < .95f && fabsf(s.yaw) < .95f && length(v2(s.x, s.y)) < .06f + .04f * fmaxf2(0.f, s.range) ? "ALIGNED" : "ALIGNING"; }   // the checklist's +-1 degree, and inside the approach cone
      float w = textWidth(a, 1.12f) * 60 + 64; if (s.phase == 0 || blink || s.phase >= 2) { c.rrect(84, y, w, 98, 6); c.col = {.01f, .07f, .035f}; c.text(a, 84 + w * .5f, y + 79, 60, 0, .19f, 1.12f); } else { c.rrect(84, y, w, 98, 6, 5); c.text(a, 84 + w * .5f, y + 79, 60, 0, .17f, 1.12f); }
      pen(G); c.text(e, W - 84, y + 75, 50, 1, .17f, 1.08f); }
    c.glow(13, .60f);
    // tube faults: the beam is a little soft everywhere and loses focus towards the corners; the phosphor is not evenly laid
    { const std::vector<uint8_t> src(im.px.begin(), im.px.end()); parallelFor(im.h, [&](int y) { const float v = (y + .5f) / im.h * 2 - 1; for (int x = 0; x < im.w; x++) { const float u = (x + .5f) / im.w * 2 - 1, e = saturate((u * u * .9f + v * v * .8f - .42f) / 1.05f), rr = .75f + 4.6f * e * e + .8f * e; int sum[3] = {0, 0, 0}, wt = 0; for (int k = 0; k < 9; k++) { const float a = TAU * k / 8.f, q = k == 8 ? 0.f : rr; int xx = std::clamp(x + (int)lroundf(q * cosf(a)), 0, im.w - 1), yy = std::clamp(y + (int)lroundf(q * sinf(a)), 0, im.h - 1), w1 = k == 8 ? 3 : 1; const uint8_t* z = &src[4 * ((size_t)yy * im.w + xx)]; for (int i = 0; i < 3; i++) sum[i] += z[i] * w1; wt += w1; }
        const float ph = 1.f + .13f * gnoise(v3(u * 2.3f, v * 1.9f, 4.f)) + .07f * gnoise(v3(u * 9.f, v * 7.f, 9.f)) + .05f * (u01(hash3(x / 2, y / 2, 5)) - .5f) - .16f * e; uint8_t* d = im.px.data() + 4 * ((size_t)y * im.w + x); for (int i = 0; i < 3; i++) d[i] = (uint8_t)std::clamp(sum[i] * ph / wt, 0.f, 255.f); } }); }
    // raster: scanlines, slow hum bar, corner falloff
    float hum = fractf(s.t * .21f); uint8_t* px = im.px.data(); parallelFor(im.h, [&](int y) { float sl = .90f + .10f * cosf(y * TAU / 8.f), v = (y + .5f) / im.h, hb = 1.f + .05f * expf(-sqr((fractf(v - hum + .5f) - .5f) * 7)); for (int x = 0; x < im.w; x++) { float u = (x + .5f) / im.w, ed = saturate(1.10f - 1.5f * (sqr(sqr(u * 2 - 1)) * .18f + sqr(sqr(v * 2 - 1)) * .18f)); float k = sl * hb * ed; uint8_t* q = px + 4 * ((size_t)y * im.w + x); for (int i = 0; i < 3; i++) q[i] = (uint8_t)std::min(255.f, q[i] * k); } });
    im.dirty = true;
}
