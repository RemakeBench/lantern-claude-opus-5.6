// The film: eight beats, their sets, light and motion.
#include "anim.h"
#include <memory>

static const int F0[9] = {1, 301, 601, 901, 1201, 1561, 1861, 2041, 2251};
int Film::shotOf(int f) { for (int s = 7; s > 0; s--) if (f >= F0[s]) return s; return 0; }
const char* Film::shotName(int s) { static const char* n[] = {"1-establishing", "2-docking", "3-corridor", "4-avionics", "5-greenhouse", "6-cupola", "7-choice", "8-sunrise"}; return n[s]; }

struct Shot { virtual ~Shot() {} virtual void build(Scene& sc) = 0; virtual void ready(Scene&) {} virtual void pose(Scene& sc, float t, float T) = 0; };
static void sunlight(Scene& sc, vec3 dir, vec3 L = {100, 98, 95}) { sc.sunDir = normalize(dir); sc.sunL = L; }
// Earth frame from a view azimuth: `east` in station space.
static void earth(Scene& sc, int region, vec3 up, vec3 east) { EarthP& E = sc.earth; E = EarthP{}; E.on = 1; E.region = region; E.up = normalize(up); E.east = normalize(east - E.up * dot(east, E.up)); E.north = cross(E.up, E.east); }
static const vec3 WARM{17.4f, 15.6f, 13.2f};

