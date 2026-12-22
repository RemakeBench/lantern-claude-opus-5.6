// Avionics bay assembly: rack layout, name plates, strips, recorder slot. Beat 4 and the approach to the greenhouse hatch.
#include "modules.h"
#include <algorithm>
namespace avi {
constexpr float RU = .04445f, PW = .4826f, RY0 = .12435f, FACE = .55f;
enum BoxT { B_AMP, B_CARD, B_PSU, B_PATCH, B_TAPE, B_DRIVE, B_ATT, B_COOL, B_BUS, B_FAN, B_RF, B_RELAY, B_BATT, B_BLANK1, B_BLANK2, B_NOTE, B_DRAWER, B_CPU, B_VENT1, B_N };
struct BoxInfo { int u; vec3 lab; float lw, lh; };
BoxInfo boxInfo(int t, int var = 0); int boxMesh(Scene& sc, int t, int var); void namePlate(const Pen& g, float w, float h, const std::string& s, int style);
int rackFrameMesh(Scene& sc); int chaseMesh(Scene& sc, int var); int stripHousingMesh(Scene& sc); int stripLensMesh(Scene& sc); void stripBracket(const Pen& g); void openSlot(const Pen& g, int u); void danglers(const Pen& g, float h, int var); void wornRail(Scene& sc, const Pen& g, float len, float so, float r, uint32_t seed); int agedMat(Scene& sc, int id, int level); void ageMesh(Scene& sc, const std::string& prefix, int level, const std::vector<int>& ids); void slides(const Pen& g, float out);
void buildStructure(Scene& sc, const Xf& root, const std::vector<float>& chaseX, float len, bool racks); void addRecorder(Scene& sc, AvionicsRig& rig, const Xf& home); void crispInk(Scene& sc, const std::string& prefix, float wear); void handText(const Pen& g, const std::string& s, float cap, int align, int ink, uint32_t seed, float weight = .11f); void breakEdges(Scene& sc, const std::string& prefix, float freq);
constexpr int S_OPEN = 100, S_REC = 101;   // S_OPEN + 10*u: an empty opening of u units; S_REC: the recorder slot (6 units)
static const float BAY[9] = {.34f, .90f, 1.62f, 2.18f, 2.90f, 3.46f, 4.18f, 4.74f, 5.46f}, CHASE[4] = {1.26f, 2.54f, 3.82f, 5.10f};
static Xf faceXf(int side, float x) { return side < 0 ? xf_cols({-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {x, -FACE, 0}) : xf_cols({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {x, FACE, 0}); }
static const std::vector<int> STACK[2][9] = {   // arranged so that no unit or pair of units repeats at the same height in nearby racks
    {{B_FAN, B_BUS, B_RF, B_RELAY, B_NOTE, B_BATT, B_AMP, B_DRIVE, S_OPEN + 30, B_PATCH, B_BATT, B_DRAWER, B_BLANK2},
     {B_RELAY, B_AMP, B_FAN, B_CARD, S_OPEN + 30, B_BLANK1, B_NOTE, B_BUS, B_AMP, B_BLANK2, B_ATT, B_COOL, B_FAN},
     {B_BATT, B_BLANK2, B_PSU, B_DRAWER, B_CPU, B_PATCH, B_FAN, B_BLANK2, B_PSU, B_CARD, B_BUS, B_BLANK1, B_RF, B_AMP},
     {B_DRAWER, B_PSU, B_BATT, B_COOL, B_AMP, B_VENT1, B_ATT, S_OPEN + 70, B_PSU, B_DRIVE, B_BUS, B_PATCH, B_BLANK1},
     {B_BATT, B_BLANK1, B_PSU, B_COOL, B_DRIVE, B_CARD, B_PATCH, S_REC, B_FAN, B_DRAWER, B_TAPE, B_BLANK2},
     {B_RELAY, B_DRAWER, B_AMP, B_PSU, B_BLANK2, B_CARD, B_AMP, B_NOTE, B_PATCH, B_BATT, B_FAN, B_PSU},
     {B_BLANK2, B_BATT, B_CARD, B_NOTE, B_BUS, B_RF, B_PSU, B_TAPE, B_BLANK1, B_BLANK2, B_ATT, B_AMP},
     {B_CARD, B_BUS, B_AMP, B_PATCH, B_ATT, S_OPEN + 30, B_DRAWER, B_BLANK1, B_FAN, B_BLANK2, B_AMP, B_COOL, B_RELAY},
     {B_AMP, B_FAN, B_COOL, B_PSU, S_OPEN + 30, B_TAPE, B_AMP, B_BATT, B_BUS, B_DRAWER, B_BLANK2, B_PATCH, B_RF}},
    {{B_DRAWER, B_CARD, B_BLANK2, B_RELAY, B_DRIVE, B_PSU, B_BLANK1, B_RF, B_FAN, B_BUS, B_ATT, B_PSU, B_AMP},
     {B_ATT, B_RF, B_BUS, B_BATT, B_AMP, B_COOL, S_OPEN + 30, B_TAPE, B_AMP, B_PATCH, B_DRAWER, B_FAN},
     {B_RELAY, B_FAN, B_NOTE, B_PSU, B_RF, B_CARD, B_BUS, B_AMP, B_BLANK2, B_DRAWER, B_DRIVE, B_TAPE},
     {B_BATT, B_RELAY, B_AMP, B_FAN, B_BLANK2, B_TAPE, B_PATCH, B_PSU, B_COOL, B_NOTE, B_RF, B_AMP},
     {B_DRAWER, B_PSU, B_AMP, B_CARD, B_PATCH, B_DRIVE, S_OPEN + 50, B_RF, B_BATT, B_BLANK2, B_CARD},
     {B_RELAY, B_BATT, B_COOL, B_CPU, B_AMP, B_BATT, B_TAPE, B_DRAWER, B_FAN, B_BLANK1, B_BUS, B_BLANK2},
     {B_AMP, B_FAN, B_BUS, B_NOTE, B_BLANK2, B_PSU, B_CARD, S_OPEN + 30, B_AMP, B_DRIVE, B_ATT, B_PATCH, B_DRAWER},
     {B_CARD, B_ATT, B_RELAY, B_DRAWER, B_BLANK1, B_BLANK2, B_PSU, B_PATCH, B_COOL, B_BUS, B_AMP, B_NOTE, B_PSU},
     {B_VENT1, B_BATT, B_PATCH, B_AMP, B_DRAWER, B_NOTE, B_BUS, B_BLANK1, B_TAPE, B_FAN, B_CARD, B_COOL, B_AMP}}};
static const char* label(int t, int k) {
    static const char *amp[] = {"MIRROR SERVO 3", "MIRROR SERVO 4", "GIMBAL DRIVE AZ", "GIMBAL DRIVE EL", "RING BEARING AMP", "MIRROR SERVO 1", "BOOM ACTUATOR", "MIRROR SERVO 2", "MIRROR SERVO 5", "MIRROR SERVO 6", "VENT VALVE AMP", "HOIST AMP", "ANTENNA DRIVE", "TILT DRIVE 1", "TILT DRIVE 2", "PUMP DRIVE A", "PUMP DRIVE B", "LATCH DRIVE", "FAN DRIVE 1", "FAN DRIVE 2", "SHUTTER DRIVE", "ARM JOINT 1", "ARM JOINT 2", "ARM JOINT 3", "WINCH DRIVE", "DAMPER DRIVE", "ARM JOINT 4"}, *card[] = {"GUIDANCE CARDS", "THERMAL I/O", "TELEMETRY", "MIRROR LOGIC", "DATA BUS I/O", "VALVE I/O", "ALARM LOGIC", "RING LOGIC", "SENSOR I/O", "PUMP LOGIC", "DOOR LOGIC", "HEATER I/O", "LAMP I/O", "ARM LOGIC", "AUDIO I/O"}, *psu[] = {"28 V SUPPLY 1", "28 V SUPPLY 2", "120 V CONVERTER", "28 V SUPPLY 3", "RING FEED A", "RING FEED B", "28 V SUPPLY 4", "28 V SUPPLY 5", "120 V CONV 2", "28 V SUPPLY 6", "PUMP SUPPLY", "HEATER SUPPLY", "28 V SUPPLY 7", "ARM SUPPLY", "FAN SUPPLY", "28 V SUPPLY 8", "LAMP SUPPLY", "15 V SUPPLY", "RADIO SUPPLY"},
        *patch[] = {"TELEMETRY PATCH", "VIDEO PATCH", "INTERCOM PATCH", "SENSOR PATCH", "AUDIO PATCH", "RING PATCH", "MIRROR PATCH", "CAMERA PATCH", "DATA PATCH", "ALARM PATCH", "TEST PATCH", "DOCK PATCH", "BIO PATCH", "RADIO PATCH", "ARM PATCH", "SPARE PATCH"}, *tape[] = {"TELEMETRY REC 1", "VOICE LOOP REC", "TELEMETRY REC 2", "TAPE STORE", "VIDEO REC 1", "TAPE STORE 2", "VIDEO REC 2", "TAPE STORE 3", "TELEMETRY REC 3", "TAPE STORE 4"}, *drive[] = {"MASS MEMORY A", "MASS MEMORY B", "MASS MEMORY C", "MASS MEMORY D", "MASS MEMORY E", "MASS MEMORY F", "MASS MEMORY G", "MASS MEMORY H", "MASS MEMORY J"}, *att[] = {"ATT REF 1", "RATE GYROS A", "ATT REF 2", "RATE GYROS B", "ATT REF 3", "RATE GYROS C", "ATT REF 4", "RATE GYROS D", "ATT REF 5", "RATE GYROS E"}, *cool[] = {"COOLANT PUMP CTRL", "LOOP B CTRL", "RADIATOR CTRL", "LOOP A CTRL", "HUMIDITY CTRL", "CONDENSER CTRL", "HEATER CTRL", "LOOP C CTRL", "CHILLER CTRL", "BYPASS CTRL", "VALVE CTRL", "DRAIN CTRL", "FAN LOOP CTRL", "MIST CTRL"}, *busn[] = {"BUS CTRL A", "BUS CTRL B", "LOAD SHED CTRL", "BUS TIE CTRL", "BUS CTRL C", "BUS CTRL D", "ESS BUS CTRL", "HEATER BUS", "RING BUS CTRL", "LOAD SHED 2", "FEEDER CTRL", "PUMP BUS", "LAMP BUS", "BUS TIE 2", "RADIO BUS", "ARM BUS"},
        *rf[] = {"S-BAND TX 1", "S-BAND TX 2", "TUG BEACON RX", "VHF CREW LINK", "S-BAND RX 1", "DOCK RADAR", "RING TM TX", "TUG VOICE", "GROUND LINK", "S-BAND RX 2"}, *rel[] = {"POWER DIST 1", "POWER DIST 2", "MIRROR POWER", "POWER DIST 3", "PUMP POWER", "LAMP POWER", "HEATER POWER", "BIO POWER", "ARM POWER"}, *cpu[] = {"FLIGHT COMPUTER 2", "FLIGHT COMPUTER 1"};
    #define PICK(a) a[k % (sizeof(a) / sizeof(*a))]
    switch (t) { case B_AMP: return PICK(amp); case B_CARD: return PICK(card); case B_PSU: return PICK(psu); case B_PATCH: return PICK(patch); case B_TAPE: return PICK(tape); case B_DRIVE: return PICK(drive); case B_ATT: return PICK(att); case B_COOL: return PICK(cool); case B_BUS: return PICK(busn); case B_RF: return PICK(rf); case B_RELAY: return PICK(rel); case B_CPU: return PICK(cpu); } return "";
    #undef PICK
}
static void lockoutTag(const Pen& g, const char* a, const char* b, float turn, int red) {   // card tag on a wire loop, hung over a handle or lever at the origin
    g.mt(M_STEEL).tube(spline({{0, .004f, .002f}, {.006f, .001f, .007f}, {.004f, -.022f, .010f}, {-.003f, -.022f, .011f}, {-.006f, 0, .004f}, {0, .004f, .002f}}, 8), .0006f, 6); Pen t = g.at(T(0, -.022f, .0105f) * Rx(-9) * Rz(turn) * T(0, -.050f, 0)); t.mt(M_PLASTIC_WHITE).plate(chamferRect(.058f, .102f, .010f), .0008f, .0002f, {circle(.0035f, 14, {0, .043f})}); t.mt(red).at(0, .021f, .0009f).face(rrect(.052f, .026f, .001f)); t.mt(M_INK_WHITE).at(0, .021f, .0010f).text(a, .0078f, 0, .21f, 1, .0002f); t.mt(M_INK_BLACK).at(0, -.006f, .0004f).text(b, .0062f, 0, .15f, 1, .0002f); handText(t.at(-.023f, -.021f, .0004f), "by tug 9", .0085f, -1, M_INK_BLUE, 61); t.mt(M_INK_GREY).at(0, -.030f, .0008f).face(rrect(.046f, .0005f, 0)); t.mt(M_INK_GREY).at(0, -.038f, .0008f).face(rrect(.046f, .0005f, 0)); t.mt(M_BRASS).at(0, .043f, 0).ring(.0055f, .0032f, .0016f, .0003f, 18);
}
}
AvionicsRig buildAvionics(Scene& sc, const Xf& root) {
    using namespace avi; AvionicsRig rig; int frame_ = rackFrameMesh(sc), lab = sc.mesh("avi_labels"), fit = sc.mesh("avi_fittings"); std::vector<int> cnt(B_N, 0);
    for (int side = 0; side < 2; side++) for (int b = 0; b < 9; b++) {
        Xf F = faceXf(side ? 1 : -1, BAY[b]); sc.add(frame_, root * F, side * 31.f + b * 3.7f); int u = 0; 
        for (int t : STACK[side][b]) {
            int n = t == S_REC ? 6 : t >= S_OPEN ? (t - S_OPEN) / 10 : boxInfo(t).u; float y = RY0 + (u + n * .5f) * RU; u += n; Xf P = F * T(0, y, 0);
            if (t == S_REC) { addRecorder(sc, rig, root * T(BAY[b], -FACE, y)); continue; } if (t >= S_OPEN) { { std::string nm = "avi_open_slot_" + std::to_string(n); int os = -1; for (size_t i = 0; i < sc.meshes.size(); i++) if (sc.meshes[i].name == nm) os = (int)i; if (os < 0) { os = sc.mesh(nm); Pen q = sc.pen(os, M_STEEL); q.edgeW = .0014f; openSlot(q, n); } sc.add(os, root * P, side * 13.f + b * 2.9f); } Pen g = sc.pen(fit, M_STEEL).at(P); g.edgeW = .0014f; static const int dv[2][9] = {{2, 4, 0, 0, 0, 0, 0, 3, 1}, {0, 5, 0, 0, 3, 0, 1, 0, 0}}; danglers(g, n * RU, dv[side][b]); continue; }
            int k = cnt[t]++; BoxInfo bi = boxInfo(t, k); float out = t == B_CPU ? (side ? .16f : .235f) : (t == B_DRIVE && k == 2 ? .0f : 0.f); if (out > 0) { Pen g = sc.pen(fit, M_STEEL).at(P); g.edgeW = .0014f; slides(g, out); }
            Xf Q = P * T(0, 0, out); static const int nv[2][9] = {{1, 2, 0, 0, 0, 0, 3, 0, 0}, {0, 0, 3, 1, 0, 0, 2, 1, 3}}; int vr = t == B_BLANK2 && side && b == 7 ? 3 : t == B_DRAWER && b == 7 ? side : t == B_BLANK2 || t == B_BLANK1 ? k * 3 + side : t == B_NOTE ? nv[side][b] : t == B_AMP && side == 0 && b == 7 ? (u < 20 ? 2 : 0) : k;   /* one pin-fin amplifier only near the hatch */ sc.add(boxMesh(sc, t, vr), root * Q, 11.f + side * 53.f + b * 7.3f + u * 1.9f); const char* s = label(t, k); if (s[0] && bi.lw > 0) namePlate(sc.pen(lab, 0).at(Q * T(bi.lab)), bi.lw, bi.lh, s, t == B_ATT || t == B_CPU || t == B_TAPE ? 1 : t == B_PSU ? 2 : t == B_PATCH ? 3 : t == B_DRIVE ? 4 : t == B_COOL && (k & 1) ? 5 : 0);
        }
        // rack identification on the header beam
        static const char* fn[2][9] = {{"POWER", "MIRROR CTRL", "COMPUTING", "ATTITUDE", "FLIGHT RECORDER", "DATA", "TELEMETRY", "THERMAL", "GREENHOUSE FEED"}, {"RING POWER", "MIRROR DRIVE", "GUIDANCE", "COMMS", "NAVIGATION", "COMPUTING", "MEMORY", "SENSORS", "SPARE"}};
        Pen l = sc.pen(lab, 0).at(F * T(0, 2.026f, 0)); std::string id = std::string(side ? "B" : "A") + std::to_string(b + 1); l.mt(M_ALU_BRUSHED).at(-.165f, 0, .0008f).plate(rrect(.062f, .036f, .003f), .0016f, .0005f); l.mt(M_INK_BLACK).at(-.165f, 0, .0016f).text(id, .020f, 0, .17f, 1, .0003f); namePlate(l.at(.045f, 0, 0), .330f, .028f, fn[side][b], 0);
    }
    for (int side = 0; side < 2; side++) for (int c = 0; c < 4; c++) { static const int var[2][4] = {{2, 1, 0, 2}, {1, 0, 2, 1}}; Xf F = faceXf(side ? 1 : -1, CHASE[c]); sc.add(chaseMesh(sc, var[side][c]), root * F, side * 17.f + c * 5.1f); }
    // emergency strips: 0..3 upright on the cable ways, 4..9 along the kick plates
    int hs = stripHousingMesh(sc), ls = stripLensMesh(sc); auto strip = [&](const Xf& x) { int i = (int)rig.strips.size(); sc.add(hs, root * x, i * 3.1f, "em_housing_" + std::to_string(i)); rig.strips.push_back(sc.add(ls, root * x, i * 1.3f, "em_strip_" + std::to_string(i))); };
    static const int vs[4][2] = {{1, 0}, {-1, 1}, {1, 2}, {-1, 3}}; static const float vy[4] = {1.73f, 1.335f, 1.73f, 1.73f}; Pen f = sc.pen(fit, M_STEEL); f.edgeW = .0020f; for (int i = 0; i < 4; i++) { Xf F = faceXf(vs[i][0], CHASE[vs[i][1]]); strip(F * T(0, vy[i], -.030f) * Rz(90)); stripBracket(f.at(F * T(0, vy[i], 0))); }   // the one beside the recorder hangs lower, so the whole lamp stands in the picture
    for (float x : {.90f, 2.90f, 4.74f}) for (int s = -1; s <= 1; s += 2) strip(faceXf(s, x) * T(0, .064f, -.0335f));
    for (int c : {0, 3}) strip(xf_cols({0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {CHASE[c], 0, 2.0868f}));   // across the underside of ring frames 1 and 4
    { Xf F = faceXf(-1, CHASE[0]); strip(F * T(0, 1.40f, -.030f) * Rz(90)); stripBracket(f.at(F * T(0, 1.40f, 0))); }   // em_strip_12: the first cable way on the right, whole in the opening view
    // grab rails on the cable ways without an upright strip
    for (auto& v : vs) if (v[1]) { Xf F = faceXf(-v[0], CHASE[v[1]]); for (int s = -1; s <= 1; s += 2) { f.mt(M_DARK_INT).at(F * T(0, 1.16f + s * .23f, .0030f)).plate(rrect(.158f, .098f, .008f), .006f, .0015f); for (int q = -1; q <= 1; q += 2) screwSocket(f.at(F * T(q * .0680f, 1.16f + s * .23f, .006f)), .0062f); } wornRail(sc, f.at(F * T(0, 1.16f, .006f) * Rz(90)), .46f, .050f, .0150f, (uint32_t)(v[1] + 1)); }
    // isolation tags left by the last crew
    Mat tr = sc.mats[M_INK_RED]; tr.color = {.36f, .012f, .010f}; tr.rough = .86f; tr.wear = .02f; tr.grime = .30f; const int red = sc.mat(tr);   // matt print, and clear of the card face: level with it the two flickered to pink
    lockoutTag(f.at(faceXf(-1, .90f) * T(-.130f, RY0 + 2.5f * RU + .030f, .032f)), "ISOLATED", "DO NOT ENERGISE", 4, red); lockoutTag(f.at(faceXf(-1, 3.46f) * T(.2045f, RY0 + 25.f * RU + .040f, .044f)), "ISOLATED", "BOOM DRIVE", -5, red); lockoutTag(f.at(faceXf(1, 2.18f) * T(-.130f, RY0 + 7.5f * RU + .034f, .032f)), "DECOM", "POWER REMOVED", 3, red); lockoutTag(f.at(faceXf(1, 3.46f) * T(-.2045f, RY0 + 19.f * RU + .036f, .044f)), "ISOLATED", "RING FEED A", -6, red);
    sc.add(lab, root, 9.1f, "avi_labels"); sc.add(fit, root, 8.2f, "avi_fittings"); buildStructure(sc, root, {CHASE[0], CHASE[1], CHASE[2], CHASE[3]}, AVIONICS_LEN, true); crispInk(sc, "avi_", .121f); breakEdges(sc, "avi_rack_frame", 9.f); breakEdges(sc, "avi_box_", 26.f); return rig;
}
namespace avi {
static void full(Scene& sc) { buildAvionics(sc, Xf{}); buildHatch(sc, T(AVIONICS_LEN, 0, 0)); }
REGISTER_ASSET("avionics/full", full)
static void lit(Scene& sc, vec3 eye, vec3 at) {   // look test only: red strips and a suit lamp, as the film will light it
    sc.earth.on = 0; for (auto& n : sc.names) if (n.first.rfind("em_strip_", 0) == 0) { Xf x = sc.inst[n.second].xf; sc.inst[n.second].light = sc.rectLight(x.pt({0, 0, .0278f}), x.dir({0, 0, 1}), x.dir({0, 1, 0}), .40f, .026f, v3(10.f, .55f, .25f)); } vec3 d = normalize(at - eye); sc.spotLight(eye + v3(0, 0, .12f), d, .02f, 14, 27, v3(3.2f, 3.3f, 3.4f)); sc.exposure = 1.6f;
}
static void test1(Scene& sc) { full(sc); lit(sc, {.3f, 0, 1.35f}, {3, -.6f, 1.25f}); }
static void test2(Scene& sc) { AvionicsRig r = buildAvionics(sc, Xf{}); buildHatch(sc, T(6, 0, 0)); poseRecorder(sc, r, 1, .22f); lit(sc, {2.9f, .2f, 1.42f}, {2.9f, -.55f, 1.28f}); }
static void test3(Scene& sc) { full(sc); lit(sc, {4.6f, 0, 1.35f}, {6, 0, 1.05f}); sc.rectLight({7.2f, 0, 1.2f}, {-1, 0, 0}, {0, 0, 1}, 2.f, 2.f, v3(14, 10, 5)); }
REGISTER_ASSET("avionics/look_entry", test1)
REGISTER_ASSET("avionics/look_recorder", test2)
REGISTER_ASSET("avionics/look_hatch", test3)
}
__attribute__((weak)) void buildGreenhouse(Scene&, const Xf&) {}   // stand-alone avionics builds have no greenhouse
namespace avi {   // diagnostics: a sealed-box light test (any light inside is a leak)
static float g_pull = 0, g_un = 0;
static void lookThrough(Scene& sc) {   // hatch ajar with whatever greenhouse the build contains behind it
    buildAvionics(sc, Xf{}); HatchRig h = buildHatch(sc, T(AVIONICS_LEN, 0, 0)); buildGreenhouse(sc, T(AVIONICS_LEN + .24f, 0, 0)); poseHatch(sc, h, g_un > 0 ? 180.f : 0.f, g_pull); sc.earth.on = 0; for (auto& n : sc.names) if (n.first.rfind("grow_", 0) == 0) { vec3 lo, hi; sc.meshes[sc.inst[n.second].mesh].bounds(lo, hi); Xf x = sc.inst[n.second].xf; if (sc.inst[n.second].emit > .02f) sc.inst[n.second].light = sc.rectLight(x.pt({(lo.x + hi.x) * .5f, (lo.y + hi.y) * .5f, lo.z - .002f}), x.dir({0, 0, -1}), x.dir({0, 1, 0}), hi.x - lo.x, hi.y - lo.y, v3(24, 16, 9) * sc.inst[n.second].emit); } sc.spotLight({5.2f, .1f, 1.5f}, {1, -.05f, -.1f}, .02f, 14, 30, v3(1.9f, 1.84f, 1.7f)); sc.exposure = .9f; }
static void lookShut(Scene& sc) { g_un = g_pull = 0; lookThrough(sc); }
static void lookAjar(Scene& sc) { g_un = 1; g_pull = .55f; lookThrough(sc); g_un = g_pull = 0; }
REGISTER_ASSET("avionics/zz_window_shut", lookShut)
REGISTER_ASSET("avionics/zz_window_ajar", lookAjar)
static bool g_plugs = true;
static void leakTest(Scene& sc) { full(sc); sc.earth.on = 2; sc.earth.sunL = v3(60.f); int m = sc.mesh("plug"); if (g_plugs) sc.pen(m, M_DARK_INT).at(-.03f, 0, 1.05f).box(.05f, 2.6f, 2.6f, .001f); sc.pen(m, M_DARK_INT).at(6.22f, 0, 1.05f).box(.05f, 3.6f, 3.6f, .001f); for (int s = -1; s <= 1; s += 2) { sc.pen(m, M_DARK_INT).at(6.12f, s * 1.5f, 1.05f).box(.22f, .59f, 3.6f, .001f); sc.pen(m, M_DARK_INT).at(6.12f, 0, 1.05f + s * 1.55f).box(.22f, 3.6f, .55f, .001f); } sc.add(m, Xf{}); for (const char* n : {"rec_led_slot", "hatch_window_glow", "hatch_window_lamps", "hatch_window_veil", "hatch_sill_glow"}) if (sc.find(n) >= 0) sc[n].hidden = true; for (int i = 0; i < 13; i++) { int k = sc.find("em_strip_" + std::to_string(i)); if (k >= 0) sc.inst[k].emit = 0; k = sc.find("rec_led_" + std::to_string(i)); if (k >= 0) sc.inst[k].emit = 0; } sc.rectLight({3, 4, 3}, {0, -1, -.4f}, {0, 0, 1}, 6, 3, v3(200)); sc.rectLight({3, -4, 3}, {0, 1, -.4f}, {0, 0, 1}, 6, 3, v3(200)); sc.rectLight({3, 0, -3}, {0, 0, 1}, {0, 1, 0}, 6, 3, v3(200)); sc.exposure = 4; }
void slotLight(Scene& sc); static void worklight(Scene& sc) { AvionicsRig ar = buildAvionics(sc, Xf{}); buildHatch(sc, T(AVIONICS_LEN, 0, 0)); poseRecorder(sc, ar, g_un, g_pull); if (g_pull > 0) slotLight(sc); for (auto& n : sc.names) if (n.first.rfind("em_strip_", 0) == 0) sc.inst[n.second].emit = .02f; sc.earth.on = 0; for (float x : {.8f, 2.4f, 4.f, 5.5f}) { sc.rectLight({x, .15f, 1.98f}, {.1f, -.2f, -1}, {1, 0, 0}, .5f, .3f, v3(5.f, 4.9f, 4.6f)); sc.sphereLight({x, .30f, 1.2f}, .06f, v3(14.f)); } sc.exposure = 2.0f; }
static void sillGlow(Scene& sc) { full(sc); sc.earth.on = 0; sc.rectLight({7.0f, 0, 2.2f}, {-1, 0, -.9f}, {0, 0, 1}, 2.2f, 1.2f, v3(26, 17, 8)); int m = sc.mesh("gh"); Pen g = sc.pen(m, M_CREAM_INT); g.at(8.2f, 0, 1.2f).box(.05f, 4, 4, .002f); g.at(7.2f, 0, .05f).box(2.f, 4, .05f, .002f); sc.add(m, Xf{}); sc.exposure = 1.5f; }
static void work2(Scene& sc) { g_un = 1; g_pull = .43f; worklight(sc); g_un = g_pull = 0; }
static void work3(Scene& sc) { g_un = 1; g_pull = .20f; worklight(sc); g_un = g_pull = 0; }
REGISTER_ASSET("avionics/look_worklight", worklight)
REGISTER_ASSET("avionics/look_worklight_pulled", work2)
REGISTER_ASSET("avionics/look_worklight_half", work3)
REGISTER_ASSET("avionics/look_sill_glow", sillGlow)
static void leakControl(Scene& sc) { g_plugs = false; leakTest(sc); g_plugs = true; }   // entry left open on purpose: this one must show light
REGISTER_ASSET("avionics/zz_leak", leakTest)
REGISTER_ASSET("avionics/zz_leak_control", leakControl)
}