// The station with the mirror turned to a chosen attitude.
static const Xf MIRROR_TILT = ::T(-8.f, 0, 0) * Rx(114) * Ry(30);   // no longer tracking the sun: the dish looks down at the Earth
static void station(Scene& sc, const Xf& mirror) { buildSpine(sc, Xf{}); buildRing(sc, Xf{}); buildMirror(sc, T(MIRROR_X, 0, 0) * mirror); buildDockPort(sc, T(DOCK_X, 0, 0)); }
extern const float BOT_REST[5], BOT_TEND[5], BOT_TEND_LOOK[5], BOT_TEND_HEAD[2], BOT_TEND_LOOK_HEAD[2];
// ------------------------------------------------------------------ 1 establishing
struct Shot1 : Shot {
    void build(Scene& sc) override {
        station(sc, MIRROR_TILT); sunlight(sc, {-.22f, -.80f, .50f}, {142, 134, 122}); for (int i = 0; i < 4; i++) { float a = (45.f + 90.f * i) * DEG; sc.spotLight({29.5f, 5.2f * cosf(a), 5.2f * sinf(a)}, normalize(v3(-1.f, -.35f * cosf(a), -.35f * sinf(a))), .12f, 38, 75, v3(5200, 4500, 3500)); }   // hub work lamps left burning
        sc.spotLight({-56.f, -9.f, 7.f}, normalize(v3(-15.f, 8.f, -6.f)), .25f, 30, 70, v3(9500, 8200, 6400)); sc.spotLight({-50.f, -8.f, -3.f}, normalize(v3(-6.f, 7.f, 4.f)), .2f, 30, 70, v3(6500, 5600, 4400));   // and at the mirror's gimbal
        earth(sc, 0, {0, 0, 1}, {.10f, 1.f, 0}); sc.exposure = .047f; sc.maxDepth = 4; sc.vignette = .28f;
    }
    void pose(Scene& sc, float t, float T) override {
        float s = t / 10.f; sc.earth.ox = -40.f + 7.6f * t; sc.earth.oy = 0;
        std::vector<Key> k = {{0, {98, -73, 40}, {-8, -2, -9}, -7, 42, 95}, {5, {87, -64, 33}, {-14, -1, -10}, -10, 42, 85}, {10, {74, -55, 26}, {-20, 0, -10}, -13, 42, 75}};
        setCam(sc, keyAt(k, t), T, 1, .10f, .03f, {0, 0, 1}, 0);
    }
};
// ------------------------------------------------------------------ 2 docking
struct Shot2 : Shot {
    CockpitRig rig; Arm L, R; std::vector<int> dockLights, dockSpill; int crtInst = -1; size_t nStation = 0; std::vector<Xf> home; vec3 sun0;
    void build(Scene& sc) override {
        station(sc, MIRROR_TILT); nStation = sc.inst.size(); rig = buildCockpit(sc, Xf{});
        ArmSpec a; a.pose = HP_GRIP; a.gripR = .021f; a.forearm = {-.80f, .30f, -.50f}; a.left = true; a.seed = 2; L.build(sc, a, "arm_l"); a.left = false; a.forearm = {-.80f, -.30f, -.50f}; a.seed = 3; R.build(sc, a, "arm_r");

        dockLights = named(sc, "dock_light"); for (int i : dockLights) { (void)i; dockSpill.push_back(sc.sphereLight({0, 0, 0}, .045f, v3(1))); }
        { size_t n1 = sc.inst.size(); buildTugExterior(sc, Xf{}); for (size_t i = n1; i < sc.inst.size(); i++) sc.inst[i].hidden = true; int n = sc.find("tug_ring"); if (n >= 0) sc.inst[n].hidden = false; } sunlight(sc, {.62f, -.42f, .58f}); earth(sc, 0, {0, 0, 1}, {-.7f, .7f, 0}); sc.exposure = .055f; sc.maxDepth = 5; sc.vignette = .3f;
        // cabin light: two pod floods, the CRT's own glow, a soft fill from behind the pilot
        for (int s = -1; s <= 1; s += 2) { sc.spotLight({.640f, s * .309f, -.014f}, {-.032f, s * .462f, -.886f}, .012f, 34, 70, v3(17.f, 12.f, 7.2f)); if (s > 0) sc.rectLight({.535f, .447f, -.002f}, {.095f, .156f, .983f}, {.530f, -.834f, .155f}, .008f, .12f, v3(1300, 1000, 640)); else sc.spotLight({.544f, -.396f, -.060f}, normalize(v3(-.640f, .616f, -.460f)), .012f, 38, 72, v3(1.1f, 1.25f, 1.4f)); vec3 h = {.50f, s * .33f, -.36f}, l = {.20f, s * .62f, .22f}; sc.lights[sc.spotLight(l, normalize(h - l), .035f, 16, 34, v3(21.f, 18.8f, 15.6f))].flags = LF_FILL; sc.lights[sc.spotLight({.653f, s * .955f, .299f}, normalize(v3(.151f, s * .223f, -.963f)), .012f, 26, 60, v3(10.f, 7.4f, 4.7f))].flags = LF_FILL; }   // pod flood, breaker row strip, soft key on the glove
        sc.rectLight({.662f, 0, -.440f}, normalize(v3(-.695f, 0, .452f)), {0, 0, 1}, .28f, .19f, v3(.30f, 2.1f, .75f)); sc.rectLight({.02f, 0, .34f}, normalize(v3(.42f, 0, -.80f)), {0, 1, 0}, .60f, .16f, v3(96, 89, 79)); sc.rectLight({-.10f, .42f, .10f}, normalize(v3(.45f, -.18f, -.55f)), {0, 0, 1}, .16f, .16f, v3(44, 41, 36)); sc.spotLight({1.55f, 2.5f, 1.35f}, normalize(v3(-1.0f, -2.35f, -1.72f)), .05f, 14, 30, v3(560, 545, 515)); sc.spotLight({.745f, .085f, .38f}, {-.35f, 0, -1}, .02f, 30, 75, v3(9.f, 7.4f, 5.4f));
    }
    void ready(Scene& sc) override { for (size_t i = 0; i < nStation; i++) home.push_back(sc.inst[i].xf); sun0 = sc.sunDir; }
    static float range(float t) { return t >= 8.35f ? 0.f : fmaxf2(0.f, 9.677f * expf(-.25f * t) - 1.2f); }   // exponential approach from 8.5 m: speed = 0.30 + 0.25 * range
    void pose(Scene& sc, float t, float T) override {
        float r = range(t), v = (range(t - .05f) - range(t + .05f)) / .1f; if (t < .06f) v = (range(0) - range(.1f)) / .1f; bool hit = t > 8.35f; float shake = hit ? expf(-(t - 8.35f) * 3.2f) * sinf((t - 8.35f) * 38.f) * .006f : 0;
        float wob = saturate(r / 12.f); vec3 off = v3(0, .38f * gnoise(v3(T * .23f, 1, 0)), .30f * gnoise(v3(T * .21f, 5, 0))) * wob; float yaw = 1.1f * gnoise(v3(T * .19f, 9, 0)) * wob, pit = .9f * gnoise(v3(T * .22f, 13, 0)) * wob, roll = 2.6f * (1 - smoothstep(0, 6.5f, t)) + .5f * gnoise(v3(T * .2f, 17, 0)) * wob;
        Xf tug = T_(v3(DOCK_X + TUG_PROBE_X + r + shake, off.y, -TUG_PROBE_Z + off.z)) * Rz(180 + yaw) * Ry(pit) * Rx(roll);
        // everything is posed in the tug's frame, so the cockpit is razor steady and the station does the moving
        Xf inv = inverse(tug); for (size_t i = 0; i < home.size(); i++) sc.inst[i].xf = home[i]; poseDock(sc, saturate((t - 8.38f) / .60f)); for (size_t i = 0; i < home.size(); i++) sc.inst[i].xf = inv * sc.inst[i].xf; tug = Xf{};
        sc.sunDir = normalize(inv.dir(sun0)); sc.earth.up = normalize(inv.dir({0, 0, 1})); vec3 ea = inv.dir(normalize(v3(-.7f, .7f, 0))); sc.earth.east = normalize(ea); sc.earth.north = cross(sc.earth.up, sc.earth.east); sc.earth.ox = 7.6f * t;
        // stick deflections with small corrections; hands ride along
        float dx = 7.f * gnoise(v3(T * .9f, 21, 0)) * (hit ? .2f : 1), dy = 6.f * gnoise(v3(T * .8f, 25, 0)) * (hit ? .2f : 1), ex = 5.f * gnoise(v3(T * .7f, 29, 0)) - 7.f * pulse(6.2f, 6.6f, 7.6f, 8.2f, t); 
        auto stick = [&](int id, const Xf& b, Arm& a, float p, float q, int side) { if (id < 0) return; Xf s = tug * b * Ry(p) * Rx(q); sc.inst[id].xf = s; Xf g = s * T_(v3(0, 0, STICK_GRIP_Z)) * Rz(-18.f * side); sc.inst[a.inst].xf = g; };
        stick(rig.stickL, rig.stickLBase, L, ex, dy * .5f, 1); stick(rig.stickR, rig.stickRBase, R, dx, dy, -1);
        DockingState d; d.range = r; d.speed = hit ? .30f * (1 - saturate((t - 8.35f) / .62f)) : v; d.x = off.y; d.y = off.z; d.roll = roll; d.pitch = -pit; d.yaw = yaw; d.phase = t < 8.35f ? 0 : t < 9.0f ? 1 : 2; d.t = t; drawCrt(sc, rig, d); setDockLamps(sc, rig, d.phase);
        for (size_t i = 0; i < dockLights.size(); i++) { Inst& di = sc.inst[dockLights[i]]; di.emit = hit ? 3.2f : (.9f + 4.2f * smoothstep(.0f, .06f, .30f - fractf(T * 1.1f - (float)(i % 6) / 6.f))); vec3 lo, hi; sc.meshes[di.mesh].bounds(lo, hi); Light& l = sc.lights[dockSpill[i]]; vec3 c = di.xf.pt((lo + hi) * .5f); l.pos = c + normalize(c * -1.f) * .10f; bool wh = i == 1 || i == 4 || i == 7 || i == 10; l.L = (wh ? v3(300, 330, 370) : v3(420, 210, 40)) * di.emit; }
        Key k; k.p = tug.pt({0, .012f * gnoise(v3(T * .3f, 41, 0)), 0}); k.look = tug.pt({1, .03f * gnoise(v3(T * .22f, 43, 0)) - .01f, -.262f + .02f * smoothstep(5, 9, t)}); k.fov = 53; k.focus = lerp(3.2f, 1.6f, smoothstep(5, 8.5f, t)); setCam(sc, k, T, 2, .16f, .0025f, tug.dir({0, 0, 1}), .0005f);
    }
    static Xf T_(vec3 p) { return ::T(p); }
};
// ------------------------------------------------------------------ 3 corridor
struct Shot3 : Shot {
    Motes motes; Arm arm; std::vector<int> fl; std::vector<Xf> fh; int lamp = -1;
    void build(Scene& sc) override {
        buildCorridor(sc, Xf{}); { buildAvionics(sc, ::T(9.01f, 0, 0)); HatchRig h = buildHatch(sc, ::T(9.01f + AVIONICS_LEN, 0, 0)); poseHatch(sc, h, 0, 0); } buildFloaters(sc, Xf{}); fl = named(sc, "float_"); for (int i : fl) fh.push_back(sc.inst[i].xf);
        ArmSpec a; a.pose = HP_GRIP; a.gripR = .0165f; a.forearm = {-.86f, .10f, -.42f}; a.seed = 5; arm.build(sc, a, "arm_rail");
        motes.build(sc, {.2f, -1.0f, .1f}, {9.f, 1.0f, 2.1f}, 2200, 11, .00016f, .0006f); for (float x : {2.6f, 4.9f, 7.2f}) motes.beam(sc, {x, 1.05f, 1.50f}, normalize(v3(-.36f, -.78f, -.52f)), .185f, 2.4f, 2600, 100 + (uint32_t)(x * 10)); motes.drift = {.012f, .004f, -.003f};
        sunlight(sc, {.36f, .78f, .52f}, {33, 30.6f, 26.4f}); earth(sc, 0, {-.75f, .10f, .65f}, {0, 1, 0}); sc.earth.sunL = v3(46, 45.f, 43.f); sc.sunVol = 4.4f; sc.beamO = {2.6f, 1.05f, 1.50f}; sc.beamStep = 2.3f; sc.beamR = .195f; sc.beamK = .20f; sc.sunGobo = .96f; sc.med.sigma = .030f; sc.med.hetero = .20f; sc.med.freq = 3.2f; sc.med.g = .38f; sc.med.lo = {-.4f, -1.06f, 0}; sc.med.hi = {9.0f, 1.06f, 2.16f}; sc.exposure = 2.20f; sc.maxDepth = 8; sc.vignette = .18f; sc.visor = .6f; sc.bloom = .06f;
        for (float x : {2.6f, 4.9f, 7.2f}) { int l = sc.rectLight({x, 1.20f, 1.50f}, {0, -1, 0}, {0, 0, 1}, .42f, .42f, v3(5.6f, 5.5f, 5.4f), .02f); sc.lights[l].flags = LF_PORTAL; }
        sc.rectLight({-.42f, .05f, 1.12f}, {1, 0, 0}, {0, 0, 1}, .90f, 1.05f, v3(.75f, .72f, .68f));   // the tug's cabin light spilling in through the open airlock behind us
        sc.spotLight({8.72f, .10f, 2.00f}, normalize(v3(-1.f, -.02f, -.40f)), .05f, 24, 48, v3(6.4f, 7.1f, 8.0f));   // lamp over the far hatch rakes across the deck
        for (float x : {10.6f, 13.2f}) sc.rectLight({x, 0, 2.08f}, {0, 0, -1}, {0, 1, 0}, .10f, .30f, v3(30.f, 2.4f, 1.1f));   // the bay ahead burns red already
        lamp = sc.spotLight({0, 0, 0}, {1, 0, 0}, .012f, 8, 44, v3(3.4f, 3.65f, 3.9f), .5f);
    }
    void ready(Scene& sc) override { arm.keep(sc); }
    void pose(Scene& sc, float t, float T) override {
        std::vector<Key> k = {{0, {-.05f, .10f, 1.36f}, {3.f, -.10f, 1.16f}, -5, 55, 2.2f}, {2.6f, {1.75f, .04f, 1.33f}, {4.9f, -.24f, 1.14f}, -2.5f, 55, 1.8f}, {4.3f, {2.86f, -.40f, 1.44f}, {4.9f, -1.10f, 1.08f}, .5f, 55, .85f}, {5.9f, {3.30f, -.38f, 1.45f}, {6.0f, -.95f, 1.10f}, 1.5f, 55, 1.0f}, {10.f, {6.0f, .05f, 1.32f}, {9.4f, .02f, 1.08f}, 4.f, 55, 3.2f}};
        Key q = keyAt(k, t); setCam(sc, q, T, 3, .30f, .010f);
        vec3 eye = sc.cam.c2w.pos(); float reach = ease(3.0f, 4.25f, t), rel = ease(6.0f, 6.9f, t); vec3 rail = {3.46f, -.93f, 1.32f}; vec3 shoulder = eye + v3(-.10f, -.22f, -.34f); vec3 from = eye + v3(.28f, -.36f, -.62f);
        vec3 p = lerp(from, rail, reach); if (rel > 0) p = lerp(rail, eye + v3(.05f, -.55f, -.75f), rel);
        // grip frame: +Z along the rail (thumb side forward), +X from the palm outwards to the wall
        vec3 zx = normalize(v3(1, 0, 0)), xx = normalize(v3(0, -.93f, .36f)); Xf g = xf_cols(xx, cross(zx, xx), zx, p); Xf tilt = Raxis({0, 1, 0}, 26.f * (1 - reach) + 20 * rel); g = T_(p) * (tilt * T_(-p)) * g; sc.inst[arm.inst].xf = g; sc.inst[arm.inst].hidden = t < 2.95f || t > 6.9f;
        if (!sc.inst[arm.inst].hidden) { vec3 wr = arm.fore * .10f; vec3 aim = inverse(g).dir(shoulder - g.pt(wr)); arm.bend(sc, aim, wr); }
        for (size_t i = 0; i < fl.size(); i++) { float s = (float)i; sc.inst[fl[i]].xf = T_(v3(.010f * t * (1 + .5f * sinf(s * 3)), .006f * t * cosf(s * 5), .005f * t * sinf(s * 7)) + v3(gnoise(v3(T * .11f, s, 0)), gnoise(v3(T * .1f, s, 4)), gnoise(v3(T * .12f, s, 8))) * .012f) * T_(fh[i].pos()) * Raxis({sinf(s * 2.1f), cosf(s * 1.3f), sinf(s * 4.7f) + .3f}, t * (3.5f + 4.f * fractf(s * .37f)) * (i & 1 ? 1 : -1)) * T_(-fh[i].pos()) * fh[i]; }
        motes.pose(sc, t); Light& l = sc.lights[lamp]; l.pos = sc.cam.c2w.pt({.11f, .10f, -.02f}); l.n = sc.cam.c2w.dir(normalize(v3(-.03f, -.06f, -1)));
    }
    static Xf T_(vec3 p) { return ::T(p); }
};
// ------------------------------------------------------------------ 4 avionics, 5 hatch and greenhouse, 6 cupola, 7 tablet share pieces
static const float XH = AVIONICS_LEN, XG = AVIONICS_LEN + .24f;   // hatch and greenhouse origins in avionics-local coordinates
static int suitLamp(Scene& sc, float I) { return sc.spotLight({0, 0, 0}, {1, 0, 0}, .014f, 7, 34, v3(1.0f, .97f, .90f) * I, 1.f); }
static void aimLamp(Scene& sc, int id, vec3 local = {-.10f, -.10f, -1}, vec3 at = {.21f, .17f, -.06f}) { Light& l = sc.lights[id]; l.pos = sc.cam.c2w.pt(at); l.n = sc.cam.c2w.dir(normalize(local)); }
struct Shot4 : Shot {
    AvionicsRig av; HatchRig ha; Arm arm; Motes motes; int lamp = -1, chest = -1; std::vector<int> strips, sl; 
    void build(Scene& sc) override {
        av = buildAvionics(sc, Xf{}); ha = buildHatch(sc, T(XH, 0, 0)); poseHatch(sc, ha, 0, 0);
        ArmSpec a; a.pose = HP_GRIP; a.gripR = .011f; a.forearm = {-.90f, .35f, -.20f}; a.seed = 7; arm.build(sc, a, "arm_rec"); motes.build(sc, {.2f, -.55f, .1f}, {5.8f, .55f, 2.1f}, 2600, 23);
        sc.med.sigma = .070f; sc.med.hetero = .88f; sc.med.freq = 3.2f; sc.med.g = .30f; sc.med.lo = {-.2f, -.75f, 0}; sc.med.hi = {6.f, .75f, 2.2f}; sc.exposure = 1.18f; sc.maxDepth = 6; sc.vignette = .35f; sc.visor = .9f; sc.bloom = .07f; sc.ambient = v3(.0230f, .0165f, .0165f);
        for (int i : named(sc, "em_strip")) { strips.push_back(i); }
        for (size_t k = 0; k < strips.size(); k++) { const Inst& in = sc.inst[strips[k]]; vec3 lo, hi; sc.meshes[in.mesh].bounds(lo, hi); vec3 c = in.xf.pt((lo + hi) * .5f); vec3 h = in.xf.dir((hi - lo) * .5f); h = vabs(h); int ax = h.x > h.y && h.x > h.z ? 0 : h.y > h.z ? 1 : 2; vec3 u = v3(0); u[ax] = h[ax]; float r = fmaxf2(.006f, (ax == 0 ? h.y + h.z : ax == 1 ? h.x + h.z : h.x + h.y) * .35f); vec3 toC = v3(0, c.y > 0 ? -1 : 1, c.z > 1.6f ? -1 : (c.z < .4f ? 1 : 0)); int li = sc.tubeLight(c - u + toC * (r + .012f), c + u + toC * (r + .012f), r, v3(27.f, 1.9f, .85f), .10f); sl.push_back(li); sc.inst[strips[k]].light = li; }
        lamp = suitLamp(sc, 3.4f); chest = sc.spotLight({0, 0, 0}, {1, 0, 0}, .03f, 25, 70, v3(.4f)); { int g = sc.spotLight({XH - .07f, 0, 1.52f}, normalize(v3(-1.f, .05f, -.36f)), .050f, 1.5f, 12.f, v3(30.f, 30.f, 19.f), 1.6f); sc.lights[g].flags = LF_PORTAL; } sc.rectLight({2.815f, -.70f, 1.385f}, {0, 0, -1}, {1, 0, 0}, .09f, .012f, v3(26, 19, 11.5f));   // recorder slot lamp
    }
    void ready(Scene& sc) override { arm.keep(sc); }
    void pose(Scene& sc, float t, float T) override {
        std::vector<Key> k = {{0, {.15f, .12f, 1.42f}, {2.2f, -.18f, 1.20f}, 3, 53, 1.7f}, {2.2f, {1.35f, .16f, 1.40f}, {2.75f, -.45f, 1.27f}, 1.5f, 53, 1.3f}, {3.7f, {2.48f, .24f, 1.40f}, {2.84f, -.55f, 1.26f}, 0, 50, .86f}, {5.6f, {2.78f, .27f, 1.44f}, {2.89f, -.50f, 1.255f}, -.5f, 48, .78f}, {8.3f, {2.80f, .33f, 1.47f}, {2.91f, -.36f, 1.23f}, -1, 48, .66f}, {10.f, {2.74f, .36f, 1.47f}, {2.95f, -.40f, 1.22f}, -1.5f, 48, .72f}};
        setCam(sc, keyAt(k, t), T, 4, .26f, .006f); aimLamp(sc, lamp, {-.19f, -.17f, -1}, {.31f, .25f, -.04f}); sc.lights[lamp].L = v3(1.f, .98f, .94f) * lerp(11.f, 3.6f, ease(.8f, 3.9f, t)); { Light& c = sc.lights[chest]; c.pos = sc.cam.c2w.pt({-.30f, -.12f, -.02f}); c.n = sc.cam.c2w.dir(normalize(v3(.22f, -.30f, -1.f))); c.L = v3(1.f, .95f, .86f) * (.42f * ease(2.6f, 3.6f, t)); }
        float un = ease(4.15f, 4.50f, t) * .5f + ease(5.05f, 5.40f, t) * .5f, pull = .43f * ease(6.1f, 8.8f, t); if (av.recorder >= 0) poseRecorder(sc, av, un, pull);
        Xf rec = av.recorder >= 0 ? sc.inst[av.recorder].xf : ::T(2.9f, -.55f, 1.28f); vec3 h = rec.pt(av.handleLocal); vec3 eye = sc.cam.c2w.pos();
        // the glove visits the left latch, the right latch, then the handle
        vec3 ll = h + v3(.085f, .040f, -.050f), rl = h + v3(-.085f, .040f, -.050f), off = eye + v3(-.30f, -.10f, -.62f); float a1 = ease(3.2f, 4.12f, t), a2 = ease(4.45f, 5.08f, t), a3 = ease(5.42f, 6.02f, t); vec3 p = lerp(lerp(lerp(off, ll, a1), rl, a2), h, a3); p += v3(0, .012f * pulse(4.12f, 4.25f, 4.4f, 4.55f, t) + .012f * pulse(5.02f, 5.15f, 5.3f, 5.45f, t), 0);
        // handle runs along X; palm faces -Y (into the rack), thumb side towards +X (the viewer's left), back of the hand up
        vec3 z = normalize(v3(1, 0, .10f * (1 - a3))), x = normalize(v3(0, -1, .12f)); x = normalize(x - z * dot(x, z)); Xf g = xf_cols(x, cross(z, x), z, p); sc.inst[arm.inst].xf = g; sc.inst[arm.inst].hidden = t < 3.18f; vec3 wr = arm.fore * .10f; if (t >= 3.18f) arm.bend(sc, inverse(g).dir(eye + v3(-.20f, .02f, -.36f) - g.pt(wr)), wr);
        for (size_t i = 0; i < av.leds.size(); i++) { float td = 7.0f + .28f * i + .12f * hashf((uint32_t)i, 5u); float e = t < td ? 1.f : 0.f; if (t > td - .35f && t < td) e = hashf((uint32_t)(t * 24), (uint32_t)i) > .5f ? 1.f : .08f; float idle = i % 3 == 1 ? (fractf(T * .9f + i * .3f) < .5f ? 1.f : .15f) : 1.f; sc.inst[av.leds[i]].emit = e * idle; }
        float fl = .92f + .08f * gnoise(v3(T * 7, 1, 1)); for (size_t i = 0; i < strips.size(); i++) { float f = i == 2 ? (hashf((uint32_t)(T * 14), 3u) > .25f ? 1.f : .25f) : fl; sc.inst[strips[i]].emit = f; sc.lights[sl[i]].L = v3(27.f, 1.9f, .85f) * f; } motes.pose(sc, T);
    }
};
struct Garden {   // greenhouse pieces shared by beats 5-7
    std::vector<int> bars, barL; std::vector<int> fans; std::vector<Xf> fanH; std::vector<int> drops, dropG, lfs; std::vector<Xf> lfH; std::vector<Xf> dropH; std::vector<vec3> barBase;
    void build(Scene& sc, const Xf& root, int nd) {
        buildGreenhouse(sc, root); buildCupola(sc, root * T(GREENHOUSE_LEN, 0, 1.35f)); buildDroplets(sc, root, nd, 5); for (int i : named(sc, "grow_")) { if (sc.inst[i].emit <= .02f) continue; float k = .16f + 1.10f * sqr(hashf((uint32_t)i * 7u, 21u)); sc.inst[i].emit *= lerp(1.f, k, .6f); vec3 L = WARM * (sc.inst[i].emit * k); bars.push_back(i); barL.push_back(attachRect(sc, i, {0, 0, -1}, L)); barBase.push_back(L); }
        { int cl = sc.find("cupola_lamp"); if (cl >= 0) attachRect(sc, cl, {0, 0, 1}, v3(52, 41, 28)); } { int bl = sc.find("board_lamp"); if (bl >= 0) { sc.inst[bl].emit = 1.6f; attachRect(sc, bl, {0, 0, 1}, v3(230, 188, 138)); } } fans = named(sc, "fan_"); for (int i : fans) fanH.push_back(sc.inst[i].xf); drops = named(sc, "drop_"); for (int i : drops) dropH.push_back(sc.inst[i].xf); lfs = named(sc, "leaf_float"); for (int i : lfs) lfH.push_back(sc.inst[i].xf); for (int k = 0; k < 2; k++) { int h = sc.find(k ? "drop_hero_1" : "drop_hero_0"); if (h >= 0) sc.sphereLight(sc.inst[h].xf.pos() + v3(-.22f, .16f, .34f), .030f, v3(46.f, 43.f, 38.f)); } dropG.assign(drops.size(), -1); for (int k = 0; k < 8; k++) for (int h : named(sc, ("drop_hero_" + std::to_string(k)).c_str())) for (size_t i = 0; i < drops.size(); i++) if (drops[i] == h) dropG[i] = k;
    }
    std::vector<float> e0;
    void pose(Scene& sc, float T, float level, float t) {
        for (const char* n : {"string_lights", "task_lamp"}) { int i = sc.find(n); if (i >= 0) sc.inst[i].emit = level < .5f ? .25f : (n[0] == 't' ? 3.5f : 1.f); }
        if (e0.empty()) for (int i : bars) e0.push_back(sc.inst[i].emit); for (size_t i = 0; i < bars.size(); i++) { sc.inst[bars[i]].emit = e0[i] * level; sc.lights[barL[i]].L = barBase[i] * level; }
        for (size_t i = 0; i < fans.size(); i++) sc.inst[fans[i]].xf = fanH[i] * Rz(T * 700.f + i * 40); for (size_t i = 0; i < drops.size(); i++) { float s = (float)i; vec3 o = v3(gnoise(v3(T * .08f, s, 1)), gnoise(v3(T * .07f, s, 5)), gnoise(v3(T * .09f, s, 9))) * .05f + v3(.012f * t * sinf(s), .01f * t * cosf(s * 3) * .4f, 0); if (dropG[i] >= 0) { float g = 60.f + dropG[i] * 7.f, w = .035f * sinf(T * 5.1f + g), u = .022f * sinf(T * 7.7f + g * 2); o = v3(gnoise(v3(T * .10f, g, 1)), gnoise(v3(T * .09f, g, 5)), gnoise(v3(T * .11f, g, 9))) * .018f; sc.inst[drops[i]].xf = ::T(o) * dropH[i] * ::S(1 + w, 1 - w * .5f + u, 1 - w * .5f - u); continue; } sc.inst[drops[i]].xf = ::T(o) * dropH[i]; } for (size_t i = 0; i < lfs.size(); i++) { float g = 200.f + i; vec3 o = v3(gnoise(v3(T * .06f, g, 1)), gnoise(v3(T * .07f, g, 5)), gnoise(v3(T * .05f, g, 9))) * .05f; vec3 c = lfH[i].pos(); sc.inst[lfs[i]].xf = ::T(c + o) * Raxis({sinf(g), cosf(g * 1.7f), sinf(g * 2.3f) + .2f}, T * (4.f + 5.f * fractf(g * .37f))) * ::T(-c) * lfH[i]; }
    }
};
struct Mist {   // spray from the robot's nozzle: a soft lit cone of fog plus droplets on slowing zero-g paths
    std::vector<int> id, cone;
    void build(Scene& sc, int n) {
        Mat m = sc.mats[M_PAPER]; m.color = {.95f, .96f, .97f}; m.grime = 0; m.rough = .12f; m.coat = 1.f; int mt = sc.mat(m); int me = sc.mesh("mist"); sc.pen(me, mt).sphere(1.f, 8); for (int i = 0; i < n; i++) { int q = sc.add(me, S(.0004f)); sc.inst[q].mask = MASK_CAMONLY; id.push_back(q); }
        // the spray itself: one ray-marched jet that rolls up into a drifting cloud (MK_JET)
        Mat g; g.kind = MK_JET; g.color = {0, 0, 0}; g.emit = {4.0f, 3.9f, 3.4f}; g.pat = {.007f, .46f, .33f, 1.f}; g.bumpScale = 8.0f; g.wear = 1.f; int gm = sc.mat(g), c = sc.mesh("mist_volume"); sc.pen(c, gm).lathe({{0, -.03f}, {1.05f, -.03f}, {1.05f, 1.42f}, {0, 1.42f}}, 0, 32); cone.push_back(sc.add(c, Xf{}, 3.f));
    }
    void pose(Scene& sc, vec3 noz, vec3 dir, float T, float on) {
        dir = normalize(dir); vec3 t, b; onb(dir, t, b); for (size_t k = 0; k < cone.size(); k++) { Inst& c = sc.inst[cone[k]]; c.xf = frame(noz, dir); c.emit = on * (.9f + .1f * gnoise(v3(T * 5.f, (float)k, 0))); c.tint = T * (k < 2 ? 2.6f : 1.1f); c.hidden = on < .01f; }
        for (size_t i = 0; i < id.size(); i++) { Rng r((uint32_t)i * 13 + 1); float life = r.r(.6f, 2.2f), ph = fractf(T / life + r.f()); float a = r.r(0, TAU), sp = .50f * powf(r.f(), .7f); float d = r.r(.55f, 1.0f) * (1 - expf(-ph * 2.4f)); vec3 p = noz + (dir + t * (cosf(a) * sp) + b * (sinf(a) * sp)) * d; p += v3(gnoise(p * 9.f + v3(T)), gnoise(p * 9.f + v3(5, T, 0)), gnoise(p * 9.f + v3(T, 0, 9))) * (.075f * ph); sc.inst[id[i]].xf = ::T(p) * S((r.p(.045f) ? r.r(.0009f, .0019f) : .00024f + .00066f * sqr(r.f())) * (1 - .4f * ph)); sc.inst[id[i]].hidden = on < .5f; }
    }
};
// Water beads sitting on the leaves that the spray reaches: sampled from the leaf meshes themselves, flattened on the surface.
static void wetLeaves(Scene& sc, vec3 noz, vec3 dir) {
    int bead = sc.mesh("wet_bead"); sc.pen(bead, M_WATER).sphere(1.f, 14); Rng r(77); size_t ni = sc.inst.size(); int n = 0; std::vector<std::pair<vec3, float>> put;
    for (size_t i = 0; i < ni && n < 2600; i++) {
        const Inst& in = sc.inst[i]; const Mesh& m = sc.meshes[in.mesh]; if (m.M.empty() || sc.mats[m.M[m.M.size() / 2]].kind != MK_LEAF) continue; vec3 o = in.xf.pos() - noz; float al = dot(o, dir); if (al < -.35f || al > 1.6f || length(o - dir * al) > 1.0f) continue;
        for (int k = 0; k < 2600; k++) { size_t t = (size_t)(r.f() * (m.M.size() - 1)); if (sc.mats[m.M[t]].kind != MK_LEAF) continue; uint32_t a = m.I[3 * t]; vec3 p = in.xf.pt(m.P[a]), q = p - noz; float d = dot(q, dir), rad = length(q - dir * d); if (d < .10f || d > 1.05f || rad > .06f + .46f * d) continue; vec3 nn = normalize(in.xf.dir(m.N[a])); if (dot(nn, dir) > .25f) continue; float s = r.p(.14f) ? r.r(.0024f, .0044f) : r.r(.0009f, .0021f); bool ok = true; for (auto& e : put) if (length(e.first - p) < (e.second + s) * 1.5f) { ok = false; break; } if (!ok) continue;
            put.push_back({p, s}); sc.add(bead, frame(p + nn * (s * .28f), nn) * S(s, s * r.r(.8f, 1.f), s * .55f), r.f() * 9.f); if (++n >= 2600) break; }
    }
}
struct Shot5 : Shot {
    vec3 mistDir{0, 1, 0};
    HatchRig ha; Garden gd; RobotRig bot; Arm arm; Motes motes; Mist mist; int lamp = -1; std::vector<int> strips; int seam = -1, burst = -1, chest = -1;
    void build(Scene& sc) override {
        buildAvionics(sc, Xf{}); ha = buildHatch(sc, T(XH, 0, 0)); gd.build(sc, T(XG, 0, 0), 60); bot = buildRobot(sc); mist.build(sc, 9000); robot(sc, 0, 0); wetLeaves(sc, bot.nozzle, mistDir); sc.wetO = bot.nozzle; sc.wetD = normalize(mistDir); sc.wetR = .62f; sc.spotLight({XG + 3.55f, -.62f, 2.42f}, normalize(v3(.72f, .66f, -2.0f)), .06f, 17, 38, v3(74.f, 67.f, 55.f));   /* one strong work light over the aisle: key and shadow on the robot */ burst = sc.spotLight({XH + 1.25f, .10f, 1.95f}, normalize(v3(-1.f, 0, -.30f)), .05f, 16, 40, v3(18.f, 17.f, 12.f), 3.0f);   /* greenhouse light bursts through the opening hatch */
        ArmSpec a; a.pose = HP_GRIP; a.gripR = .013f; a.forearm = {-.86f, .08f, -.42f}; a.seed = 9; arm.build(sc, a, "arm_crank"); motes.build(sc, {3.6f, -.55f, .1f}, {XG + 5, .6f, 2.1f}, 2200, 31);
        for (int i : named(sc, "rec_led")) sc.inst[i].emit = 0; for (int i : named(sc, "em_strip")) { strips.push_back(i); sc.inst[i].emit = .35f; }
        sc.med.sigma = .036f; sc.med.hetero = .75f; sc.med.air = v3(.027f, .029f, .026f); sc.med.lo = {2.5f, -1.7f, 0}; sc.med.hi = {XG + 10, 1.7f, 2.7f}; sc.med.g = .4f; earth(sc, 1, {-.18f, 0, 1}, {0, -1, 0}); sunlight(sc, {-.72f, .60f, -.40f}, v3(0)); sc.earth.night = 4.2f; sc.earth.aurora = 1.1f; sc.earth.stars = .38f; sc.earth.ox = -80.f; sc.earth.oy = -500.f; for (int q = -1; q <= 1; q += 2) sc.sphereLight({XH - 1.25f, q * .60f, 1.72f}, .035f, v3(78.f, 4.4f, 1.9f));   /* night over the Earth in the far window; the red strips of the bay still burn */
        sc.exposure = .9f; sc.saturation = 1.20f; sc.maxDepth = 6; sc.vignette = .32f; sc.visor = .85f; sc.bloom = .07f; sc.ambient = v3(.0058f, .0058f, .0056f); lamp = suitLamp(sc, 1.9f); chest = sc.spotLight({0, 0, 0}, {1, 0, 0}, .05f, 40, 85, v3(.1f)); sc.lights[chest].flags = LF_FILL;
        seam = sc.rectLight({XH - .035f, 0, .338f}, normalize(v3(-1.f, 0, -.42f)), {0, 0, 1}, .86f, .010f, v3(140.f, 121.f, 70.f), .25f); 
    }
    void ready(Scene& sc) override { arm.keep(sc); }
    void pose(Scene& sc, float t, float T) override {
        float crank = 250.f * ease(2.45f, 4.2f, t), open = ease(4.25f, 5.9f, t); { float k = (1 - smoothstep(4.3f, 4.9f, t)) * (1.f + .05f * gnoise(v3(T * 3.f, 3, 3))); sc.lights[seam].L = v3(140.f, 121.f, 70.f) * k; } { Light& c = sc.lights[chest]; c.pos = sc.cam.c2w.pt({.10f, .30f, .06f}); c.n = sc.cam.c2w.dir(normalize(v3(.25f, -.9f, -.55f))); c.L = v3(1.f, .97f, .90f) * (.075f * (1.f - ease(4.9f, 5.8f, t))); }   /* spill on the near sleeve */ sc.lights[burst].L = v3(18.f, 17.f, 12.f) * (ease(4.2f, 4.7f, t) * (1.f - ease(5.0f, 6.1f, t))); if (ha.door >= 0) poseHatch(sc, ha, crank, open);
        std::vector<Key> k = {{0, {XH - 2.7f, .10f, 1.40f}, {XH, -.05f, .72f}, 3, 53, 2.4f}, {1.9f, {XH - 1.05f, .05f, 1.30f}, {XH, .0f, .95f}, 1, 53, 1.0f}, {4.1f, {XH - .82f, .03f, 1.30f}, {XH, .02f, 1.06f}, 0, 53, .80f}, {5.4f, {XH - .62f, -.04f, 1.27f}, {XH + 3.f, .0f, 1.05f}, 0, 54, 3.0f}, {7.4f, {XG + .95f, -.10f, 1.26f}, {XG + 4.2f, .06f, .92f}, -1, 54, 3.2f}, {9.6f, {XG + 2.15f, -.16f, 1.22f}, {XG + 4.2f, .10f, .72f}, -1, 52, 2.2f}, {12.f, {XG + 2.62f, -.18f, 1.22f}, {XG + 4.3f, .22f, .86f}, -.5f, 51, 1.8f}};
        setCam(sc, keyAt(k, t), T, 5, .26f, .006f); aimLamp(sc, lamp); sc.lights[lamp].L = v3(2.9f, 2.8f, 2.6f) * ((.42f + .58f * ease(.6f, 2.0f, t)) * (1.f - .8f * ease(5.4f, 7.4f, t))); sc.exposure = lerp(2.7f, 1.06f, ease(2.6f, 6.6f, t));
        vec3 eye = sc.cam.c2w.pos(); Xf cr = ha.crank >= 0 ? sc.inst[ha.crank].xf : ::T(XH - .1f, 0, 1.05f); vec3 g0 = cr.pt(ha.gripLocal); float re = ease(1.2f, 2.35f, t), rl = ease(4.2f, 4.9f, t); vec3 off = eye + v3(.10f, -.40f, -.62f); vec3 p = lerp(lerp(off, g0, re), eye + v3(-.05f, -.5f, -.8f), rl);
        vec3 x = {1, 0, 0}, z = normalize(v3(0, .55f, .83f)); Xf g = xf_cols(x, cross(z, x), z, p); sc.inst[arm.inst].xf = g; sc.inst[arm.inst].hidden = t < 1.15f || t > 4.9f; if (!sc.inst[arm.inst].hidden) { vec3 wr = arm.fore * .10f; arm.bend(sc, inverse(g).dir(eye + v3(-.10f, -.25f, -.36f) - g.pt(wr)), wr); }
        gd.pose(sc, T, 1.f, t); motes.pose(sc, T); robot(sc, t, T);
    }
    void robot(Scene& sc, float t, float T) {
        RobotPose r; float look = pulse(7.6f, 8.5f, 10.4f, 11.3f, t); r.base = ::T(XG + 4.35f, .02f, 0) * Rz(206.f); r.headYaw = lerp(BOT_TEND_HEAD[0], BOT_TEND_LOOK_HEAD[0], look) + 3.f * gnoise(v3(T * .5f, 3, 0)); r.headPitch = lerp(BOT_TEND_HEAD[1], BOT_TEND_LOOK_HEAD[1], look); r.eye = .85f + 2.2f * look; float sw = (1 - look); for (int i = 0; i < 5; i++) r.arm[i] = lerp(BOT_TEND[i], BOT_TEND_LOOK[i], look); r.arm[0] += 9.f * sinf(T * .9f) * sw; r.arm[3] += 4.f * sinf(T * 1.4f) * sw; r.track = T * .01f; float on = 1.f - smoothstep(.10f, .40f, look); if (!bot.parts.empty()) poseRobot(sc, bot, r); int hand = sc.find("bot_hand"); vec3 side = hand >= 0 ? normalize(sc.inst[hand].xf.col(0)) : v3(0, 1, 0); mistDir = side; mist.pose(sc, bot.nozzle, side, T, on);
    }
};
static constexpr float PARK = 9.41f;   // robot on its HOME plate, nose just short of the dock contacts, watching the window
struct Shot6 : Shot {
    static constexpr vec3 MP{212.f, 66.f, 27.f};
    Garden gd; RobotRig bot; Motes motes; int blocker = -1, skyL = -1; 
    void build(Scene& sc) override {
        Xf root{}; gd.build(sc, root, 40); bot = buildRobot(sc); motes.build(sc, {6.5f, -.9f, .3f}, {11.5f, .9f, 2.3f}, 900, 41);
        skyL = sc.rectLight({11.9f, 0, 1.30f}, {-1, 0, -.05f}, {0, 0, 1}, 1.5f, 1.5f, v3(0));   // the aurora's own light through the cupola: a rim on ribs and robot
        // the station's own mirror hangs in view outside the cupola
        buildMirror(sc, frame(MP, normalize(v3(-.955f, .135f, -.132f)), {0, 0, 1}));
        int b = sc.mesh("earth_shadow"); sc.pen(b, M_NONE).box(900.f, 1.f, 900.f, .1f); blocker = sc.add(b, Xf{}, 0, "earth_shadow"); sc.inst[blocker].mask = 32;
        sc.exposure = 1.50f; sc.saturation = 1.22f; sc.maxDepth = 6; sc.vignette = .28f; sc.visor = 0; sc.bloom = .06f; earth(sc, 1, {-.18f, 0, 1}, {0, -1, 0});
    }
    void pose(Scene& sc, float t, float T) override {
        float dusk = t / 10.f; vec3 sd = normalize(v3(-.72f, .60f, -.12f)); sunlight(sc, sd, v3(17, 11, 5.4f)); sc.earth.night = 4.6f * smoothstep(-.1f, .5f, dusk) + 3.0f; sc.earth.aurora = 1.5f + 1.5f * smoothstep(.0f, .5f, dusk); sc.earth.auroraT = T; sc.earth.stars = .38f * smoothstep(.2f, .7f, dusk); sc.earth.ox = -40.f + 7.6f * t; sc.earth.oy = -500.f; sc.earth.expo = 1; sc.exposure = 1.50f; sc.lights[skyL].L = v3(.32f, 1.05f, .58f) * (1.1f * smoothstep(.10f, .6f, dusk));
        float slide = lerp(-58.f, 66.f, ease(.2f, 8.4f, t)); vec3 dn = normalize(v3(.1f, .35f, 1.f)); dn = normalize(dn - sd * dot(dn, sd)); Xf bx = frame(MP + sd * 500.f + dn * (-450.f + slide), dn, sd); sc.inst[blocker].xf = bx;
        std::vector<Key> k = {{0, {6.75f, .16f, 1.42f}, {10.8f, .16f, 1.22f}, 2, 54, 3.2f}, {4.f, {7.10f, .22f, 1.45f}, {10.9f, .10f, 1.02f}, 0, 55, 5.f}, {7.4f, {7.24f, .28f, 1.46f}, {10.9f, -.03f, .80f}, -1.f, 56, 2.9f}, {10.f, {7.27f, .29f, 1.47f}, {10.9f, -.04f, .77f}, -1.5f, 56, 2.6f}}; setCam(sc, keyAt(k, t), T, 6, .22f, .005f);
        gd.pose(sc, T, lerp(.84f, .60f, ease(.4f, 4.6f, t)), t); motes.pose(sc, T); RobotPose r; float in = ease(4.0f, 7.4f, t); r.base = ::T(lerp(7.1f, PARK, in), -.02f + .02f * in, 0); r.headYaw = lerp(0.f, -14.f, ease(7.2f, 8.4f, t)); r.headPitch = lerp(0.f, 16.f, ease(7.0f, 8.4f, t)); r.track = lerp(7.1f, PARK, in); r.eye = .8f; if (!bot.parts.empty()) poseRobot(sc, bot, r);
    }
};
struct Shot7 : Shot {
    Garden gd; RobotRig bot; TabletRig tab; Motes motes; int key = -1, glowL = -1;
    void build(Scene& sc) override {
        gd.build(sc, Xf{}, 40); bot = buildRobot(sc); tab = buildTablet(sc, Xf{}); motes.build(sc, {8.f, -.9f, .3f}, {11.5f, .9f, 2.3f}, 500, 43); earth(sc, 1, {-.18f, 0, 1}, {0, -1, 0}); sc.earth.night = 3.6f; sc.earth.aurora = 3.0f; sc.earth.stars = .38f; sunlight(sc, {-.72f, .60f, -.40f}, v3(0)); sc.earth.sunL = v3(100, 98, 95); sc.exposure = .66f; sc.saturation = 1.18f; sc.maxDepth = 6; sc.vignette = .3f; sc.visor = 0; sc.bloom = .05f; key = sc.rectLight({8.1f, .95f, 2.25f}, {.55f, -.65f, -.75f}, {0, 0, 1}, .7f, .25f, v3(96.f, 90.f, 82.f)); { int a = sc.rectLight({10.3f, .1f, 1.75f}, normalize(v3(-1.f, 0, -.30f)), {0, 0, 1}, .8f, .30f, v3(3.4f, 9.0f, 6.4f)); sc.lights[a].flags = LF_FILL; }   /* the aurora behind draws an edge on case and gloves */ glowL = sc.rectLight({0, 0, 0}, {0, 0, 1}, {0, 1, 0}, .20f, .125f, v3(.55f, .85f, 1.35f)); 
    }
    void pose(Scene& sc, float t, float T) override {
        sc.earth.auroraT = T; sc.earth.ox = 36.f + 7.6f * t; sc.earth.oy = -500.f; gd.pose(sc, T, .30f, t); motes.pose(sc, T); Key k{0, {8.50f, .10f, 1.46f}, {9.18f, .06f, 1.15f}, 0, 50, .50f}; k.p.z += .012f * sinf(T * .9f); k.fov = lerp(48.f, 42.f, smoothstep(0, 6, t)); setCam(sc, k, T, 7, .22f, .004f, {0, 0, 1}, .0030f);
        Xf cam = sc.cam.c2w; float bob = .5f * gnoise(v3(T * .5f, 2, 2)); Xf root = T_(lerp(v3(8.885f, .075f, 1.283f), v3(8.865f, .075f, 1.290f), smoothstep(0, 5, t))) ; vec3 zz = normalize(cam.pos() - root.pos()); Xf f = frame(root.pos(), normalize(zz + v3(0, .02f * bob, .10f)), {0, 0, 1}) * Rz(.8f * bob); TabletState s; float press = pulse(2.05f, 2.42f, 2.62f, 3.0f, t); s.press = press; s.screen = t < 2.46f ? 0 : 1; s.t = s.screen ? t - 2.46f : t; int sec = 7 - (int)(t + .35f); if (s.screen) sec = 7 - (int)(2.46f + .35f); char b[16]; snprintf(b, 16, "14:22:%02d", sec); s.clock = b; if (tab.body >= 0) poseTablet(sc, tab, f, s); { Light& l = sc.lights[glowL]; l.pos = f.pt({0, 0, .004f}); l.u = f.col(0) * .10f; l.v = f.col(1) * .0625f; l.n = f.col(2); l.L = s.screen ? v3(3.4f, 8.6f, 5.0f) : v3(5.8f, 6.8f, 9.0f); } sc.cam.focus = dot(root.pos() - cam.pos(), -cam.col(2));
        RobotPose r; float lk = ease(3.2f, 4.3f, t); r.base = ::T(PARK, 0, 0); r.headYaw = -14.f; r.headPitch = 16.f; r.track = PARK; (void)lk; r.eye = .8f; if (!bot.parts.empty()) poseRobot(sc, bot, r);
    }
    static Xf T_(vec3 p) { return ::T(p); }
};
// ------------------------------------------------------------------ 8 sunrise
static const Xf MIRROR_DAWN = ::T(-8.f, 0, 0) * Rx(238.6f) * Ry(30);   // turned back to the sun for the last image
static constexpr float MIRROR_END = -2.5f;
struct Shot8 : Shot {
    size_t m0 = 0, m1 = 0; std::vector<int> plume, dl, pl; std::vector<std::string> plumeName; std::vector<int> all; std::vector<Xf> home;
    void build(Scene& sc) override {
        buildSpine(sc, Xf{}); buildRing(sc, Xf{}); m0 = sc.inst.size(); buildMirror(sc, T(MIRROR_X, 0, 0) * MIRROR_DAWN); m1 = sc.inst.size(); buildDockPort(sc, T(DOCK_X, 0, 0)); poseDock(sc, 1); buildTugExterior(sc, T(DOCK_X + TUG_PROBE_X, 0, -TUG_PROBE_Z) * Rz(180)); for (auto& k : sc.names) if (k.first.rfind("tug_plume_", 0) == 0) { plume.push_back(k.second); plumeName.push_back(k.first.substr(10)); } dl = named(sc, "dock_light"); sunlight(sc, {-1, .2f, -.3f}); earth(sc, 2, {0, 0, 1}, {-1, .2f, 0}); sc.exposure = .20f; sc.earth.night = 14.f; sc.ambient = v3(.105f, .135f, .19f); sc.maxDepth = 4; sc.vignette = .3f; sc.flare = 1.f; sc.bloom = .020f; sc.lights.clear(); 
        { vec3 q = {74.f, -46.f, 92.f}; sc.rectLight(q, normalize(v3(70.f, 0, 0) - q), {1, 0, 0}, 40, 26, v3(8.6f, 10.2f, 13.0f)); sc.lights.back().flags = LF_FILL; vec3 w = {-30.f, -95.f, -30.f}; sc.rectLight(w, normalize(v3(20.f, 0, 0) - w), {0, 0, 1}, 50, 50, v3(1.7f, 1.9f, 2.4f)); }   // broad blue skylight from one side, so the hulls keep their shape
        // tug work lamps give the dock a readable accent against the dark hull
        sc.spotLight({DOCK_X + 3.2f, 1.2f, 1.9f}, {-1, -.25f, -.3f}, .05f, 16, 40, v3(150, 144, 130)); sc.spotLight({DOCK_X + 3.2f, -1.2f, 1.9f}, {-1, .25f, -.3f}, .05f, 16, 40, v3(150, 144, 130)); { vec3 b = {-62.f, -52.f, 34.f}; sc.rectLight(b, normalize(v3(-20.f, 0, 0) - b), {0, 0, 1}, 26, 26, v3(3.6f, 4.2f, 5.2f)); sc.lights.back().flags = LF_FILL; }   /* keeps the back of the dish readable */ sc.sphereLight({DOCK_X + 9.f, -9.f, 15.f}, 2.2f, v3(30.f, 34.f, 42.f)); sc.spotLight({DOCK_X + 21.f, 9.f, 3.f}, normalize(v3(-13.f, -9.f, -3.4f)), .5f, 14, 26, v3(3300.f, 1750.f, 820.f));   // sky-side fill on the tug
        for (size_t i = 0; i < plume.size(); i++) { int pi = atoi(plumeName[i].c_str()); pl.push_back(pi < 16 && pi % 4 == 0 ? sc.sphereLight(sc.inst[plume[i]].xf.pt({0, 0, .22f}), .07f, v3(0)) : -1); }   // each burn lights the hull beside it
    }
    void ready(Scene& sc) override { for (size_t i = 0; i < sc.inst.size(); i++) { all.push_back((int)i); home.push_back(sc.inst[i].xf); } }
    void pose(Scene& sc, float t, float T) override {
        sc.exposure = lerp(.32f, .20f, ease(.2f, 2.6f, t)); float el = lerp(-20.35f, -17.9f, saturate(t / 7.f)); vec3 h = normalize(v3(-.760f, .650f, 0)); vec3 sd = h * cosf(el * DEG) + v3(0, 0, sinf(el * DEG)); sunlight(sc, sd); sc.earth.ox = 7.6f * t;
        float mv = .035f * t * t * .5f * 3.f; const Xf turn = Rx(lerp(-7.5f, MIRROR_END, ease(.4f, 4.6f, t)));   // the dish swings back to the sun and lights up facet by facet as the title comes in
        for (size_t i = 0; i < all.size(); i++) { Xf x = (i >= m0 && i < m1) ? turn * home[i] : home[i]; x.m[3] += mv; sc.inst[all[i]].xf = x; }
        for (size_t i = 0; i < plume.size(); i++) {   // tow burn: four forward thrusters in short pulses, with a soft start and tail-off
            float ph = fractf(T * 1.15f + .23f * (float)(((int)i / 4) % 4)), k = pl[i] < 0 || t < .35f ? 0.f : smoothstep(0.f, .07f, ph) * (1.f - smoothstep(.62f, .74f, ph)); Inst& in = sc.inst[plume[i]]; in.hidden = k <= .01f; in.emit = k * ((plumeName[i] == "0" ? .20f : .45f + .75f * hashf((uint32_t)i, 91u)) * (.40f + .60f * hashf((uint32_t)floorf(T * 1.15f), 40u + (uint32_t)i))) * (8.f + 2.f * gnoise(v3(T * 17, (float)i, 0))); in.tint = T * 9.f + i; in.xf = in.xf * S(2.15f);
            if (pl[i] >= 0) { Light& l = sc.lights[pl[i]]; l.pos = in.xf.pt({0, 0, .20f}); l.L = v3(900.f, 1150.f, 1600.f) * (k * in.emit / 8.f); }
        } for (size_t i = 0; i < dl.size(); i++) sc.inst[dl[i]].emit = 1.5f;
        std::vector<Key> k = {{0, {116.5f, -24.0f, 6.3f}, {84.f, 1.5f, -1.9f}, 3, 43, 60}, {7, {121.5f, -26.8f, 7.2f}, {82.5f, 3.f, -2.7f}, 1, 43, 60}}; Key q = keyAt(k, t); setCam(sc, q, T, 8, .08f, .03f, {0, 0, 1}, 0); sc.title = ease(2.9f, 4.4f, t); sc.fade = 1.f - smoothstep(6.5f, 6.97f, t);
    }
};
static std::unique_ptr<Shot> makeShot(int s) { switch (s) { case 0: return std::make_unique<Shot1>(); case 1: return std::make_unique<Shot2>(); case 2: return std::make_unique<Shot3>(); case 3: return std::make_unique<Shot4>(); case 4: return std::make_unique<Shot5>(); case 5: return std::make_unique<Shot6>(); case 6: return std::make_unique<Shot7>(); default: return std::make_unique<Shot8>(); } }
static std::unique_ptr<Shot> g_shot;
Scene& Film::at(double frame) {
    int s = shotOf((int)frame);
    if (!sc || set != s) { sc = std::make_unique<Scene>(); g_shot = makeShot(s); set = s; g_shot->build(*sc); validateScene(*sc); sc->finalize(); g_shot->ready(*sc); }
    g_shot->pose(*sc, (float)((frame - F0[s]) / FPS), (float)((frame - 1) / FPS)); return *sc;
}
