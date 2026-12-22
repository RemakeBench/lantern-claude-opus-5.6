// UNIT 4: the horticulture service robot. Track drive, casing, chassis and the rig (buildRobot / poseRobot).
// The head, arm and gripper live in robot_arm.cpp.
//
// Robot frame: +X forward, +Y left, +Z up, origin on the floor under the body. All pose angles are DEGREES.
//   headYaw   + = looks to its left. Useful range -110..110.     headPitch + = looks up. -12..27 clears tank and arm at any yaw in the BOT_* poses; 34 also clears except BOT_PAUSE_L near yaw +22.
//   track     metres rolled forward (links, sprockets and wheels follow it exactly).
//   eye       lamp brightness; the two glare hoods follow it like eyelids: 1 = open, .5 = drowsy, 0 = shut, up to 1.3 = wide.
//             A quick 1 -> 0 -> 1 over ~6 frames is a blink.
//   grip      0 = open, 1 = closed.
//   arm[0]    shoulder yaw, + = to its left. 0 = the arm lies back along the deck.
//   arm[1]    shoulder pitch 0 = upper arm lies flat pointing backwards, 90 = upright, 180 = flat pointing "out" (out = +X turned by arm[0])
//   arm[2]    elbow 0 = folded beside the upper arm, 180 = straight, negative = folded past it (stowing). A stop holds it at 12 while arm[1] < 40
//   All five zero (a default RobotPose) means BOT_REST.
//   arm[3]    wrist pitch 0 = hand cocked back over the forearm, 124 = straight, more = nods down
//             hand elevation above the horizon = 124 - arm[1] + arm[2] - arm[3]
//   arm[4]    wrist roll
// Reference poses are the BOT_* arrays below (plain globals: the film may declare them `extern const float BOT_MIST_L[5];`).
#include <algorithm>
#include <array>
#include <map>
#include <unordered_map>
#include "modules.h"

namespace bot {
// ---------------------------------------------------------------- dimensions shared with robot_arm.cpp
static const float FOLD = 12.f;                          // elbow fold stop: the forearm rides over the shoulder housing
extern const float NX, ZP, AX, AY, ZS, L1, L2, WX, YF, W0;     // neck x, pitch axis above deck, turret x/y, shoulder axis above deck, links, roll joint
extern const vec3 NOZZLE;                               // in the hand frame, sprays along the hand's +X
extern const vec3 EYE;                                  // left eye centre in the head frame
struct Mats { int track, white, white2, yellow, hdpe, soilInk, tideInk, greenInk, eye, eyeRing, waterWin, dark, liner, whiteLow, yellowLow, whiteS, yellowS, silicone, pad, mud, worn, dust[3], oil, inkB, inkW, eyeBead, enW, enWL, enY, enW2, chip, bare, aluD, bowl, padS, pin, hose, frame, lens, castW, castY; };
Mats mats(Scene& sc);
using Map = std::function<vec3(vec3)>;
void wrapTo(const Pen& g, Mesh m, const Map& f, float tol = .00005f, float maxLen = .05f);
void enamel(Mesh& m, const Mats& M, const std::function<float(vec3, vec3)>& field, const std::function<float(vec3)>& knocks, float maxLen = .007f);
void chip(const Pen& g, const Mats& M, vec2 c, float r, float deg, float stretch, uint32_t seed, vec4 box);
// robot_arm.cpp
int neckMesh(Scene&, const Mats&); int headMesh(Scene&, const Mats&); int lidMesh(Scene&, const Mats&, int side); int eyeMesh(Scene&, const Mats&);
int turretMesh(Scene&, const Mats&); int upperMesh(Scene&, const Mats&); int foreMesh(Scene&, const Mats&); int wristMesh(Scene&, const Mats&); int handMesh(Scene&, const Mats&); int fingerMesh(Scene&, const Mats&);
struct ArmFrames { Xf neck, head, turret, upper, fore, wrist, hand; };
void dress(Mesh& m, const ArmFrames& f, int hoseMat);               // regenerates the flexible hose and cable loops, robot space
// robot.cpp
int bodyMesh(Scene&, const Mats&); int tankMesh(Scene&, const Mats&); int chassisMesh(Scene&, const Mats&); int trackFrameMesh(Scene&, const Mats&, int side);
int linkMesh(Scene&, const Mats&, int variant); int sprocketMesh(Scene&, const Mats&); int idlerMesh(Scene&, const Mats&); int roadWheelMesh(Scene&, int alu); int rollerMesh(Scene&); int statusMesh(Scene&);
extern const float DECK;

// ================================================================ materials
static int crumbMat = M_SOIL;                        // the robot's own dried-soil material, set by mats()
Mats mats(Scene& sc) {
    Mats M;
    { Mat m = sc.mats[M_BOT_WHITE]; m.wear = .48f; m.noise = 1.35f; m.grime = .82f; m.streak = .32f; m.rough = .54f; m.flags |= MF_MASKDIRT; M.white = sc.mat(m); m = sc.mats[M_BOT_YELLOW]; m.wear = .52f; m.noise = 1.35f; m.flags |= MF_MASKDIRT; M.yellow = sc.mat(m); }
    { Mat m = sc.mats[M_RUBBER_BLACK]; m.color = {.026f, .024f, .022f}; m.grime = 1.5f; m.rough = .68f; m.wear = .9f; m.bump = .00005f; M.track = sc.mat(m); }
    { Mat m = sc.mats[M_BOT_WHITE]; m.color = {.60f, .635f, .62f}; m.wear = .22f; m.grime = .4f; m.scratch = .35f; m.flags |= MF_MASKDIRT; M.white2 = sc.mat(m); }      // the replaced cover: newer, cooler white
    { Mat m = sc.mats[M_PLASTIC_WHITE]; m.color = {.70f, .73f, .68f}; m.trans = .28f; m.rough = .46f; m.grime = .45f; M.hdpe = sc.mat(m); }
    { Mat m = sc.mats[M_INK_GREY]; m.color = {.150f, .110f, .070f}; m.wear = .20f; m.rough = .9f; M.soilInk = sc.mat(m); m.color = {.50f, .47f, .40f}; m.wear = .80f; m.rough = .7f; M.tideInk = sc.mat(m); m.color = {.10f, .30f, .07f}; m.wear = .22f; m.rough = .4f; M.greenInk = sc.mat(m); }
    { Mat m = sc.mats[M_LAMP_WARM]; m.emit = {8.2f, 6.9f, 4.9f}; m.color = {.75f, .70f, .52f}; M.eye = sc.mat(m); m.emit = {4.4f, 3.7f, 2.6f}; m.color = {.62f, .60f, .54f}; M.eyeRing = sc.mat(m); }
    { Mat m = sc.mats[M_PLASTIC_BLACK]; m.color = {.10f, .30f, .34f}; m.rough = .10f; m.coat = .5f; m.grime = .1f; m.scratch = 0; m.trans = .3f; M.waterWin = sc.mat(m); }
    // paint that works close to the ground or gets handled: more grime, runs, finer chips on small parts
    { Mat m = sc.mats[M.white]; m.grime = .88f; m.streak = .46f; m.wear = .54f; M.whiteLow = sc.mat(m); m.noise = 3.f; m.wear = .34f; m.streak = .2f; M.whiteS = sc.mat(m); m = sc.mats[M.yellow]; m.grime = .88f; m.streak = .34f; m.wear = .60f; M.yellowLow = sc.mat(m); m.noise = 3.2f; m.wear = .36f; m.streak = .2f; M.yellowS = sc.mat(m); }
    { Mat m = sc.mats[M_PLASTIC_WHITE]; m.color = {.530f, .515f, .455f}; m.trans = .92f; m.rough = .24f; m.coat = .30f; m.grime = .62f; m.scratch = .12f; m.noise = 1.5f; m.wear = .20f; m.bump = 0; m.tint = 0; M.silicone = sc.mat(m); m.color = {.115f, .150f, .165f}; m.trans = .08f; m.rough = .50f; m.grime = .45f; m.coat = 0; m.wear = .5f; M.pad = sc.mat(m); }
    { Mat m = sc.mats[M_SOIL]; m.color = {.098f, .073f, .050f}; m.rough = .96f; m.bump = .0007f; m.bumpScale = 420.f; m.grime = .3f; m.tint = .25f; M.mud = sc.mat(m); crumbMat = M.mud; }
    { Mat m = sc.mats[M_STEEL]; m.color = {.30f, .27f, .235f}; m.rough = .50f; m.grime = 1.5f; m.scratch = .5f; M.pin = sc.mat(m); }
    { Mat m = sc.mats[M_INK_GREY]; m.color = {.112f, .106f, .096f}; m.wear = 1.02f; m.noise = 3.2f; m.rough = .55f; M.worn = sc.mat(m); m.color = {.045f, .033f, .022f}; m.wear = 1.30f; m.noise = 6.f; m.rough = .36f; M.oil = sc.mat(m);
      m.color = {.27f, .205f, .140f}; m.rough = .95f; m.noise = 13.f; const float w[3] = {1.50f, 1.72f, 1.98f}; for (int i = 0; i < 3; i++) { m.wear = w[2 - i]; m.color = m.color * (i ? .92f : 1.f); M.dust[i] = sc.mat(m); } }                       // a fine speckle, not a film: dust[0] leaves ~5 % of the surface covered, dust[2] ~40 %
    { Mat m = sc.mats[M_INK_BLACK]; m.wear = .10f; M.inkB = sc.mat(m); }
    { Mat m = sc.mats[M_LAMP_WARM]; m.emit = {.62f, .50f, .34f}; m.color = {.60f, .58f, .52f}; sc.mats[M.eyeRing] = m; m.emit = {3.0f, 2.5f, 1.75f}; M.eyeBead = sc.mat(m); }
    { Mat m = sc.mats[M_INK_GREY]; m.color = {.215f, .200f, .180f}; m.wear = 0; m.grime = .5f; m.rough = .7f; M.chip = sc.mat(m); m.color = {.46f, .455f, .44f}; m.metallic = .85f; m.rough = .38f; m.grime = .4f; M.bare = sc.mat(m); }
    { Mat m = sc.mats[M_INK_WHITE]; m.wear = .05f; M.inkW = sc.mat(m); }
    { Mat m = sc.mats[M_ALU]; m.color = {.62f, .61f, .58f}; m.grime = 1.25f; m.rough = .44f; M.aluD = sc.mat(m); m = sc.mats[M_CHROME]; m.color = {.74f, .72f, .68f}; m.rough = .10f; M.bowl = sc.mat(m); }
    { Mat m; m.kind = MK_FABRIC; m.color = {.135f, .168f, .160f}; m.rough = .52f; m.sheen = 0; m.grime = 1.5f; m.noise = 3.f; M.padS = sc.mat(m); }
    { Mat m = sc.mats[M_CABLE_BLUE]; m.color = {.055f, .088f, .165f}; m.rough = .56f; m.grime = .95f; M.hose = sc.mat(m); m = sc.mats[M_DARK_INT]; m.color = {.120f, .113f, .100f}; m.rough = .72f; m.grime = .55f; M.frame = sc.mat(m); }
    { Mat m = sc.mats[M_GLASS]; m.grime = .26f; m.scratch = .55f; M.lens = sc.mat(m); }                                              // lamp glass wiped by a sleeve for fifteen years
    { Mat m = sc.mats[M.whiteLow]; m.bump = .00013f; m.bumpScale = 430.f; m.rough = .52f; m.wear = .52f; M.castW = sc.mat(m); m = sc.mats[M.yellowLow]; m.bump = .00013f; m.bumpScale = 430.f; m.rough = .52f; m.wear = .56f; M.castY = sc.mat(m); }   // sand-cast skin under the paint of the arm
    M.dark = M_DARK_INT; M.liner = M_GASKET; return M;
}

// ================================================================ bending flat parts onto a curved surface
// `m` is drawn in flat (s, t, height) space; edges are split only where the map bends them, identically on both sides of every edge (no cracks).
void wrapTo(const Pen& g, Mesh m, const Map& f, float tol, float maxLen) {
    std::vector<vec3> W(m.P.size()); for (size_t i = 0; i < m.P.size(); i++) W[i] = f(m.P[i]);
    for (int pass = 0; pass < 9; pass++) {
        std::unordered_map<uint64_t, int> mids; mids.reserve(m.I.size()); std::vector<uint32_t> I; std::vector<uint16_t> M; I.reserve(m.I.size() * 2); M.reserve(m.M.size() * 2); bool any = false;
        auto mid = [&](uint32_t a, uint32_t b) {
            if (a > b) std::swap(a, b); uint64_t k = (uint64_t)a << 32 | b; auto it = mids.find(k); if (it != mids.end()) return it->second;
            vec3 pm = (m.P[a] + m.P[b]) * .5f, w = f(pm); int r = -1;
            if (length(w - (W[a] + W[b]) * .5f) > tol || length(W[a] - W[b]) > maxLen) { r = (int)m.vert(pm, normalize(m.N[a] + m.N[b]), (m.UV[a] + m.UV[b]) * .5f, (m.A[a] + m.A[b]) * .5f); W.push_back(w); any = true; }
            mids[k] = r; return r; };
        auto put = [&](uint32_t a, uint32_t b, uint32_t c, uint16_t mt) { I.push_back(a); I.push_back(b); I.push_back(c); M.push_back(mt); };
        for (size_t t = 0; t < m.M.size(); t++) {
            uint32_t v[3] = {m.I[3 * t], m.I[3 * t + 1], m.I[3 * t + 2]}; int e[3] = {mid(v[0], v[1]), mid(v[1], v[2]), mid(v[2], v[0])}; int n = (e[0] >= 0) + (e[1] >= 0) + (e[2] >= 0); uint16_t mt = m.M[t];
            if (!n) { put(v[0], v[1], v[2], mt); continue; }
            if (n == 3) { put(v[0], e[0], e[2], mt); put(e[0], v[1], e[1], mt); put(e[2], e[1], v[2], mt); put(e[0], e[1], e[2], mt); continue; }
            int r = 0; if (n == 1) while (e[r] < 0) r++; else while (e[(r + 2) % 3] >= 0) r++;
            uint32_t a = v[r], b = v[(r + 1) % 3], c = v[(r + 2) % 3]; uint32_t ab = e[r];
            if (n == 1) { put(a, ab, c, mt); put(ab, b, c, mt); } else { uint32_t bc = e[(r + 1) % 3]; put(ab, b, bc, mt); put(a, ab, bc, mt); put(a, bc, c, mt); }
        }
        m.I.swap(I); m.M.swap(M); if (!any) break;
    }
    const float h = .0004f;
    for (size_t i = 0; i < m.P.size(); i++) {
        vec3 p = m.P[i], a = f(p + v3(h, 0, 0)) - f(p - v3(h, 0, 0)), b = f(p + v3(0, h, 0)) - f(p - v3(0, h, 0)), c = f(p + v3(0, 0, h)) - f(p - v3(0, 0, h)), n = m.N[i];
        m.N[i] = normalize(cross(b, c) * n.x + cross(c, a) * n.y + cross(a, b) * n.z);
    }
    for (size_t i = 0; i < m.P.size(); i++) m.P[i] = W[i];
    g.mesh(m);
}

// ================================================================ casing surface
// A rounded-rectangle loop in plan with a leaning wall and a rolled shoulder. s runs around the loop (front centre = 0, towards +Y), t runs up the wall.
static const float HL = .285f, HW = .150f, RC = .062f, Z0 = .176f, LEAN = .013f, WALLH = .0985f, RAKE = .034f, RAKEB = .012f, RS = .028f;
static const float SA = HW - RC, SC = RC * PI * .5f, SB = 2 * (HL - RC), PER = 4 * SA + 4 * SC + 2 * SB;   // straight half-front, corner, side, perimeter
static const float T1 = sqrtf(WALLH * WALLH + LEAN * LEAN), CA = WALLH / T1, SNA = LEAN / T1;
static const float ARC = acosf(SNA) * RS, TEND = T1 + ARC, INTOP = LEAN + RS * CA;
extern const float DECK = Z0 + WALLH - RS * SNA + RS;
static const float S_LEFT = SA + SC + SB * .5f, S_REAR = PER * .5f, S_RIGHT = -S_LEFT;
static void plan(float s, float in, vec2& p) {
    s = s - floorf(s / PER) * PER; float r = RC - in;
    auto corner = [&](float cx, float cy, float a) { p = v2(cx + r * cosf(a), cy + r * sinf(a)); };
    if (s < SA) { p = {HL - in, s}; return; } s -= SA;
    if (s < SC) { corner(HL - RC, HW - RC, s / RC); return; } s -= SC;
    if (s < SB) { p = {HL - RC - s, HW - in}; return; } s -= SB;
    if (s < SC) { corner(-HL + RC, HW - RC, PI * .5f + s / RC); return; } s -= SC;
    if (s < 2 * SA) { p = {-HL + in, HW - RC - s}; return; } s -= 2 * SA;
    if (s < SC) { corner(-HL + RC, -HW + RC, PI + s / RC); return; } s -= SC;
    if (s < SB) { p = {-HL + RC + s, -HW + in}; return; } s -= SB;
    if (s < SC) { corner(HL - RC, -HW + RC, PI * 1.5f + s / RC); return; } s -= SC;
    p = {HL - in, -SA + s};
}
static vec3 rake(vec3 p) { float k = saturate((p.z - Z0) / (DECK - Z0)); k = k * (.55f + .45f * k); p.x -= RAKE * k * smoothstep(.06f, .285f, p.x) - RAKEB * k * smoothstep(-.10f, -.285f, p.x); return p; }   // the nose leans back, the tail slightly forward
static vec3 side(vec3 q) {
    float t = q.y, in, z, no, nz;
    if (t <= T1) { float k = t / T1; in = LEAN * k; z = Z0 + WALLH * k; no = CA; nz = SNA; }
    else if (t < TEND) { float a = atan2f(SNA, CA) + (t - T1) / RS; no = cosf(a); nz = sinf(a); in = LEAN + RS * CA - RS * no; z = Z0 + WALLH - RS * SNA + RS * nz; }
    else { no = 0; nz = 1; in = INTOP + (t - TEND); z = DECK; }
    in -= q.z * no; z += q.z * nz; vec2 p; plan(q.x, in, p); return rake({p.x, p.y, z});
}
static Xf sideF(float s, float t, float h = 0) {   // rigid frame on the casing: X along s, Y up the wall, Z outward
    vec3 p = side({s, t, h}), a = normalize(side({s + .0005f, t, h}) - side({s - .0005f, t, h})), b = normalize(side({s, t + .0005f, h}) - side({s, t - .0005f, h})); return xf_cols(a, normalize(cross(cross(a, b), a)), normalize(cross(a, b)), p);
}
static void skin(const Pen& g, const Poly& o, const std::vector<Poly>& holes = {}, float th = .0032f, float bev = .0010f, float h = 0) { Mesh t; Pen p{&t, {}, g.mat}; if (!holes.empty()) p.edgeW = .0016f; p.at(0, 0, h - th * .5f).plate(o, th, bev, holes); wrapTo(g, t, side); }
template <class F> static void onSide(const Pen& g, F draw) { Mesh t; Pen p{&t, {}, g.mat}; draw(p); wrapTo(g, t, side); }
static Poly rectAt(float s0, float s1, float t0, float t1, float r) { return movePoly(rrect(s1 - s0, t1 - t0, r, 6), {(s0 + s1) * .5f, (t0 + t1) * .5f}); }
static Poly loopPoly(float in, int seg = 14) { Poly o; float L[4] = {SA, SB, 2 * SA, SB}; float s = SA; (void)L; for (int c = 0; c < 4; c++) { for (int i = 0; i <= seg; i++) { vec2 p; plan(s + SC * i / seg, in, p); o.push_back(p); } s += SC + (c & 1 ? 2 * SA : SB); } return o; }
static Poly blob(float r, uint32_t seed, float rough = .35f, int n = 40) { Poly o; for (int i = 0; i < n; i++) { float a = TAU * i / n; float k = 1 + rough * (gnoise(v3(cosf(a) * 1.3f, sinf(a) * 1.3f, seed * 3.7f)) + .5f * gnoise(v3(cosf(a) * 3.1f, sinf(a) * 3.1f, seed * 1.9f))); o.push_back(v2(cosf(a), sinf(a)) * (r * k)); } return o; }
// Spatter thrown from c along `deg`: fine drops, stretched along the throw, thinning with distance. Every call has its own count, spread and sizes.
void spray(const Pen& g, vec2 c, float deg, float len, float spreadDeg, int n, float dmax, uint32_t seed, int mat) {
    Rng R(seed * 77 + 5); for (int i = 0; i < n; i++) { float u = powf(R.f(), 1.5f), a = (deg + spreadDeg * (R.f() + R.f() - 1.f) * (1.15f - .4f * u)) * DEG, d = len * u, q = dmax * lerp(1.f, .45f, u) * (.10f + .90f * powf(R.f(), 4.f)); if (q < .00016f) q = .00016f; float el = 1.f + 2.4f * u * R.f(); vec2 p = c + v2(cosf(a), sinf(a)) * d; g.mt(mat).at(T(p.x, p.y, i * .000003f) * Rz(a / DEG) * S(el, 1, 1)).face(blob(q, seed * 131 + i, .28f, q > .0008f ? 14 : 8)); } }
// Tells the shared paint shader where wear belongs: scales the edge attribute A.x by knocks(p) (anything above 1.1 is added, which spreads damage from an edge onto the face) and stores a dirt amount in A.y (0..1). Faces are refined so A.y can fade.
void enamel(Mesh& m, const Mats& M, const std::function<float(vec3, vec3)>& field, const std::function<float(vec3)>& knocks, float maxLen) {
    Mesh pick, out; out.name = m.name; std::vector<uint32_t> mp(m.P.size(), ~0u), mk(m.P.size(), ~0u); auto painted = [&](int id) { return id == M.white || id == M.whiteLow || id == M.yellow || id == M.yellowLow || id == M.white2 || id == M.castW || id == M.castY; };
    for (size_t t = 0; t < m.M.size(); t++) { bool take = painted(m.M[t]); Mesh& d = take ? pick : out; auto& mm = take ? mp : mk; uint32_t w[3]; for (int k = 0; k < 3; k++) { uint32_t v = m.I[3 * t + k]; if (mm[v] == ~0u) mm[v] = d.vert(m.P[v], m.N[v], m.UV[v], m.A[v]); w[k] = mm[v]; } d.tri(w[0], w[1], w[2], m.M[t]); }
    size_t v0 = out.P.size(); Pen g{&out, {}, 0}; wrapTo(g, pick, [](vec3 q) { return q; }, 1.f, maxLen); for (size_t i = v0; i < out.P.size(); i++) { float k = knocks(out.P[i]); out.A[i] = {clampf(out.A[i].x * fminf2(k, 1.1f) + fmaxf2(0.f, k - 1.1f), 0.f, 1.f), clampf(field(out.P[i], out.N[i]), 0.f, 1.f)}; } m = std::move(out);
}
// One knock in the paint: grey primer with bare metal showing in the middle and a couple of flakes beside it. Flat (x, y) space; keep() clips to the panel.
void chip(const Pen& g, const Mats& M, vec2 c, float r, float deg, float stretch, uint32_t seed, vec4 box) {
    Rng R(seed * 17 + 3); auto clip = [&](Poly o) { for (auto& q : o) { q.x = clampf(q.x, box.x, box.z); q.y = clampf(q.y, box.y, box.w); } Poly u; for (auto q : o) if (u.empty() || length(u.back() - q) > 1e-6f) u.push_back(q); return u; };
    auto shape = [&](float k, float jag, uint32_t sd) { Poly o; for (int i = 0; i < 22; i++) { float a = TAU * i / 22, w = 1 + jag * (gnoise(v3(cosf(a) * 1.9f, sinf(a) * 1.9f, sd * 2.3f)) + .7f * gnoise(v3(cosf(a) * 5, sinf(a) * 5, sd * 1.1f))); o.push_back({r * k * w * cosf(a) * stretch, r * k * w * sinf(a)}); } return movePoly(o, c, deg); };
    auto put = [&](const Poly& o, int mat, float h) { Poly q = clip(o); if (q.size() > 4) g.mt(mat).at(0, 0, h).face(q); };
    put(shape(1.f, .42f, seed), M.chip, .00012f); if (r > .0011f) put(shape(.66f, .40f, seed + 9), M.bare, .00018f); for (int i = 0; i < 2 + (int)(r * 900); i++) { float a = R.r(0, TAU), d = r * R.r(1.5f, 3.2f), q = r * R.r(.08f, .22f); Poly o = circle(q, 8, c + v2(cosf(a) * stretch, sinf(a)) * d); put(o, M.chip, .00012f); } }
// Chips gather where things get knocked: scales the edge-wear attribute of a finished mesh by position
static void knock(Mesh& m, size_t from, const std::function<float(vec3)>& k) { for (size_t i = from; i < m.P.size(); i++) if (m.A[i].x > 0) m.A[i].x *= clampf(k(m.P[i]), 0.f, 1.15f); }
static float clump(vec3 p, float f, float bias) { return smoothstep(-.12f, .42f, gnoise(p * f) + .5f * gnoise(p * (f * 2.9f)) + bias); }
// Dried mud packed on a surface: a height field that sinks below z = 0 where there is none
static void mudPatch(const Pen& g, float w, float h, float height, float cover, uint32_t seed, int mat, int nx = 40, int ny = 24) {
    g.mt(mat).patch(nx, ny, [=](float u, float v) { float x = (u - .5f) * w, y = (v - .5f) * h, e = fminf2(fminf2(u, 1 - u), fminf2(v, 1 - v)) * 6; float z = gnoise(v3(x * 60, y * 60, seed * 3.3f)) + .5f * gnoise(v3(x * 170, y * 170, seed * 1.1f)) + .25f * gnoise(v3(x * 480, y * 480, seed * 2.1f)) + cover * 2 - 1; return v3(x, y, height * clampf(z, -.6f, 1.f) * 1.f - (e < 1 ? (1 - e) * height * 1.4f : 0)); }, {w, h}); }
static float soft(vec3 p, float f, float s) { return .5f + .5f * clampf(1.5f * gnoise(p * f + v3(s, s * 1.7f, -s)), -1.f, 1.f); }
static void crumbs(const Pen& g, const Xf& at, float w, float h, int n, float r, uint32_t seed) {   // dried soil on a surface
    Rng R(seed); Pen k = g.mt(g.mat == M_SOIL ? M_SOIL : crumbMat); for (int i = 0; i < n; i++) { float q = r * (.35f + R.f() * R.f()); Pen c = k.at(at * T(R.r(-w, w) * .5f, R.r(-h, h) * .5f, q * .25f) * Rz(R.r(0, 360))); uint32_t s = R.u() & 1023; c.patch(q > .0016f ? 9 : 7, q > .0016f ? 6 : 4, [=](float u, float v) { float a = u * TAU, b = (v - .5f) * PI; vec3 d = {cosf(b) * cosf(a), cosf(b) * sinf(a), sinf(b)}; return d * v3(q, q * .8f, q * .55f) * (1 + .35f * gnoise(d * 1.6f + v3((float)s))); }, {1, 1}, true); }
}
static Pen thin(Pen g, float w = .0005f) { g.edgeW = w; return g; }   // narrow frames: plate()'s default 4 mm wear band would cross itself
static Pen fwd(const Pen& g, float x, float y, float z) { return g.at(frame({x, y, z}, {1, 0, 0})); }      // local z = robot +X, local x = +Y, local y = up
static Pen back(const Pen& g, float x, float y, float z) { return g.at(frame({x, y, z}, {-1, 0, 0})); }
static Pen lat(const Pen& g, float x, float y, float z, int side) { return g.at(frame({x, y, z}, {0, (float)side, 0})); }
static Poly leafShape(float L) { Poly p; int n = 16; for (int i = 0; i <= n; i++) { float u = (float)i / n; p.push_back({L * (u - .5f), -L * .27f * sinf(PI * powf(u, .8f)) * (1 + .12f * sinf(u * 26))}); } for (int i = n - 1; i > 0; i--) { float u = (float)i / n; p.push_back({L * (u - .5f), L * .27f * sinf(PI * powf(u, .8f)) * (1 + .12f * sinf(u * 26 + 1))}); } return p; }

// ================================================================ casing: lid, side panels, nose, rear
int bodyMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_body"); Pen g = sc.pen(id, M.white); const float TP = .0800f, G = .0013f;   // panel top edge, half seam gap
    // dark inner liner behind every seam
    const float hs = .372f, hw = .112f, h0 = T1 - .0130f, h1 = T1 + .0085f, SPL = .245f; auto pocket = [&](int q, float grow) { return rectAt((q ? -hs : hs) - hw * .5f - grow, (q ? -hs : hs) + hw * .5f + grow, h0 - grow, h1 + grow, .0085f + grow); };   // grab recess outline, left / right
    { Mesh t; Pen p{&t, {}, M.liner}; uint32_t b[2]; const int ns = 60; for (int k = 0; k < 2; k++) { b[k] = (uint32_t)t.P.size(); for (int i = 0; i <= ns; i++) t.vert({PER * i / ns, k ? TP + .0040f : 0.f, -.0046f}, {0, 0, 1}, {PER * i / ns, 0}); } for (int i = 0; i < ns; i++) t.quad(b[0] + i, b[0] + i + 1, b[1] + i + 1, b[1] + i, M.liner); wrapTo(g, t, side); }
    for (int k = 0; k < 4; k++) { float a = k * PER * .25f, b = a + PER * .25f; std::vector<Poly> hl; if (k == 0 || k == 3) {} Mesh t; Pen p{&t, {}, M.liner}; for (int q = 0; q < 2; q++) { float cs = q ? PER - hs : hs; if (cs > a && cs < b) hl.push_back(movePoly(rrect(hw + .0036f, h1 - h0 + .0036f, .0100f, 6), {cs, (h0 + h1) * .5f})); } p.at(0, 0, -.0046f).face({{a, TP + .0040f}, {b, TP + .0040f}, {b, TEND + .0075f}, {a, TEND + .0075f}}, hl); wrapTo(g, t, side); }
    g.mt(M.liner).at(0, 0, Z0 + .0005f).plate(loopPoly(.005f), .003f, 0);
    // lid frame: a front and a rear moulding with the rolled shoulder, butted at a joint on each side, with a grab recess in each flank
    { const float t0 = TP + 2 * G, t1 = TEND + .0050f; skin(g, rectAt(-SPL + G, SPL - G, t0, t1, .0012f)); skin(g, rectAt(SPL + G, PER - SPL - G, t0, t1, .0012f), {rectAt(hs - hw * .5f, hs + hw * .5f, h0, h1, .0085f), rectAt(PER - hs - hw * .5f, PER - hs + hw * .5f, h0, h1, .0085f)});
      for (int q = 0; q < 2; q++) { Mesh t; Pen p{&t, {}, M_PLASTIC_BLACK}; p.edgeW = .0004f; p.at(0, 0, -.0076f).plate(pocket(q, .0014f), .0120f, .0006f, {pocket(q, -.0009f)}); p.at(0, 0, -.0134f).plate(pocket(q, .0012f), .0010f, 0); wrapTo(g, t, side);
          float cs = q ? -hs : hs, tm = T1 - .0015f; Path b; for (int i = 0; i <= 16; i++) { float u = i / 16.f; b.push_back(side({cs + (u - .5f) * (hw - .001f), tm, -.0052f})); } g.mt(M_STEEL).tube(b, .0034f, 14); Path r(b.begin() + 3, b.end() - 3); g.mt(M_RUBBER_BLACK).tube(r, .0050f, 18); onSide(g, [&](Pen& p2) { p2.mt(M.inkB).at(cs + (q ? 1.f : -1.f) * (hw * .5f + .021f), T1 + .0015f, 0).text("LIFT", .0068f, 0, .17f); p2.mt(M.inkB).at(cs + (q ? 1.f : -1.f) * (hw * .5f + .021f), T1 - .0070f, 0).text("9.4 kg", .0048f, 0, .16f); }); }
      for (int q = 0; q < 2; q++) for (int e = -1; e <= 1; e += 2) screwPan(g.at(sideF((q ? -SPL : SPL) + e * .0085f, TP + .0130f)), .0032f); }
    // deck panel, screwed down inside the frame
    { Poly o = loopPoly(INTOP + .0070f), n = circle(.0340f, 48, {NX, 0}); for (auto& q : o) { vec3 w = rake({q.x, q.y, DECK}); q = {w.x, w.y}; } Pen k = g; k.edgeW = .0024f; k.at(0, 0, DECK - .0016f).plate(o, .0032f, .0010f, {n}); Poly u = loopPoly(INTOP - .0010f); for (auto& q : u) { vec3 w = rake({q.x, q.y, DECK}); q = {w.x, w.y}; } g.mt(M.liner).at(0, 0, DECK - .0044f).face(u, {n});
      // two pressed swages stiffen the open front of the panel
      for (int q = -1; q <= 1; q += 2) g.at(T(.0480f, q * .0835f, DECK + .0001f)).plate(slot(.0760f, .0080f, 10), .0026f, .0012f, {}, false); }
    // lid screws in shallow cups along the shoulder line of the deck
    { const vec2 sp[] = {{.193f, .083f}, {.193f, -.083f}, {.143f, .094f}, {.096f, -.0945f}, {-.2140f, .084f}, {-.2140f, -.084f}, {-.110f, -.0945f}}; int i = 0; for (auto q : sp) { Pen c = g.at(q.x, q.y, DECK); c.mt(M_STEEL_DARK).lathe({{.0062f, 0}, {.0058f, .0006f}, {.0045f, .0007f}}, .0002f, 24); if (i++ != 3) screwPan(c.at(0, 0, .0002f), .0042f); else { c.mt(M_PLASTIC_BLACK).at(0, 0, .0004f).face(circle(.0036f, 20)); } } }

    // ---- nose (yellow), front corner to front corner
    const float SN = .176f; Pen y = g.mt(M.yellow);
    y = g.mt(M.yellowLow); skin(y, rectAt(-SN + G, SN - G, 0, TP, .006f), {rectAt(-.062f, .062f, .049f, .067f, .0085f), rectAt(-.041f, .041f, .007f, .039f, .006f)});
    // status bar: a smoked window over eight segments (lit part is its own instance)
    { Pen f = g.at(sideF(0, .058f)); f.mt(M_PLASTIC_BLACK).at(0, 0, -.0036f).plate(slot(.123f, .0172f, 10), .0024f, .0004f); thin(f).mt(M_PLASTIC_BLACK).at(0, 0, .0004f).plate(slot(.1285f, .0225f, 10), .0022f, .0009f, {slot(.1185f, .0125f, 10)}); f.mt(M_GLASS_LENS).at(0, 0, .0003f).face(slot(.1187f, .0127f, 8)); for (int i = 0; i < 9; i++) f.mt(M_PLASTIC_BLACK).at(-.0542f + i * .01355f, 0, -.0016f).box(.0016f, .0115f, .0020f, .0003f); }
    // charging contacts: recessed insulator block, two sprung copper shoes, a keyed centre pin
    { Pen f = g.at(sideF(0, .023f)); f.mt(M_PLASTIC_BLACK).at(0, 0, -.0075f).plate(rrect(.086f, .036f, .007f), .003f, .0005f); thin(f).mt(M_PLASTIC_BLACK).at(0, 0, -.0022f).plate(rrect(.0805f, .0305f, .005f), .0075f, .0010f, {rrect(.0745f, .0245f, .0035f)});
      for (int s = -1; s <= 1; s += 2) { Pen c = f.at(s * .0205f, 0, -.006f); c.mt(M_PLASTIC_GREY).at(0, 0, .0012f).plate(rrect(.030f, .019f, .003f), .0030f, .0006f); c.mt(M_COPPER).at(0, 0, .0042f).plate(rrect(.0255f, .0145f, .003f), .0032f, .0011f); for (int k = -1; k <= 1; k++) c.mt(M_GOLD_CONTACT).at(k * .0068f, 0, .0060f).box(.0024f, .0118f, .0010f, .0004f); g.mt(M_INK_WHITE); f.mt(M_INK_WHITE).at(s * .0205f, .0, .0f); }
      f.mt(M_STEEL).at(0, 0, -.003f).cyl(.0030f, .009f, .001f, 20); f.mt(M_PLASTIC_BLACK).at(0, 0, -.006f).ring(.0052f, .0031f, .006f, .0006f, 24); }
    onSide(y, [&](Pen& p) { p.mt(M_INK_BLACK).at(-.052f, .0230f, 0).text("+", .009f, 1); p.mt(M_INK_BLACK).at(.050f, .0230f, 0).text("-", .009f, -1); p.mt(M.inkB).at(-.118f, .0480f, 0).text("UNIT 4", .0135f, 0, .17f); p.mt(M.inkB).at(-.118f, .0320f, 0).text("HORT SVC", .0072f, 0, .15f); p.mt(M.inkB).at(0, .0437f, 0).text("DOCK  28 V  12 A", .0048f, 0, .15f); });
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) screwPan(g.at(sideF(s * (SN - .010f), .010f + k * .060f)), .0040f);
    // leaf sticker: white die-cut border, green leaf, one corner lifting
    onSide(g, [&](Pen& p) { Pen q = p.at(T(.119f, .042f, .0004f) * Rz(38)); Mesh t; q.mt(M_INK_WHITE).face(offsetPoly(leafShape(.036f), .0022f)); q.mt(M.greenInk).at(0, 0, .0003f).face(leafShape(.036f)); q.mt(M_INK_WHITE).at(0, 0, .0006f).face({{-.022f, -.0005f}, {.012f, -.0003f}, {.012f, .0003f}, {-.022f, .0005f}}); for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s += 2) q.mt(M_INK_WHITE).at(T(-.011f + i * .0062f, 0, .0006f) * Rz(s * 46.f)).face({{0, -.0003f}, {.0062f - i * .0008f, -.0002f}, {.0062f - i * .0008f, .0002f}, {0, .0003f}}); });

    // ---- left side: long front panel with the unit number, and the replaced cover with the cooling louvre
    const float SR = S_REAR - SN, SM = .432f;
    Pen wl = g.mt(M.whiteLow); skin(wl, rectAt(SN + G, SM - G, 0, TP, .006f));
    onSide(g, [&](Pen& p) { p.mt(M_INK_BLACK).at(SN + .016f, .0495f, 0).text("UNIT 4", .036f, -1, .17f); p.mt(M_INK_BLACK).at(SN + .017f, .0190f, 0).text("HORT SVC", .0135f, -1, .15f); p.mt(M_INK_YELLOW).at(SN + .129f, .0165f, .0003f).face(rectAt(-.0f, .060f, -.0065f, .0065f, .001f)); p.mt(M_INK_BLACK).at(SN + .159f, .0165f, .0006f).text("LANTERN-4", .0068f, 0, .16f); });
    for (int k = 0; k < 4; k++) { Pen q = g.at(sideF(k & 1 ? SM - .011f : SN + .011f, k & 2 ? TP - .010f : .010f)); if (k == 1) { q.mt(M_PLASTIC_BLACK).at(0, 0, .0003f).face(circle(.0024f, 18)); q.mt(M_STEEL_DARK).at(0, 0, .0002f).ring(.0040f, .0024f, .0006f, .0002f, 20); } else screwPan(q, .0040f); }
    { Pen c = g.mt(M.white2); const float w0 = SM + .030f, w1 = SR - .032f; skin(c, rectAt(SM + G, SR - G, 0, TP, .006f), {rectAt(w0, w1, .014f, .064f, .008f)});
      Pen f = g.at(sideF((w0 + w1) * .5f, .039f)); float W = w1 - w0, H = .050f; f.mt(M_PLASTIC_BLACK).at(0, 0, -.0042f).face(rrect(W + .003f, H + .003f, 0)); thin(f, .0010f).mt(M.white2).at(0, 0, -.0006f).plate(rrect(W + .010f, H + .010f, .011f), .0044f, .0014f, {rrect(W - .004f, H - .004f, .006f)});
      int n = 6; for (int i = 0; i < n; i++) { Pen l = f.mt(M_ALU_DARK).at(T(0, -H * .5f + .005f + (H - .010f) * i / (n - 1), -.0012f) * Rx(i == 4 ? -22.f : -40.f) * Rz(i == 4 ? .9f : 0.f)); l.box(W - .003f, .0098f, .0011f, .0004f); } f.mt(M_ALU_DARK).at(0, 0, -.0008f).box(.0022f, H - .003f, .0030f, .0005f);
      for (int k = 0; k < 4; k++) quarterTurn(g.at(sideF(k & 1 ? SR - .012f : SM + .012f, k & 2 ? TP - .012f : .012f)), .0040f);
      onSide(g, [&](Pen& p) { p.mt(M_INK_GREY).at(SM + .034f, .0735f, 0).text("SPARE FROM UNIT 2", .0040f, -1, .15f); }); }
    // hand-applied tape across the seam where the panel cracked
    onSide(g, [&](Pen& p) { Pen q = p.at(T(SM - .004f, .0480f, .0002f) * Rz(-11)); tape(q, .078f, .019f, M_TAPE_GREY, 5); });

    // ---- right side: white panel with a yellow pump/filter cover on captive screws
    { float a = -SR + G, b = -SN - G; const float c0 = -.545f, c1 = -.352f; skin(wl, rectAt(a, b, 0, TP, .006f), {rectAt(c0, c1, .008f, .0725f, .010f)});
      onSide(g, [&](Pen& p) { p.mt(M_GASKET).at(0, 0, -.0042f).plate(rectAt(c0 - .002f, c1 + .002f, .006f, .0745f, .011f), .0012f, 0); });
      skin(y, rectAt(c0 + .0016f, c1 - .0016f, .0096f, .0709f, .0085f), {movePoly(slot(.046f, .0145f, 10), {(c0 + c1) * .5f, .0605f})}, .0032f, .0011f, .0008f);
      Pen h = g.at(sideF((c0 + c1) * .5f, .0605f, -.001f)); h.mt(M_PLASTIC_BLACK).at(0, 0, -.003f).plate(slot(.050f, .0185f, 10), .0016f, 0); h.mt(M_PLASTIC_BLACK).at(0, .0045f, -.0005f).box(.036f, .0035f, .004f, .0011f);   // finger pull
      for (int i = 0; i < 6; i++) quarterTurn(g.at(sideF(c0 + .0115f + (i % 3) * (c1 - c0 - .023f) * .5f, i < 3 ? .0180f : .0625f, .0008f)).at(i == 4 ? 0.f : 0.f, i == 4 ? -.0f : 0.f, 0), i == 4 ? .0001f : .0040f);
      onSide(y, [&](Pen& p) { Pen q = p.mt(M_INK_BLACK).at(c0 + .024f, 0, .0008f); q.at(0, .0455f, 0).text("PUMP / FILTER", .0088f, -1, .16f); q.at(0, .0335f, 0).text("RINSE WEEKLY", .0052f, -1, .15f); q.at(0, .0255f, 0).text("28 PSI MAX", .0052f, -1, .15f); warnTriangle(p.at(c1 - .035f, .036f, .0008f), .020f, M_INK_BLACK); });
      onSide(g, [&](Pen& p) { p.mt(M.inkB).at(-.268f, .0490f, 0).text("UNIT 4", .030f, 0, .17f); p.mt(M.inkB).at(-.268f, .0222f, 0).text("HORT SVC", .0118f, 0, .15f); });
      const float ss[] = {a + .011f, b - .011f}; for (float s : ss) for (int k = 0; k < 2; k++) screwPan(g.at(sideF(s, k ? TP - .010f : .010f)), .0040f);
      Pen v = g.at(sideF(-.595f, .040f)); for (int i = 0; i < 5; i++) { v.mt(M_PLASTIC_BLACK).at(0, -.022f + i * .011f, .0003f).face(slot(.030f, .0046f, 6)); thin(v, .0002f).mt(M.white).at(0, -.022f + i * .011f, .0002f).plate(offsetPoly(slot(.030f, .0046f, 6), .0010f), .0012f, .0004f, {slot(.030f, .0046f, 6)}); } }

    // ---- rear: battery door on a bottom hinge with a draw latch, hour meter, data port, marker lamps
    { const float c = S_REAR, d0 = c - .068f, d1 = c + .068f; skin(wl, rectAt(SR + G, S_REAR + SN - G, 0, TP, .006f), {rectAt(d0, d1, .0040f, .0665f, .009f)});
      onSide(g, [&](Pen& p) { p.mt(M_GASKET).at(0, 0, -.0041f).plate(rectAt(d0 - .002f, d1 + .002f, .002f, .0685f, .010f), .0012f, 0); });
      Pen f = g.at(sideF(c, .03525f)); float W = .1328f, H = .0593f; f.mt(M.yellow).at(0, 0, -.0002f).plate(rrect(W, H, .0075f), .0046f, .0014f); f.mt(M.yellow).at(-.031f, -.0045f, .0026f).plate(rrect(.056f, .034f, .006f), .0014f, .0006f); f.mt(M.yellow).at(.031f, -.0045f, .0026f).plate(rrect(.056f, .034f, .006f), .0014f, .0006f);
      hatchSeal(f.at(0, 0, -.0032f), W + .0016f, H + .0016f, .0080f, .0022f);
      Pen k = f.at(0, 0, .0033f); k.mt(M_INK_BLACK).at(-.0555f, .0040f, 0).text("BATTERY", .0078f, -1, .17f); k.mt(M_INK_BLACK).at(-.0555f, -.0060f, 0).text("28 V  40 Ah", .0052f, -1, .15f); k.mt(M_INK_BLACK).at(-.0555f, -.0145f, 0).text("ISOLATE FIRST", .0046f, -1, .15f); warnTriangle(k.at(.044f, -.004f, 0), .023f);
      { Pen t = k.mt(M_INK_BLACK).at(.017f, -.004f, .0003f); t.face({{-.004f, -.002f}, {.0005f, -.002f}, {-.0015f, -.013f}, {.0055f, .0015f}, {.001f, .0015f}, {.0035f, .011f}}); }
      drawLatch(f.at(0, .0275f, .0022f), .024f); for (int s = -1; s <= 1; s += 2) { for (int q = 0; q < 3; q++) f.mt(M_ALU_DARK).at(T(s * .042f + (q - 1) * .0092f, -H * .5f - .0015f, .0030f) * Ry(90)).cyl(.0030f, .0088f, .0004f, 18); f.mt(M_ALU_DARK).at(s * .042f, -H * .5f + .0060f, .0026f).plate(rrect(.026f, .0095f, .002f), .0012f, .0004f); for (int q = -1; q <= 1; q += 2) screwPan(f.at(s * .042f + q * .008f, -H * .5f + .0065f, .0032f), .0026f); f.mt(M_STEEL).at(T(s * .042f, -H * .5f - .0015f, .0030f) * Ry(90)).cyl(.0014f, .0310f, .0003f, 12); }
      // hour meter: fifteen years of hours
      Pen h = g.at(sideF(c - .1030f, .0560f)); thin(h).mt(M_PLASTIC_BLACK).at(0, 0, .0010f).plate(rrect(.046f, .0205f, .003f), .0030f, .0009f, {rrect(.0385f, .0128f, .0012f)}); h.mt(M_SAGE_INT).at(0, 0, .0004f).face(rrect(.040f, .0140f, 0)); h.mt(M_INK_BLACK).at(-.0030f, 0, .0005f).text("131407", .0072f, 0, .14f, 1.05f); h.mt(M_INK_BLACK).at(.0175f, -.0022f, .0005f).text("H", .0036f, 0, .16f); h.mt(M_GLASS_LENS).at(0, 0, .0019f).face(rrect(.0388f, .0130f, .001f));
      onSide(g, [&](Pen& p) { p.mt(M_INK_BLACK).at(c - .103f, .0412f, 0).text("HOURS RUN", .0044f, 0, .15f); p.mt(M_INK_BLACK).at(c + .103f, .0345f, 0).text("DATA", .0050f, 0, .15f); });
      { Pen t = g.at(sideF(c + .103f, .0550f)); connector(t, .0078f, M_ALU_DARK, M_RUBBER_BLACK, false); Pen cp = g.at(sideF(c + .103f, .0200f, .002f)); cp.mt(M_RUBBER_BLACK).lathe({{.0100f, 0}, {.0100f, .006f}, {.0085f, .0075f}, {0, .0075f}}, .001f, 28); Path lw = {side({c + .114f, .050f, .003f}), side({c + .121f, .044f, .009f}), side({c + .121f, .030f, .008f}), side({c + .112f, .020f, .006f})}; cable(g, lw, .0008f, M_STEEL); }
      { Pen t = g.at(sideF(c - .103f, .0215f)); placard(t, .046f, .026f, {"LANTERN-4", "HORT UNIT 4 OF 6", "COMMISSIONED 03"}, {M_ALU_BRUSHED, M_INK_BLACK, true, F_RIVET, .002f}); }
      for (int s = -1; s <= 1; s += 2) { Pen t = g.at(sideF(c + s * .152f, .0600f)); thin(t).mt(M_PLASTIC_BLACK).at(0, 0, .0010f).plate(slot(.026f, .013f, 10), .0030f, .0010f, {slot(.0205f, .0078f, 10)}); t.mt(s > 0 ? M_LED_OFF : M_LED_RED).at(0, 0, .0016f).plate(slot(.0200f, .0073f, 8), .0024f, .0011f); }
      for (int s = -1; s <= 1; s += 2) for (int k2 = 0; k2 < 2; k2++) screwPan(g.at(sideF(c + s * (SN - .010f), k2 ? TP - .0085f : .010f)), .0040f);
      // rear carry handle: steel bar with a rubber sleeve on two cast feet
      Pen hd = g.at(sideF(c, TP + .0145f)); hd.mt(M_STEEL).tube(fillet({{-.066f, 0, -.004f}, {-.066f, .003f, .030f}, {.066f, .003f, .030f}, {.066f, 0, -.004f}}, .014f, 8), .0044f, 16); hd.at(T(0, .003f, .030f) * Ry(90)).mt(M_RUBBER_BLACK).lathe({{.0045f, -.040f}, {.0074f, -.040f}, {.0074f, .040f}, {.0045f, .040f}}, .0012f, 28); for (int i = 0; i < 9; i++) hd.at(T(-.032f + i * .008f, .003f, .030f) * Ry(90)).mt(M_RUBBER_BLACK).torus(.0074f, .0007f, 28, 6);
      for (int s = -1; s <= 1; s += 2) { hd.mt(M_ALU_DARK).at(s * .066f, 0, .0014f).lathe({{.0115f, -.003f}, {.0112f, .002f}, {.0066f, .0046f}, {.0052f, .0100f}, {.0045f, .0100f}}, .0008f, 28); } }

    // ---- deck furniture
    Pen d = g.at(0, 0, DECK);
    // neck bearing: static outer race with six screws and a felt wiper
    { Pen n = d.at(NX, 0, 0); n.mt(M_ALU_DARK).lathe({{.0335f, -.004f}, {.0335f, .0060f}, {.0375f, .0060f}, {.0390f, .0045f}, {.0480f, .0040f}, {.0490f, .0000f}}, .0008f, 72); boltsCircle(n.at(0, 0, .0040f), .0435f, 6, .0032f, F_SOCKET, -1, 15); n.mt(M_RUBBER_BLACK).at(0, 0, .0062f).torus(.0352f, .0011f, 72, 8); }
    // arm turret base: bolted cast flange, printed degree ticks
    { Pen n = d.at(AX, AY, 0); n.mt(M_ALU_DARK).lathe({{.0300f, -.001f}, {.0300f, .0105f}, {.0350f, .0105f}, {.0362f, .0052f}, {.0440f, .0040f}, {.0450f, 0}}, .0010f, 72); boltsCircle(n.at(0, 0, .0042f), .0402f, 8, .0030f, F_SOCKET, -1, 22.5f); for (int i = 0; i < 24; i++) n.mt(M_INK_WHITE).at(Rz(i * 15.f) * T(.0325f, 0, .0107f)).face(rrect(i % 6 ? .0020f : .0036f, .0006f, 0)); }
    // stow cradle: welded stand, rubber saddle that takes the palm of the hand, webbing keeper hanging open
    { Pen n = d.at(T(AX, AY, 0) * Rz(10) * T(-.1927f, YF, 0)); n.mt(M_ALU_DARK).at(0, 0, .0016f).plate(rrect(.0420f, .0480f, .0050f), .0032f, .0008f); for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) boltHex(n.at(a * .0150f, b * .0180f, .0032f), .0028f); for (int a = -1; a <= 1; a += 2) { Poly w = {{-.0150f, 0}, {.0150f, 0}, {.0175f, .0270f}, {-.0175f, .0270f}}; n.at(T(a * .0085f, 0, .0028f) * Rz(90) * Rx(90)).mt(M_ALU_DARK).plate(w, .0030f, .0008f, {movePoly(circle(.0060f, 20), {0, .0135f})}); }
      Poly v = {{-.0238f, 0}, {.0250f, 0}, {.0278f, .0150f}, {.0238f, .0165f}, {.0222f, .0074f}, {-.0238f, .0074f}}; n.at(T(0, 0, .0300f) * Rz(90) * Rx(90)).mt(M_RUBBER_BLACK).plate(v, .0340f, .0018f); for (int i = -2; i <= 2; i++) n.mt(M_RUBBER_BLACK).at(i * .0068f, 0, .0374f).box(.0028f, .0400f, .0008f, .0003f);
      for (int a = -1; a <= 1; a += 2) n.mt(M_YELLOW_RAIL).at(0, a > 0 ? .0272f : -.0250f, .0335f).box(.0340f, .0022f, .0060f, .0008f); Path st = {v3(0, -.0266f, .0350f), v3(.0005f, -.0290f, .0290f), v3(.0020f, -.0310f, .0160f), v3(.0060f, -.0350f, .0045f), v3(.0130f, -.0390f, .0022f)}; strap(n, st, .0130f, M_STRAP_ORANGE, {1, .3f, .1f}); }
    // emergency stop on a yellow collar
    { Pen n = d.at(-.2060f, .036f, 0); n.mt(M_PLASTIC_YELLOW).lathe({{.0205f, 0}, {.0205f, .0030f}, {.0175f, .0050f}, {.0115f, .0050f}}, .0008f, 40); n.mt(M_STEEL_DARK).at(0, 0, .0070f).cyl(.0082f, .0060f, .0006f, 28); n.mt(M_PLASTIC_RED).lathe({{.0085f, .0092f}, {.0150f, .0098f}, {.0162f, .0128f}, {.0150f, .0168f}, {.0100f, .0188f}, {0, .0194f}}, .0010f, 44); n.at(0, 0, .0194f).mt(M_INK_WHITE).text("STOP", .0052f, 0, .16f, 1, .0003f); }
    // pump: motor can, head block, barbs, suction hose from the tank and the feed that dives into the deck by the arm
    { const float px = .108f, py = .070f; Pen n = d.at(px, py, 0); n.mt(M_ALU_DARK).at(0, 0, .002f).plate(rrect(.046f, .052f, .006f), .004f, .0010f); for (int s = -1; s <= 1; s += 2) for (int q = -1; q <= 1; q += 2) screwSocket(n.at(s * .019f, q * .022f, .004f), .0026f);
      n.mt(M_ALU_DARK).at(0, .002f, .0065f).box(.022f, .034f, .008f, .0015f); Pen c = n.at(T(0, .004f, .0215f) * Rx(90)); c.mt(M_STEEL_DARK).lathe({{0, -.020f}, {.0125f, -.020f}, {.0135f, -.018f}, {.0135f, .010f}}, .0010f, 40); for (int i = 0; i < 7; i++) c.mt(M_STEEL_DARK).at(0, 0, -.015f + i * .0035f).ring(.0149f, .0130f, .0014f, .0004f, 40); c.mt(M_PLASTIC_BLACK).at(0, 0, .0145f).plate(chamferRect(.030f, .028f, .005f), .010f, .0014f); boltsCircle(c.at(0, 0, .0195f), .0100f, 4, .0020f, F_SOCKET, -1, 45);
      for (int s = -1; s <= 1; s += 2) { Pen b = n.at(T(s * .0070f, -.0105f, .0370f)); b.mt(M_BRASS).plate(ngon(.0042f, 6), .0050f, .0005f); b.mt(M_BRASS).at(0, 0, .0045f).lathe({{.0022f, -.003f}, {.0029f, -.001f}, {.0022f, .0006f}, {.0029f, .0020f}, {.0020f, .0040f}, {0, .0040f}}, .0002f, 18); }
      const float x1 = px + .0070f, x0 = px - .0070f, yb = py - .0105f, zb = DECK + .0405f;
      cable(g, {v3(.0830f, .0250f, DECK + .0215f), v3(.0960f, .0245f, DECK + .0215f), v3(.1120f, .0290f, DECK + .0265f), v3(.1195f, .0410f, DECK + .0420f), v3(x1 + .0010f, yb - .0040f, zb + .0110f), v3(x1, yb, zb + .0020f), v3(x1, yb, zb - .0030f)}, .0032f, M.hose);
      cable(g, {v3(x0, yb, zb - .0030f), v3(x0, yb, zb + .0020f), v3(x0 - .0020f, yb - .0060f, zb + .0120f), v3(.0930f, .0330f, DECK + .0510f), v3(.0870f, .0100f, DECK + .0400f), v3(.0740f, -.0090f, DECK + .0200f), v3(.0630f, -.0150f, DECK + .0030f), v3(.0610f, -.0155f, DECK - .0100f)}, .0032f, M.hose);
      for (int s = -1; s <= 1; s += 2) n.mt(M_STEEL).at(s * .0070f, -.0105f, .0437f).ring(.0042f, .0031f, .0028f, .0005f, 24);
      Pen gr = d.at(.0615f, -.0155f, 0); gr.mt(M_RUBBER_BLACK).lathe({{.0085f, 0}, {.0082f, .0022f}, {.0050f, .0030f}, {.0036f, .0010f}}, .0006f, 28);
      cable(g, {v3(px, py + .0230f, DECK + .0215f), v3(px + .004f, py + .0280f, DECK + .020f), v3(px + .018f, py + .0270f, DECK + .009f), v3(px + .026f, py + .0220f, DECK + .003f), v3(px + .027f, py + .0215f, DECK - .006f)}, .0022f, M_CABLE_BLACK); d.at(px + .0268f, py + .0216f, 0).mt(M_RUBBER_BLACK).lathe({{.0060f, 0}, {.0058f, .0018f}, {.0034f, .0024f}, {.0024f, .0008f}}, .0005f, 24); }
    // neck cable gland behind the neck
    { Pen n = d.at(.108f, -.046f, 0); n.mt(M_STEEL_DARK).at(0, 0, .0035f).plate(ngon(.0092f, 6, 10), .007f, .0008f); n.mt(M_PLASTIC_BLACK).lathe({{.0072f, .007f}, {.0070f, .0120f}, {.0044f, .0145f}, {.0030f, .0145f}}, .0006f, 28); }
    { Pen q = d.at(.0560f, -.0480f, 0); q.mt(M_INK_YELLOW).at(0, 0, .0003f).face(rrect(.0420f, .0120f, .0012f)); q.mt(M.inkB).at(0, 0, .0004f).text("ARM FEED", .0062f, 0, .16f); }
    // stow bay under the folded arm: pressed stiffening ribs, printed outline and notes (read from the right-hand side)
    for (int i = 0; i < 3; i++) { if (i == 1) continue; Poly q = slot(.108f, .0085f, 10); g.at(-.106f, -.018f - i * .0235f, DECK + .0002f).plate(q, .0030f, .0014f, {}, false); }
    { Pen q = d.at(-.120f, -.041f, 0); Poly o = rrect(.146f, .078f, .010f), in = rrect(.1436f, .0756f, .0088f); q.mt(M_INK_GREY).at(0, 0, .0003f).face(o, {in}); q.at(0, -.0452f, 0).mt(M_INK_YELLOW).at(0, 0, .0003f).at(.0060f, 0, 0).face(rrect(.1080f, .0100f, .0012f)); d.mt(M.inkB).at(-.114f, -.0862f, .0004f).text("STOW ARM BEFORE LIFTING", .0050f, 0, .17f); d.at(T(-.2060f, -.0050f, 0) * Rz(-90)).mt(M.inkB).text("PUSH TO STOP", .0046f, 0, .17f); }
    // water marks under the pump and by the filler; soil trodden into the deck
    { Poly o = blob(.026f, 4), i = o; for (auto& q : i) q = q * .955f; d.mt(M.tideInk).at(.128f, .062f, .0003f).face(o, {i}); Poly o2 = blob(.015f, 9), i2 = o2; for (auto& q : i2) q = q * .93f; d.mt(M.tideInk).at(.136f, .052f, .0005f).face(o2, {i2}); Poly o3 = blob(.022f, 14), i3 = o3; for (auto& q : i3) q = q * .95f; d.mt(M.tideInk).at(-.222f, -.036f, .0003f).face(o3, {i3}); }
     crumbs(g, T(-.17f, -.035f, DECK), .08f, .03f, 9, .0011f, 7); crumbs(g, T(.10f, .012f, DECK), .03f, .02f, 6, .0010f, 8);
    onSide(g, [&](Pen& p) { const float sx[] = {.212f, .590f, .965f, 1.190f, 1.440f}, dg[] = {64, 60, 72, 118, 112}, ln[] = {.040f, .046f, .050f, .040f, .044f}; for (int i = 0; i < 5; i++) spray(p.at(0, 0, .0005f), {sx[i], .0015f}, dg[i], ln[i], 30 + 6 * (i % 3), 16 + 5 * (i % 3), .0008f, 140 + i, M.soilInk);
        (void)TP; });
    // Grime: splash-back rising from the lower edge, dust round every fitting on the deck, a faint line under each seam
    auto field = [](vec3 p, vec3 n) {
        float h = p.z - Z0, a = soft(p, 21.f, 1.f), b = soft(p, 55.f, 4.f), c = soft(v3(p.x * 2.6f, p.y * 2.6f, p.z * .5f), 24.f, 7.f), rear = smoothstep(.05f, -.28f, p.x), d;
        if (p.z < DECK - .012f) { float nose = smoothstep(.20f, .27f, p.x); d = 1.25f * expf(-h / (.0110f + .016f * a * b)) + (.42f + .26f * rear + .20f * nose) * expf(-h / .034f) * (.10f + 1.4f * a * c) + .20f * expf(-fabsf(p.z - (Z0 + .0785f)) / .0045f) * c + .05f * b; }
        else { auto ring = [&](float x, float y, float R) { return expf(-fmaxf2(0.f, length(v2(p.x - x, p.y - y)) - R) / .0075f); }; float bx = fmaxf2(fabsf(p.x + .052f) - .128f, fabsf(p.y - .0545f) - .053f), tank = expf(-fmaxf2(0.f, bx) / .0085f), top = smoothstep(.55f, .97f, n.z);
            float run = p.y > .100f && p.x < .080f && p.x > -.185f ? smoothstep(.45f, .85f, soft(v3(p.x, 0, p.z * .10f), 64.f, 3.f)) * smoothstep(DECK - .040f, DECK - .004f, p.z) : 0.f; d = .60f * run + top * (.10f + .38f * a * b) + .55f * fmaxf2(ring(NX, 0, .048f), fmaxf2(ring(AX, AY, .044f), tank)) * (.45f + .75f * b) + .20f * ring(-.206f, .036f, .0195f) + .10f * rear * a; }
        return d; };
    enamel(sc.meshes[id], M, field, [](vec3 p) { float corner = smoothstep(.150f, .270f, fabsf(p.x)) * smoothstep(.07f, .13f, fabsf(p.y)); const vec3 hit[] = {{.262f, -.128f, .186f}, {.262f, .128f, .186f}, {.236f, -.122f, .262f}, {.232f, .120f, .264f}, {.206f, -.104f, .296f}, {-.262f, -.128f, .186f}, {-.262f, .128f, .188f}, {-.250f, .118f, .284f}, {-.246f, -.116f, .286f}, {.020f, .139f, .280f}, {.020f, -.139f, .280f}, {-.276f, .050f, .262f}, {-.278f, 0, .179f}}; float b = 0; int q = 0; for (auto& h : hit) { float R = .013f + .011f * hashf(q, 3u); b = fmaxf2(b, (.64f + .24f * hashf(q++, 7u)) * expf(-dot(p - h, p - h) / (R * R))); }
        float base = .72f + .60f * clump(p, 21.f, -.02f + .40f * corner); return b > .06f ? 1.1f + b * (.30f + 1.25f * soft(p, 170.f, 2.f)) : fminf2(base, 1.1f); }, .012f);
    // a few real knocks, where a machine this size meets racks and hatches: corners first
    { Mesh t; Pen q{&t, {}, M.chip}; struct C { float s, t, r, a, e; }; const float L0 = TP + 2 * G + .0010f, NZ = TP - .0008f; const C cs[] = {{-.1630f, .0060f, .0052f, 58, 2.3f}, {.9700f, .0060f, .0044f, 62, 2.6f}, {-.140f, L0 + .0005f, .0040f, 3, 3.6f}};
      int i = 0; if (false) for (auto& c : cs) { bool lid = c.t > TP + .002f; bool nose = fabsf(c.s) < SN; vec4 bx = lid ? v4(-9, TP + 2 * G + .0005f, 9, TEND + .0045f) : v4(nose ? -SN + G + .0004f : (c.s < 0 ? -SR + G : c.s < S_REAR - SN ? SN + G + .0004f : SR + G), .0004f, nose ? SN - G - .0004f : (c.s < 0 ? -SN - G - .0004f : c.s < S_REAR - SN ? SR - G : S_REAR + SN - G - .0004f), TP - .0004f); if (!lid && c.s > .63f && c.s < S_REAR - SN) bx.z = SR - G - .0004f; chip(q, M, {c.s, c.t}, c.r, c.a, c.e, 700 + i++, bx); } wrapTo(g, t, side);
      // rubbed bundle of hairlines where hands and straps slide over the lid
      Mesh h; Pen hp{&h, {}, M_INK_GREY}; Rng R(77); for (int b = 0; b < 5; b++) { const float bs[] = {.372f, -.372f, -.060f, .700f, -.200f}, bt[] = {T1 + .0170f, T1 + .0180f, T1 + .0230f, T1 + .0200f, T1 + .0070f}, ba[] = {4, -6, 28, -14, 62}; for (int i2 = 0; i2 < 9; i2++) { float L = R.r(.008f, .030f), a = ba[b] + R.r(-9, 9), w = R.r(.00006f, .00014f); Poly o; float cv = R.r(-.08f, .08f); for (int j = 0; j <= 6; j++) { float u = j / 6.f - .5f; o.push_back({u * L, cv * u * u * L - w * (1 - 1.8f * fabsf(u))}); } for (int j = 6; j >= 0; j--) { float u = j / 6.f - .5f; o.push_back({u * L, cv * u * u * L + w * (1 - 1.8f * fabsf(u))}); } hp.mt(i2 % 3 ? M.chip : M.bare).at(T(bs[b] + R.r(-.020f, .020f), bt[b] + R.r(-.006f, .006f), .0001f) * Rz(a)).face(o); } } wrapTo(g, h, side); }
    return id;
}

// ================================================================ water tank: blow-moulded, strapped into the left half of the deck
int tankMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_tank"); Pen g = sc.pen(id, M.hdpe); const vec3 c = {-.0520f, .0545f, DECK + .0390f}, h = {.128f, .0530f, .0360f};
    const float sx[2] = {-.080f, .056f};
    auto f = [&](vec3 p) {
        vec3 q = p; q.z -= -.004f * smoothstep(.02f, .14f, p.x); float d = sdBox(q, h - v3(0, 0, .0f), .017f);
        for (float x : sx) d += .0022f * (1 - smoothstep(.0112f, .0138f, fabsf(p.x - x)));                              // strap channels
        d = smax(d, -sdBox(p - v3(-.012f, h.y, -.002f), v3(.040f, .0022f, .021f), .002f), .003f);                       // label recess, outer side
        d = smax(d, -sdBox(p - v3(-.108f, h.y, -.001f), v3(.0082f, .0036f, .0285f), .004f), .0012f);                      // sight-window recess
        d = smin(d, sdCyl(p - v3(.093f, .004f, h.z + .002f), .0235f, .012f, .003f), .006f);                               // filler boss
        d = smin(d, sdCyl(p - v3(-.112f, .032f, h.z + .001f), .0065f, .008f, .002f), .004f);                              // vent boss
        float seam = fabsf(p.z + .002f); bool label = p.y > h.y - .008f && fabsf(p.x + .012f) < .0425f; if (!label) d -= .0009f * (1 - smoothstep(.0006f, .0018f, seam));                             // mould parting line
        return d; };
    sdfMesh(*g.m, g.xf * T(c), v3(0) - h - v3(.008f), h + v3(.008f, .008f, .020f), .0014f, f, [&](vec3 p, vec3 n) { return SdfAttr{{p.x, p.z}, {0, 0}, M.hdpe}; }, 1.5f);
    Pen t = g.at(T(c));
    // filler cap with grip ribs, tether, vent
    { Pen k = t.at(.093f, .004f, h.z + .0080f); int n = 18; Poly o; for (int i = 0; i < n * 6; i++) { float a = TAU * i / (n * 6); o.push_back(v2(cosf(a), sinf(a)) * (.0222f + .0009f * powf(fabsf(sinf(a * n * .5f)), .6f))); } k.mt(M.yellow).at(0, 0, .0065f).plate(o, .0125f, .0015f); k.mt(M_RUBBER_BLACK).ring(.0236f, .0205f, .0020f, .0006f, 48); k.mt(M_INK_BLACK).at(0, .0045f, .0127f).text("WATER", .0052f, 0, .16f); k.mt(M_INK_BLACK).at(0, -.0045f, .0127f).text("2.0 L", .0052f, 0, .15f);
      cable(g, {c + v3(.069f, .004f, h.z + .011f), c + v3(.058f, .016f, h.z + .009f), c + v3(.042f, .026f, h.z + .0035f), c + v3(.030f, .026f, h.z + .003f)}, .0010f, M_RUBBER_BLACK); t.mt(M_RUBBER_BLACK).at(.028f, .026f, h.z).lathe({{.0040f, 0}, {.0038f, .0030f}, {0, .0034f}}, .0005f, 18);
      t.mt(M_PLASTIC_BLACK).at(-.112f, .032f, h.z + .005f).lathe({{.0055f, 0}, {.0055f, .004f}, {.0035f, .0052f}, {0, .0054f}}, .0006f, 22); }
    // sight window: bezel, glass, water column with a red float, scale
    { Pen w = lat(g, c.x - .108f, c.y + h.y, c.z - .001f, 1).at(-.0f, 0, 0); Poly o = slot(.054f, .0135f, 8); for (auto& q : o) q = v2(-q.y, q.x); auto sc2 = [&](float d) { return offsetPoly(o, d); }; thin(w).mt(M_PLASTIC_BLACK).at(0, 0, .0010f).plate(sc2(.0034f), .0044f, .0012f, {o}); w.mt(M_PLASTIC_WHITE).at(0, 0, -.0014f).face(sc2(.0012f));
      Poly wat; for (auto q : sc2(-.0012f)) wat.push_back({q.x, std::min(q.y, .0065f)}); { Poly u; for (auto q : wat) if (u.empty() || length(u.back() - q) > 1e-5f) u.push_back(q); w.mt(M.waterWin).at(0, 0, -.0004f).plate(u, .0014f, .0004f); } w.mt(M_PLASTIC_RED).at(0, .0075f, .0002f).sphere(.0036f, 24); w.mt(M_GLASS).at(0, 0, .0024f).face(sc2(.0004f));
      for (int i = 0; i < 6; i++) w.mt(M_INK_BLACK).at(-.0125f, -.021f + i * .0084f, 0).face(rrect(i % 5 ? .0030f : .0050f, .0007f, 0)); w.mt(M_INK_BLACK).at(-.0165f, .021f, 0).text("MAX", .0042f, 1, .16f); w.mt(M_INK_BLACK).at(-.0165f, -.021f, 0).text("MIN", .0042f, 1, .16f); }
    // printed label in the recess
    { Pen w = lat(g, c.x - .012f, c.y + h.y - .0021f, c.z - .002f, 1); w.mt(M.inkB).at(.0090f, .0065f, 0).text("DEIONISED", .0056f, 0, .16f); w.mt(M.inkB).at(.0090f, -.0030f, 0).text("WATER ONLY", .0056f, 0, .16f); w.mt(M.inkB).at(.0090f, -.0125f, 0).text("2.0 L  NO NUTRIENT", .0034f, 0, .15f); { Poly dr; for (int i = 0; i <= 20; i++) { float a = lerp(-215, 35, i / 20.f) * DEG; dr.push_back({-.0300f + .0058f * cosf(a), -.0040f + .0058f * sinf(a)}); } dr.push_back({-.0300f, .0100f}); w.mt(M_INK_BLUE).at(0, 0, .0004f).face(dr); } }
    { Pen w = t.at(-.012f, 0, h.z); w.mt(M_INK_BLUE).at(Rz(-90)).text("MIST", .0230f, 0, .19f); }
    // hold-down straps in the moulded channels, buckle on top, anchored to deck brackets
    for (int i = 0; i < 2; i++) { float x = c.x + sx[i], zt = c.z + h.z - .0008f, y0 = c.y - h.y + .0012f, y1 = c.y + h.y - .0012f, zb = DECK + .0055f; Path p = fillet({{x, y0, zb}, {x, y0, zt}, {x, y1, zt}, {x, y1, zb}}, .0165f, 9); Prof pr = prof({{-.0105f, -.0008f}, {.0105f, -.0008f}, {.0105f, .0008f}, {-.0105f, .0008f}}, .0006f, true);
        // sweep with the strap's flat side against the tank: the frame's up vector must be the outward normal, so use the path frame computed here
        Mesh sm; Pen sp{&sm, {}, M_STRAP_GREY}; int n = (int)p.size(), m = (int)pr.size(); std::vector<uint32_t> b(n); vec3 ctr = {x, c.y, c.z}; float arc = 0; for (int k = 0; k < n; k++) { vec3 tg = normalize(p[std::min(n - 1, k + 1)] - p[std::max(0, k - 1)]), nn = normalize(cross(v3(1, 0, 0), tg)); if (dot(nn, p[k] - ctr) < 0) nn = -nn; if (k) arc += length(p[k] - p[k - 1]); b[k] = (uint32_t)sm.P.size(); for (auto& q : pr) sm.vert(p[k] + v3(q.p.x, 0, 0) + nn * (q.p.y + .0009f), v3(q.n.x, 0, 0) + nn * q.n.y, {arc, q.p.x}); }
        for (int k = 0; k + 1 < n; k++) for (int q = 0; q + 1 < m; q++) { uint32_t a = b[k] + q, e = b[k + 1] + q; vec3 fn = cross(sm.P[a + 1] - sm.P[a], sm.P[e] - sm.P[a]); if (dot(fn, sm.N[a] + sm.N[a + 1]) > 0) sm.quad(a, a + 1, e + 1, e, M_STRAP_GREY); else sm.quad(a, e, e + 1, a + 1, M_STRAP_GREY); } g.mesh(sm);
        Pen bk = g.at(x, c.y - .018f, zt + .0026f); thin(bk).mt(M_STEEL).at(0, 0, .0008f).plate(rrect(.0270f, .0230f, .003f), .0022f, .0007f, {movePoly(rrect(.0215f, .0050f, .001f), {0, .0058f}), movePoly(rrect(.0215f, .0050f, .001f), {0, -.0058f})}); bk.mt(M_STRAP_GREY).at(T(0, .0205f, .0012f) * Rx(-3)).box(.0200f, .030f, .0016f, .0005f);
        for (int s = 0; s < 2; s++) { Pen a = g.at(x, s ? y1 : y0, DECK); a.mt(M_ALU_DARK).at(0, s ? .001f : -.001f, .0010f).plate(rrect(.0280f, .010f, .002f), .0020f, .0005f); a.mt(M_STEEL).at(T(0, 0, .0052f) * Ry(90)).cyl(.0016f, .0270f, .0003f, 12); for (int q = -1; q <= 1; q += 2) a.mt(M_ALU_DARK).at(q * .0127f, 0, .0040f).box(.0016f, .0064f, .0062f, .0005f); } }
    // front outlet elbow at the bottom of the tank
    { Pen o = fwd(g, c.x + h.x - .003f, .0250f, DECK + .0215f); o.mt(M_PLASTIC_BLACK).lathe({{.0100f, -.002f}, {.0100f, .0060f}, {.0062f, .0072f}, {.0060f, .0120f}, {0, .0120f}}, .0008f, 28); o.mt(M_STEEL).at(0, 0, .0118f).ring(.0052f, .0030f, .0040f, .0006f, 24); }
    // moulded marks
    { Pen w = back(g, c.x - h.x, c.y, c.z); w.mt(M_INK_GREY).at(0, .004f, 0).text("HDPE  2 L", .0058f, 0, .15f); w.mt(M_INK_GREY).at(0, -.008f, 0).text("DRAIN BEFORE LIFT", .0042f, 0, .15f); }
    return id;
}

// ================================================================ chassis: tub, bumper, belly shoe, fenders
static Path fenderPath() {
    Path p; for (int i = 0; i <= 16; i++) { float a = lerp(14, 90, i / 16.f) * DEG; p.push_back({.225f + .0775f * cosf(a), 0, .0940f + .0775f * sinf(a)}); } for (int i = 1; i < 8; i++) p.push_back({lerp(.225f, -.222f, i / 8.f), 0, .1716f}); for (int i = 0; i <= 16; i++) { float a = lerp(90, 170, i / 16.f) * DEG; p.push_back({-.222f + .0738f * cosf(a), 0, .0978f + .0738f * sinf(a)}); } return p;
}
int chassisMesh(Scene& sc, const Mats& M) {
    int id = sc.mesh("bot_chassis"); Pen g = sc.pen(id, M.dark);
    // folded tub: side view outline with approach angles, extruded across, plus side rails and a belly plate
    { Poly o = {{-.236f, .058f}, {.236f, .058f}, {.274f, .092f}, {.274f, .1745f}, {-.274f, .1745f}, {-.274f, .092f}}; g.at(xf_cols({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {0, 0, 0})).plate(o, .272f, .004f); }
    for (int s = -1; s <= 1; s += 2) { Pen w = lat(g, 0, s * .1362f, 0, s); w.mt(M.dark).at(0, .158f, .0012f).box(.520f, .020f, .003f, .0008f); w.mt(M.dark).at(0, .070f, .0012f).box(.440f, .014f, .003f, .0008f); for (int i = 0; i < 9; i++) boltHex(w.at(-.236f + i * .059f, .158f, .0027f), .0030f); for (int i = 0; i < 4; i++) w.mt(M.dark).at(-.165f + i * .11f, .114f, .0010f).box(.010f, .074f, .0024f, .0008f); }
    // ---- front bumper: steel channel on two brackets, moulded rubber with a chewed corner
    for (int e = 0; e < 2; e++) {
        float sx = e ? -1.f : 1.f; Pen b = g.at(e ? Rz(180) : Rz(0)); float xb = e ? .283f : .292f, zb = .1290f; float hw = .134f;
        for (int s = -1; s <= 1; s += 2) { b.mt(M_ALU_DARK).at(xb - .012f, s * .070f, zb).box(.022f, .024f, .030f, .0020f); for (int q = -1; q <= 1; q += 2) boltHex(b.at(T(xb - .0145f, s * .070f + q * .0f, zb + q * .0f) * T(0, s * .012f, q * .008f) * Rx(-s * 90.f)), .0036f); }
        b.mt(M_STEEL_DARK).at(xb - .0005f, 0, zb).box(.0040f, 2 * hw - .012f, .026f, .0010f);
        Mesh rb; Pen r{&rb, {}, M_RUBBER_BLACK}; Path pth; for (int i = 0; i <= 90; i++) { float u = (i / 90.f - .5f) * 2, yy = u * hw, k = fmaxf2(0.f, fabsf(u) - .82f) / .18f; pth.push_back({xb + .006f - .014f * k * k, yy, zb}); }
        std::vector<vec2> sec = {{-.0165f, -.004f}, {.0165f, -.004f}, {.0175f, .0040f}, {.0120f, .0100f}, {.0060f, .0082f}, {.0040f, .0062f}, {-.0040f, .0062f}, {-.0060f, .0082f}, {-.0120f, .0100f}, {-.0175f, .0040f}};   // two ribs with a groove
        r.sweep(pth, prof(sec, .0022f, true, 28, 3), false, {1, 0, 0});
        if (!e) { vec3 nn = normalize(v3(1.f, -1.35f, .10f)); float pl = dot(nn, v3(xb - .0050f, -hw + .0040f, zb)) + .0062f; for (auto& p : rb.P) { float d = dot(nn, p) - pl; if (d > 0) p = p - nn * (d * .94f); } rb.renormal(32); }
        g.at(e ? Rz(180) : Rz(0)).mesh(rb);
        for (int s = -1; s <= 1; s += 2) screwSocket(b.at(T(xb + .0118f, s * .070f, zb) * Ry(90)), .0036f); (void)sx;
        for (int s = -1; s <= 1; s += 2) { Pen c = lat(b, xb - .0095f, s * (hw + .0004f), zb, s); c.mt(M_PLASTIC_BLACK).at(0, 0, .0012f).plate(rrect(.0215f, .0390f, .0060f, 6), .0052f, .0016f); screwPan(c.at(0, .0095f, .0038f), .0034f); screwPan(c.at(0, -.0095f, .0038f), .0034f); c.mt(M_PLASTIC_BLACK).at(0, 0, .0040f).plate(slot(.0110f, .0040f, 8), .0012f, .0004f); }
        if (!e) { Pen f = fwd(b, xb + .0002f, 0, zb - .0265f); f.mt(M_YELLOW_RAIL).tube(fillet({{-.020f, .010f, -.006f}, {-.020f, -.012f, .004f}, {.020f, -.012f, .004f}, {.020f, .010f, -.006f}}, .008f, 7), .0032f, 14); }   // tow loop
        else { Pen f = fwd(b, .2742f, 0, .085f); f.mt(M_INK_YELLOW).text("DO NOT TOW BY COVER", .0050f, 0, .15f); }
    }
    // front skid text plate and lower front grille for the drive electronics
    for (int e = 0; e < 2; e++) { Pen f = e ? back(g, -.2742f, 0, .1600f) : fwd(g, .2742f, 0, .1600f); f.mt(M.dark).at(0, 0, .0008f).plate(rrect(.236f, .0235f, .005f), .0024f, .0008f); for (int s = -1; s <= 1; s += 2) { for (int q = 0; q < 2; q++) { Pen u = f.at(s * (.052f + q * .042f), 0, .0020f); u.mt(M_ALU_DARK).lathe({{.0098f, -.001f}, {.0098f, .0030f}, {.0084f, .0038f}, {.0074f, .0038f}, {.0074f, .0016f}, {0, .0016f}}, .0006f, 36); meshGrille(u.at(0, 0, .0014f), .0090f, .0090f, .0019f, M_ALU); } screwPan(f.at(s * .1120f, 0, .0020f), .0034f); }
        if (!e) { thin(f).mt(M_PLASTIC_BLACK).at(0, 0, .0030f).plate(rrect(.056f, .0165f, .004f), .0036f, .0010f, {rrect(.049f, .0095f, .002f)}); f.mt(M_LED_OFF).at(0, 0, .0022f).face(rrect(.050f, .0105f, .001f)); f.mt(M_GLASS_LENS).at(0, 0, .0036f).face(rrect(.0492f, .0097f, .001f)); f.mt(M_ANOD_RED).at(.012f, 0, .0026f).cyl(.0028f, .0010f, .0002f, 20); f.mt(M_STEEL).at(-.010f, 0, .0026f).cyl(.0036f, .0010f, .0002f, 24); } else f.mt(M_INK_WHITE).at(0, 0, .0020f).text("REVERSING SENSOR", .0046f, 0, .15f); }
    // ---- belly: two sprung trucks. Flanged rollers hook under the head of the floor rail (|y| < .018, top at z = .005), so the unit cannot float off it
    for (int e = -1; e <= 1; e += 2) { Pen c = g.at(e * .120f, 0, 0); c.mt(M_ALU_DARK).at(0, 0, .0480f).box(.080f, .070f, .010f, .0015f); for (int q = -1; q <= 1; q += 2) { c.mt(M_STEEL).at(q * .022f, 0, .034f).cyl(.0050f, .030f, .0006f, 20); springCoil(c.at(q * .022f, 0, .0240f), .0085f, .0013f, .0190f, 4.2f, M_STEEL_DARK); } c.mt(M_ALU).at(0, 0, .0200f).box(.078f, .078f, .008f, .0016f);
        c.mt(M_PLASTIC_WHITE).at(0, 0, .0112f).box(.050f, .022f, .0100f, .0020f); for (int s = -1; s <= 1; s += 2) for (int q = -1; q <= 1; q += 2) { Pen r = c.at(q * .026f, s * .0268f, 0); r.mt(M_STEEL).at(0, 0, .0030f).cyl(.0026f, .030f, .0004f, 14); r.mt(M_STEEL).lathe({{.0026f, -.0135f}, {.0105f, -.0135f}, {.0105f, -.0112f}, {.0080f, -.0096f}, {.0080f, .0050f}, {.0062f, .0062f}, {.0026f, .0062f}}, .0005f, 32); boltHex(r.at(0, 0, .0240f), .0030f); } }
    // ---- fenders with a hemmed lip, centre bead, brackets, treads, labels, mud flaps
    for (int s = -1; s <= 1; s += 2) {
        Pen y = g.mt(M.yellow); Path fp = fenderPath(); for (auto& p : fp) p.y = s * .186f; float in = -.0455f, out = .0450f; if (s < 0) { std::swap(in, out); in = -.0450f; out = .0455f; }
        // section in (side, up): side = +Y for this path direction when up = +Z ... the sweep's side axis is tangent x up
        Mesh fm; Pen f{&fm, {}, M.yellowLow}; float o = .0450f, th = .0022f; std::vector<vec2> c; int S = s;   // S>0: outer lip on +side
        auto X = [&](float v) { return S > 0 ? v : -v; }; std::vector<vec2> outer = {{-.0455f, 0}, {-.0455f, th}, {-.0075f, th}, {-.0055f, th + .0016f}, {.0055f, th + .0016f}, {.0075f, th}, {o - .003f, th}, {o, -.0008f}, {o, -.0120f}, {o - .0032f, -.0120f}, {o - .0032f, -.0030f}, {o - .0050f, 0}, {.0075f, 0}, {.0055f, .0014f}, {-.0055f, .0014f}, {-.0075f, 0}};
        for (auto v : outer) c.push_back({v.x, v.y}); (void)X;
        // orient: path runs from front to rear (-X); side = cross(tangent, up) = cross(-X, Z) = +Y
        if (s < 0) { for (auto& v : c) v.x = -v.x; } double ar = 0; for (size_t i = 0; i < c.size(); i++) ar += cross(c[i], c[(i + 1) % c.size()]); if (ar < 0) std::reverse(c.begin(), c.end());
        Path fine; for (size_t i = 0; i + 1 < fp.size(); i++) { int n = std::max(1, (int)(length(fp[i + 1] - fp[i]) / .008f)); for (int k = 0; k < n; k++) fine.push_back(lerp(fp[i], fp[i + 1], (float)k / n)); } fine.push_back(fp.back());
        f.sweep(fine, prof(c, .0009f, true, 28, 2, .003f), false, {0, 0, 1});
        // knocks: a shallow dent on the left, a bent front corner on the right
        for (auto& p : fm.P) { if (s > 0) { vec3 d = (p - v3(-.085f, .226f, .1720f)) / v3(.045f, .030f, .03f); float k = expf(-dot(d, d) * 1.6f); p.z -= .0065f * k; p.y -= .0040f * k; } else { float k = smoothstep(.262f, .305f, p.x) * smoothstep(-.196f, -.232f, p.y); p.x -= .013f * k; p.z += .005f * k; } } fm.renormal(35); { auto ff = [=](vec3 p, vec3 n) { float low = saturate((.1735f - p.z) / .050f), end = smoothstep(.10f, .30f, fabsf(p.x)), in = expf(-(fabsf(p.y) - .1405f) / .0095f), lip = smoothstep(.170f, .162f, p.z) * smoothstep(.224f, .230f, fabsf(p.y)); float a = soft(p, 17.f, 2.f + s), b = soft(p, 43.f, 5.f - s), k = soft(v3(p.x * .35f, p.y * 3.4f, p.z), 26.f, 9.f + s); return .85f * powf(low, .75f) * (.38f + .9f * a) + .42f * end * (.10f + 1.2f * a * b) + .50f * in * (.45f + .7f * b) + .22f * k * k * (.35f + end) + .30f * lip * a + .05f; }; enamel(fm, M, ff, [=](vec3 p) { float end = smoothstep(.20f, .30f, fabsf(p.x)); float lip = smoothstep(.217f, .2305f, fabsf(p.y)), tip = smoothstep(.262f, .300f, fabsf(p.x)), b = fmaxf2(lip * smoothstep(-.02f, .45f, gnoise(p * 14.f + v3(s * 2.f))) * .90f, tip * lip * .78f + tip * .30f * soft(p, 40.f, s)); return b > .08f ? 1.1f + b * (.6f + .7f * soft(p, 95.f, 1.f)) : fminf2(1.1f, .22f + .95f * clump(p + v3(0, 0, s * 3.f), 13.f, -.30f + .42f * end)); }, .012f);
          Mesh ch; Pen q{&ch, {}, M.chip}; const float o = s > 0 ? 1.f : -1.f; const vec4 bx = v4(-.23f, s > 0 ? .1425f : -.2300f, .226f, s > 0 ? .2300f : -.1425f); const float cx[] = {-.206f}, cy[] = {.2262f}, cr[] = {.0036f}; for (int i = 0; i < (s > 0); i++) chip(q, M, {cx[i] + .021f * (s > 0), o * cy[i]}, cr[i], 3.f * i - 6, 2.1f, 760 + i + (s > 0 ? 20 : 0), bx); { Rng hr(330 + (int)s); for (int i = 0; i < 22; i++) { float L = lerp(.012f, .110f, hr.f() * hr.f()), x = hr.r(-.19f, .19f - L * .3f), y = .2290f - .017f * hr.f() * hr.f(), w = hr.r(.00005f, .00016f), sl = hr.r(-.020f, .020f); Poly h; for (int k = 0; k <= 8; k++) { float u = k / 8.f - .5f; h.push_back({x + u * L, o * (y + sl * u * L * .5f) - w * (1 - 1.9f * fabsf(u))}); } for (int k = 8; k >= 0; k--) { float u = k / 8.f - .5f; h.push_back({x + u * L, o * (y + sl * u * L * .5f) + w * (1 - 1.9f * fabsf(u))}); } q.mt(i % 3 ? M.chip : M.bare).at(0, 0, .0001f + i * .000004f).face(h); } }   // long scratches where the rack uprights brush past
          g.at(0, 0, .1716f + .0022f).mesh(ch); } g.mesh(fm);
        float zt = .1716f + th; Pen t = g.at(0, s * .186f, zt);
        for (int e = -1; e <= 1; e += 2) { t.mt(M_RUBBER_BLACK).at(e * .118f - .0f, -s * .026f, .0008f).plate(rrect(.120f, .030f, .005f), .0016f, .0005f); for (int i = 0; i < 10; i++) t.mt(M_RUBBER_BLACK).at(T(e * .118f - .050f + i * .0111f, -s * .026f, .0021f) * Rz(i & 1 ? 32 : -32)).box(.0030f, .020f, .0014f, .0005f); }
        for (int i = 0; i < 4; i++) { float x = -.195f + i * .130f; for (int q = 0; q < 1; q++) screwPan(t.at(x, -s * .0415f, 0), .0036f); lat(g, x, s * .1390f, .1610f, s).mt(M_ALU_DARK).at(0, 0, .0070f).box(.018f, .018f, .0140f, .0015f); }
        // tensioner inspection cover, lashing ring, step text
        { Pen c = g.at(T(.1690f, s * .2070f, zt)); c.mt(M_GASKET).at(0, 0, .0003f).plate(rrect(.0660f, .0350f, .0060f), .0010f, .0002f); Pen y2 = c.mt(M.yellowLow); y2.at(0, 0, .0018f).plate(rrect(.0640f, .0330f, .0055f, 8), .0022f, .0008f); for (int i = 0; i < 4; i++) screwPan(c.at((i & 1 ? 1 : -1) * .0265f, (i & 2 ? 1 : -1) * .0110f, .0029f), .0034f); Pen t2 = c.at(T(0, 0, .0029f) * Rz(s > 0 ? 180.f : 0.f)); t2.mt(M.inkB).at(0, .0035f, 0).text("TRACK TENSION", .0040f, 0, .16f); arrow(t2.mt(M.inkB).at(0, -.0050f, 0), .0220f, .0020f, M.inkB); }
        { Pen c = g.at(T(-.1660f, s * .2080f, zt)); c.mt(M_ALU_DARK).at(0, 0, .0014f).plate(rrect(.0340f, .0220f, .0050f), .0028f, .0008f); for (int e = -1; e <= 1; e += 2) { boltHex(c.at(e * .0120f, .0055f, .0028f), .0032f); c.mt(M_ALU_DARK).at(e * .0078f, -.0040f, .0050f).box(.0040f, .0080f, .0060f, .0012f); } Path ring; for (int i = 0; i <= 18; i++) { float a = PI * i / 18; ring.push_back({.0098f * cosf(a), -.0040f - .0150f * sinf(a) * (s > 0 ? -1.f : 1.f) * (s > 0 ? -1.f : 1.f), .0052f - .0022f * sinf(a)}); } c.mt(M_STEEL).tube(ring, .0017f, 12, true); }
        // pinch label on the outer top of the fender
        { Pen l = g.at(T(s > 0 ? .070f : -.010f, s * .2100f, zt) * Rz(s > 0 ? 180.f : 0.f)); l.mt(M_INK_BLACK).at(0, 0, .0003f).face(rrect(.118f, .0180f, .002f)); warnTriangle(l.at(-.0480f, -.0005f, .0003f), .0140f, M_INK_YELLOW); l.mt(M_INK_YELLOW).at(.0085f, .0030f, .0004f).text("CAUTION PINCH POINT", .0054f, 0, .16f); l.mt(M_INK_YELLOW).at(.0085f, -.0050f, .0004f).text("KEEP HANDS CLEAR OF TRACK", .0034f, 0, .15f); }
        { vec3 e = fine.front(), d = normalize(fine[1] - fine[0]), u = normalize(cross(d, v3(0, 1, 0))); if (u.x < 0) u = -u; Path q; for (int i = 0; i <= 12; i++) { float yy = lerp(-.0450f, .0445f, i / 12.f) * s; vec3 b = e + v3(0, 0, 0); if (s < 0) { float k = smoothstep(.262f, .305f, e.x) * smoothstep(-.196f, -.232f, -.186f + yy); b.x -= .013f * k; b.z += .005f * k; } q.push_back({b.x + u.x * .0011f, s * .186f + yy, b.z + u.z * .0011f - .0006f}); } std::vector<vec2> c2; for (int i = 0; i < 12; i++) c2.push_back(v2(cosf(TAU * i / 12) * .0034f, sinf(TAU * i / 12) * .0034f)); g.mt(M_RUBBER_BLACK).sweep(q, prof(c2, 0, true, 60)); }
        { float a = 52 * DEG; vec3 n = {cosf(a), 0, sinf(a)}; Pen k = g.at(frame(v3(.225f, s * .204f, .0940f) + n * (.0775f + th + .0002f), n)); k.mt(M_PLASTIC_BLACK).at(0, 0, .0004f).plate(rrect(.034f, .0125f, .003f), .0022f, .0006f); k.mt(M_ANOD_ORANGE).at(0, 0, .0014f).plate(rrect(.030f, .0090f, .002f), .0016f, .0006f); for (int i = 0; i < 6; i++) k.mt(M_ANOD_ORANGE).at(T(-.0125f + i * .005f, 0, .0022f) * Rz(45)).box(.0026f, .0026f, .0008f, .0003f); }
        // rear mud flap: rubber sheet under a clamp strip
        { vec3 e = fine.back(); Pen m = g.at(xf_cols({0, 1, 0}, normalize(v3(-.10f, 0, 1)), cross(v3(0, 1, 0), normalize(v3(-.10f, 0, 1))), e + v3(.0010f, 0, .004f))); m.mt(M_RUBBER_BLACK).at(0, -.0240f, -.0040f).plate(rrect(.076f, .056f, .008f), .0026f, .0008f); m.mt(M_ALU_DARK).at(0, -.0020f, -.0066f).plate(rrect(.078f, .011f, .002f), .0018f, .0005f); for (int q = -1; q <= 1; q++) screwPan(m.at(T(q * .028f, -.0020f, -.0075f) * Rx(180)), .0030f); }
{ // dirt follows the path of the track: map (distance along the guard, across, height) onto the bent sheet
            std::vector<float> al(fine.size(), 0); for (size_t i = 1; i < fine.size(); i++) al[i] = al[i - 1] + length(fine[i] - fine[i - 1]); float Lf = al.back(); auto fm2 = [&](vec3 q) { float d = clampf(q.x, 0, Lf - 1e-5f); size_t i = std::upper_bound(al.begin(), al.end(), d) - al.begin(); i = std::min(std::max<size_t>(i, 1), fine.size() - 1); float fr = (d - al[i - 1]) / (al[i] - al[i - 1]); vec3 a = fine[i - 1], b = fine[i], t0 = normalize(fine[i] - fine[i - 1]), p = lerp(a, b, fr); auto nn = [&](size_t k) { vec3 u = normalize(fine[std::min(k + 1, fine.size() - 1)] - fine[k > 0 ? k - 1 : 0]); return normalize(cross(u, v3(0, 1, 0))); }; vec3 n = normalize(lerp(nn(i - 1), nn(i), fr)); (void)t0; if (n.z < 0) n = -n; return v3(p.x, s * .186f + q.y, p.z) + n * (th + q.z); };
            Mesh t; Pen p{&t, {}, M.soilInk}; uint32_t sd = 60 + 7 * (s > 0);
            spray(p.at(0, 0, .0003f), {.006f, .012f}, 8, .11f, 24, 26, .0011f, sd, M.soilInk); spray(p.at(0, 0, .0003f), {Lf - .006f, -.008f}, 176, .14f, 22, 34, .0012f, sd + 1, M.soilInk);
            { Mesh c = t; c.I.clear(); c.M.clear(); for (size_t i = 0; i < t.M.size(); i++) { bool in = true; for (int k = 0; k < 3; k++) { vec3 v = t.P[t.I[3 * i + k]]; in &= fabsf(v.y) < .0428f && v.x > .003f && v.x < Lf - .003f; } if (in) c.tri(t.I[3 * i], t.I[3 * i + 1], t.I[3 * i + 2], t.M[i]); } wrapTo(g, c, fm2); } }
        crumbs(g, T(-.170f, s * .1435f, zt), .10f, .004f, 26, .0013f, 90 + s); crumbs(g, T(.120f, s * .1435f, zt), .08f, .004f, 16, .0011f, 95 + s);
    }
    return id;
}

// ================================================================ track units
struct Wheel { float x, z, r; };
static const float PITCHZ = .0127f, INNER = .0036f;                       // pin line above the floor, pin line to the running surface
static const Wheel ROAD[3] = {{-.118f, .0493f, .0330f}, {0, .0493f, .0330f}, {.118f, .0493f, .0330f}}, IDLER = {.225f, .0940f, .0424f}, ROLLER = {.004f, .1282f, .0150f};
static const vec2 SPR = {-.222f, .0978f}; static const int TEETH = 14; static const float TY = .186f, TW = .072f;
struct Belt {
    struct Seg { bool arc; vec2 a, d; float len, r, th; }; std::vector<Seg> seg; float L = 0, p = 0, rs = .0503f, sSpr = 0, thSpr = 0; int n = 0;
    void make() {
        vec2 c[5] = {{ROAD[2].x, ROAD[2].z}, {ROAD[0].x, ROAD[0].z}, SPR, {ROLLER.x, ROLLER.z}, {IDLER.x, IDLER.z}}; float r[5] = {ROAD[2].r + INNER, ROAD[0].r + INNER, rs, ROLLER.r + INNER, IDLER.r + INNER};
        seg.clear(); L = 0; float nl[5]; for (int i = 0; i < 5; i++) { int j = (i + 1) % 5; vec2 D = c[j] - c[i]; nl[i] = atan2f(D.y, D.x) + acosf(clampf((r[i] - r[j]) / length(D), -1, 1)); }
        for (int i = 0; i < 5; i++) { int j = (i + 1) % 5; vec2 n = {cosf(nl[i]), sinf(nl[i])}, a = c[i] + n * r[i], b = c[j] + n * r[j]; Seg s{false, a, normalize(b - a), length(b - a), 0, 0}; seg.push_back(s); L += s.len;
            float da = nl[i] - nl[j]; while (da < 0) da += TAU; while (da >= TAU) da -= TAU; if (da > PI * 1.5f) da = 0; if (j == 2) { sSpr = L; thSpr = nl[i]; } Seg q{true, c[j], {0, 0}, da * r[j], r[j], nl[i]}; seg.push_back(q); L += q.len; }
    }
    Belt() { for (int k = 0; k < 6; k++) { make(); n = (int)(L / .0224f + .5f); p = L / n; rs = TEETH * p / TAU; } make(); p = L / n; }
    vec2 at(float s) const { s -= floorf(s / L) * L; for (auto& q : seg) { if (s <= q.len) { if (!q.arc) return q.a + q.d * s; float t = q.th - s / q.r; return q.a + v2(cosf(t), sinf(t)) * q.r; } s -= q.len; } return seg[0].a; }
};
static const Belt& belt() { static const Belt b; return b; }

// One moulded link. Pin A at the origin, pin B at +X, +Z away from the wheels (tread side), Y across.
int linkMesh(Scene& sc, const Mats& M, int variant) {
    int id = sc.mesh("bot_link"); Pen g = sc.pen(id, M.track); const float p = belt().p, w = TW;
    { std::vector<Poly> win = {movePoly(rrect(.0098f, .0100f, .002f, 4), {p * .5f, .0195f}), movePoly(rrect(.0098f, .0100f, .002f, 4), {p * .5f, -.0195f})}; thin(g, .0014f).at(0, 0, .0004f).plate(movePoly(rrect(p - .0052f, w, .0022f, 4), {p * .5f, 0}), .0072f, .0011f, win); }
    // knuckles: three on pin A, two on pin B, interleaved
    auto kn = [&](float x, float y, float len) { g.at(T(x, y, 0) * Rx(90)).cyl(.0042f, len, .0006f, 24); g.at(x + (x < p * .5f ? .0018f : -.0018f), y, 0).box(.0042f, len - .0004f, .0066f, .0008f); };
    kn(0, 0, .0125f); kn(0, .0305f, .0100f); kn(0, -.0305f, .0100f); kn(p, .0160f, .0175f); kn(p, -.0160f, .0175f);
    g.mt(M.pin).at(T(0, 0, 0) * Rx(90)).cyl(.0016f, w + .0036f, .0004f, 14); for (int s = -1; s <= 1; s += 2) g.mt(M.pin).at(T(0, s * (w * .5f + .0012f), 0) * Rx(90)).cyl(.0027f, .0010f, .0003f, 16);
    // tread: two swept cleats with draft, a centre bar, wear nibs
    { Mesh ct, fine; Pen c0{&ct, {}, M.track}; for (int s = -1; s <= 1; s += 2) { Poly c = {{.0040f, s * .0060f}, {.0112f, s * .0060f}, {.0172f, s * .0348f}, {.0100f, s * .0348f}}; if (s < 0) std::reverse(c.begin(), c.end()); float wornBy = variant == 2 ? .0011f : variant == 1 ? .0005f : .0002f; Pen k = c0.at(0, 0, .0076f - wornBy * .5f); k.edgeW = .0004f; k.plate(c, .0096f - wornBy, .0024f); }
      Pen fp{&fine, {}, 0}; wrapTo(fp, ct, [](vec3 q) { return q; }, 1.f, .0019f); Rng tr(90 + variant); vec4 tear[7]; for (auto& t : tear) { float u = tr.f(), sgn = tr.p(.5f) ? 1.f : -1.f, side2 = tr.p(.5f) ? 0.f : .0072f; t = v4(lerp(.0040f, .0100f, u) + side2, sgn * lerp(.0060f, .0348f, u), .0120f - .0010f * tr.f(), tr.r(.0009f, .0023f)); }
      for (auto& q : fine.P) { float up = smoothstep(.0050f, .0100f, q.z); vec3 a = q; q.x += up * (.00042f * gnoise(a * 420.f + v3(variant * 3.f)) + .00018f * gnoise(a * 1100.f)); q.z += up * (.00050f * gnoise(a * 260.f + v3(5.f, variant * 2.f, 0)) - .00020f * fabsf(gnoise(a * 900.f))); for (auto& t : tear) { vec3 d = q - v3(t.x, t.y, t.z); float l = length(d), Rr = t.w * (1 + .35f * gnoise(a * 700.f)); if (l < Rr) q = v3(t.x, t.y, t.z) + d * (Rr / fmaxf2(l, 1e-5f)) * .97f - v3(0, 0, .0008f); } } fine.renormal(46); g.mesh(fine); }
    for (int s = -1; s <= 1; s += 2) g.at(p * .5f + .0055f, s * .0110f, .0050f).box(.0034f, .0090f, .0030f, .0008f);
    // rubbing pales the rubber gradually: strongest on the crown of each cleat, fading down its flanks (the shader breaks it up)
    { Mesh& lm = sc.meshes[id]; for (size_t i = 0; i < lm.P.size(); i++) { vec3 q = lm.P[i]; if (q.z > .0060f) lm.A[i].x = fmaxf2(lm.A[i].x * .8f, 1.00f * smoothstep(.0085f, .0118f, q.z) + .12f * smoothstep(.020f, .034f, fabsf(q.y))); } }
    mudPatch(g.at(p * .5f, 0, .0041f), p * .98f, .066f, .0007f, .40f, 5 + variant * 9, M.mud, 20, 60); crumbs(g, T(p * .5f, 0, .0041f), .016f, .060f, 10, .0008f, 93 + variant);
    if (variant > 0) { mudPatch(g.at(p * .5f, 0, .0042f), p * .96f, .058f, variant == 2 ? .0022f : .0013f, variant == 2 ? .60f : .46f, 11 + variant * 5, M.mud, 22, 52); auto crumb = [&](float x, float y, float w, float h, int n, float r, uint32_t sd) { crumbs(g, T(x, y, .0041f), w, h, n, r, sd); };
        for (int s = -1; s <= 1; s += 2) { crumb(.0040f, s * .0170f, .0040f, .0220f, variant == 2 ? 15 : 7, .0012f, 61 + variant * 4 + s); crumb(.0170f, s * .0140f, .0040f, .0200f, variant == 2 ? 13 : 6, .0010f, 71 + variant * 4 + s); } crumb(p * .5f, 0, .0120f, .0100f, variant == 2 ? 14 : 5, .0013f, 81 + variant); }
    // guide horn between the dual wheels
    { Poly t = {{-.0066f, 0}, {.0066f, 0}, {.0032f, .0088f}, {-.0032f, .0088f}}; g.at(T(p * .5f, 0, -.0028f) * Rx(-90)).plate(t, .0070f, .0012f); }
    return id;
}
int sprocketMesh(Scene& sc, const Mats& M) {   // axis Z = outboard; two toothed rings on a hub with a bolted cap
    int id = sc.mesh("bot_sprocket"); Pen g = sc.pen(id, M_STEEL_DARK); float R = belt().rs; Poly o; for (int i = 0; i < TEETH; i++) { float a = TAU * i / TEETH, st = TAU / TEETH; auto P = [&](float da, float r) { o.push_back(v2(cosf(a + da), sinf(a + da)) * r); }; P(-.30f * st, R - .0062f); P(-.19f * st, R - .0045f); P(-.11f * st, R + .0008f); P(-.055f * st, R + .0024f); P(.055f * st, R + .0024f); P(.11f * st, R + .0008f); P(.19f * st, R - .0045f); P(.30f * st, R - .0062f); P(.40f * st, R - .0070f); P(.5f * st, R - .0073f); P(.60f * st, R - .0070f); }
    std::vector<Poly> holes; for (int i = 0; i < 5; i++) { Poly h; for (int k = 0; k <= 6; k++) { float a = (i * 72 + 12 + k * 8.f) * DEG; h.push_back(v2(cosf(a), sinf(a)) * .0355f); } for (int k = 6; k >= 0; k--) { float a = (i * 72 + 15 + k * 7.f) * DEG; h.push_back(v2(cosf(a), sinf(a)) * .0245f); } holes.push_back(h); }
    for (int s = -1; s <= 1; s += 2) g.at(0, 0, s * .0195f).plate(o, .0060f, .0009f, holes);
    g.mt(M_ALU_DARK).lathe({{.0140f, -.030f}, {.0200f, -.030f}, {.0205f, -.023f}, {.0150f, -.014f}, {.0150f, .014f}, {.0205f, .0225f}, {.0205f, .0275f}, {.0170f, .0295f}}, .0012f, 56);
    g.mt(M.yellow).lathe({{.0178f, .0270f}, {.0178f, .0310f}, {.0135f, .0345f}, {0, .0352f}}, .0014f, 56); boltsCircle(g.at(0, 0, .0226f), .0222f, 5, .0030f, F_HEX, -1, 48); g.mt(M_STEEL).at(0, 0, .0350f).cyl(.0034f, .0020f, .0006f, 6); g.mt(M_INK_BLACK).at(0, .0082f, .0330f).at(Rx(-18)).face(rrect(.0018f, .0050f, 0));
    return id;
}
int idlerMesh(Scene& sc, const Mats& M) {      // spoked front idler, dual rims
    int id = sc.mesh("bot_idler"); Pen g = sc.pen(id, M_ALU_DARK); float R = IDLER.r;
    for (int s = -1; s <= 1; s += 2) { Pen k = g.at(0, 0, s * .0200f); k.mt(M_RUBBER_BLACK).ring(R, R - .0060f, .0190f, .0016f, 72); k.mt(M.whiteLow).ring(R - .0058f, R - .0105f, .0175f, .0010f, 72); for (int i = 0; i < 6; i++) k.mt(M.whiteLow).at(Rz(i * 60.f + 8) * T(.0225f, 0, 0)).box(.0300f, .0070f, .0070f, .0016f); }
    g.mt(M_ALU_DARK).lathe({{.0060f, -.031f}, {.0125f, -.031f}, {.0125f, .0290f}, {.0100f, .0315f}, {0, .0315f}}, .0014f, 48); g.mt(M_STEEL).at(0, 0, .0318f).plate(ngon(.0062f, 6), .0040f, .0008f); g.mt(M_STEEL_DARK).at(0, 0, .0316f).ring(.0086f, .0040f, .0010f, .0003f, 28);
    enamel(sc.meshes[id], M, [R](vec3 p, vec3 n) { float r = length(v2(p.x, p.y)), a = soft(p, 55.f, 2.f), b = soft(p, 130.f, 5.f); return .85f * expf(-fmaxf2(0.f, R - .0060f - r) / .0045f) * (.45f + .8f * a) + .70f * expf(-fmaxf2(0.f, r - .0125f) / .0045f) * (.4f + .8f * b) + .34f * a * b + .10f; }, [](vec3 p) { return .9f * smoothstep(-.1f, .4f, gnoise(p * 60.f)); }, .005f);
    return id;
}
int roadWheelMesh(Scene& sc, int alu) {
    int id = sc.mesh("bot_roadwheel"); Pen g = sc.pen(id, M_ALU_DARK); float R = ROAD[0].r;
    for (int s = -1; s <= 1; s += 2) { Pen k = g.at(s > 0 ? T(0, 0, .0200f) : T(0, 0, -.0200f) * Rx(180)); k.mt(M_RUBBER_BLACK).ring(R, R - .0070f, .0185f, .0018f, 64); k.mt(alu).lathe({{0, -.004f}, {.0100f, -.004f}, {.0125f, .0000f}, {.0210f, .0010f}, {.0240f, .0080f}, {R - .0068f, .0085f}, {R - .0068f, -.0080f}}, .0010f, 64); Pen b = k.at(0, 0, .0008f); (void)b; for (int i = 0; i < 6; i++) k.mt(M_PLASTIC_BLACK).at(Rz(i * 60.f) * T(.0170f, 0, .0009f)).at(0, 0, .0001f).cyl(.0030f, .0016f, .0003f, 16); }
    g.mt(M_ALU_DARK).cyl(.0085f, .046f, .0008f, 32); g.mt(M_STEEL_DARK).at(0, 0, .0225f).lathe({{.0095f, -.006f}, {.0095f, .0030f}, {.0075f, .0050f}, {0, .0052f}}, .0009f, 36); g.mt(M_STEEL).at(0, 0, .0282f).plate(ngon(.0045f, 6, 20), .0026f, .0006f);
    return id;
}
int rollerMesh(Scene& sc) { int id = sc.mesh("bot_roller"); Pen g = sc.pen(id, M_RUBBER_BLACK); for (int s = -1; s <= 1; s += 2) g.at(0, 0, s * .0195f).ring(ROLLER.r, .0070f, .0170f, .0014f, 40); g.mt(M_STEEL).cyl(.0070f, .0600f, .0008f, 28); g.mt(M_STEEL_DARK).at(0, 0, .0310f).plate(ngon(.0055f, 6), .0030f, .0006f); return id; }

// Bearing block that ties a cross tube to the tub: waisted casting, four bolts, ribs, bearing cap with a grease nipple. Local z = outboard; the finished face looks inboard.
static void pivotBlock(const Pen& g, const Mats& M, int e) {
    std::vector<vec2> c = {{-.0230f, -.0165f}, {-.0110f, -.0165f}, {-.0060f, -.0190f}, {.0060f, -.0190f}, {.0110f, -.0165f}, {.0230f, -.0165f}, {.0230f, -.0070f}, {.0190f, 0}, {.0230f, .0070f}, {.0230f, .0165f}, {.0110f, .0165f}, {.0060f, .0190f}, {-.0060f, .0190f}, {-.0110f, .0165f}, {-.0230f, .0165f}, {-.0230f, .0070f}, {-.0190f, 0}, {-.0230f, -.0070f}}; Path q = fillet(to3(c), .0036f, 5, true); Poly o; for (auto v : q) if (o.empty() || length(o.back() - v2(v.x, v.y)) > 1e-5f) o.push_back({v.x, v.y});
    g.mt(M.aluD).plate(o, .0060f, .0012f); Pen in = g.at(T(0, 0, -.0030f) * Rx(180)); in.mt(M.aluD).lathe({{.0140f, -.001f}, {.0140f, .0050f}, {.0125f, .0066f}, {.0098f, .0066f}}, .0009f, 48); in.mt(M_ALU_DARK).lathe({{.0100f, .0040f}, {.0100f, .0080f}, {.0086f, .0092f}, {0, .0096f}}, .0008f, 44); boltsCircle(in.at(0, 0, .0086f), .0064f, 3, .0014f, F_SOCKET, -1, 20); in.mt(M_BRASS).at(0, 0, .0090f).lathe({{.0017f, 0}, {.0017f, .0014f}, {.0009f, .0020f}, {.0013f, .0028f}, {0, .0032f}}, .0002f, 16);
    for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f; boltHex(in.at(sx * .0182f, sy * .0116f, 0), .0030f); in.mt(M.aluD).bar({sx * .0092f, sy * .0066f, .0012f}, {sx * .0148f, sy * .0098f, .0008f}, .0024f, .0040f, .0006f); } in.mt(M.inkB).at(0, -.0165f, 0).text(e < 0 ? "A" : "B", .0032f, 0, .16f); mudPatch(in.at(0, .0140f, .0004f), .036f, .010f, .0026f, .46f, 70 + e, M.mud, 30, 14);
}
// Static frame of one track unit, robot space. side +1 left, -1 right.
int trackFrameMesh(Scene& sc, const Mats& M, int side) {
    int id = sc.mesh(side > 0 ? "bot_frame_l" : "bot_frame_r"); Pen g = sc.pen(id, M.frame); Pen k = lat(g, 0, side * TY, 0, side);   // local x = -/+X, y up, z outboard
    float d = side > 0 ? -1.f : 1.f; auto X = [&](float x) { return d * x; };
    // main beam between the wheel pairs, carried from the tub on two cross tubes
    { Poly o = {{-.150f, .078f}, {.150f, .078f}, {.172f, .090f}, {.172f, .104f}, {.150f, .1105f}, {-.150f, .1105f}, {-.172f, .104f}, {-.172f, .090f}}; std::vector<Poly> h; for (int i = 0; i < 4; i++) h.push_back(movePoly(slot(.040f, .014f, 8), {-.099f + i * .066f, .0955f})); if (side > 0) for (auto& q : o) q.x = -q.x; if (side > 0) std::reverse(o.begin(), o.end()); k.mt(M.frame).at(0, 0, .0f).plate(o, .0100f, .0016f, h); k.mt(M.frame).at(0, 0, .0315f).plate(movePoly(rrect(.270f, .0220f, .006f), {0, .0950f}), .0036f, .0010f, {movePoly(slot(.034f, .009f, 8), {-.080f, .0950f}), movePoly(slot(.034f, .009f, 8), {.080f, .0950f})}); }
    for (int e = -1; e <= 1; e += 2) { k.mt(M_ALU_DARK).at(e * .058f, .0945f, -.0080f).cyl(.0095f, .0880f, .0010f, 32); k.mt(M_ALU_DARK).at(e * .058f, .0945f, .0335f).cyl(.0125f, .0030f, .0008f, 32); boltHex(k.at(e * .058f, .0945f, .0348f), .0052f); pivotBlock(k.at(e * .058f, .0945f, -.0465f), M, e); }
    // trailing suspension arms with rubber torsion hubs
    for (int i = 0; i < 3; i++) { float wx = X(ROAD[i].x), hx = X(ROAD[i].x + .0300f), hz = .0870f, wz = ROAD[i].z; Pen a = k.at(0, 0, .0350f); vec2 A = {hx, hz}, B = {wx, wz}, dd = normalize(B - A), nn = {-dd.y, dd.x}; Poly o; for (int q = 0; q <= 10; q++) { float t = lerp(-90, 90, q / 10.f) * DEG; o.push_back(B + (dd * cosf(t) + nn * sinf(t)) * .0088f); } for (int q = 0; q <= 10; q++) { float t = lerp(90, 270, q / 10.f) * DEG; o.push_back(A + (dd * cosf(t) + nn * sinf(t)) * .0110f); } a.mt(M.aluD).plate(o, .0052f, .0012f); a.mt(M_RUBBER_BLACK).at(hx, hz, .0032f).ring(.0088f, .0046f, .0014f, .0004f, 32); boltHex(a.at(hx, hz, .0030f), .0042f); a.mt(M_STEEL).at(wx, wz, -.0030f).cyl(.0040f, .0140f, .0005f, 18); a.mt(M_STEEL_DARK).at(wx, wz, .0030f).plate(ngon(.0062f, 6, 13.f * i), .0030f, .0006f);
        k.mt(M.frame).at(hx, hz, .0170f).cyl(.0100f, .0300f, .0010f, 32); Pen st = k.at(hx + (hx - wx) * .35f, hz + .0f, .0350f); (void)st; }
    // idler tensioner: slotted guide, fork, threaded rod, spring and lock nuts
    { float ix = X(IDLER.x), iz = IDLER.z; float q = X(1.f); Pen t = k.at(0, 0, 0); t.mt(M_ALU).at(ix - q * .046f, iz, .0f).box(.050f, .016f, .0105f, .0018f); t.mt(M_STEEL).at(T(ix - q * .058f, iz, .0125f) * Ry(90)).cyl(.0028f, .060f, .0004f, 18); springCoil(t.at(T(ix - q * .058f, iz, .0125f) * Ry(q * 90.f) * T(0, 0, -.020f)), .0056f, .0012f, .026f, 6.f, M_STEEL_DARK); for (int n = 0; n < 2; n++) t.mt(M_STEEL).at(T(ix - q * (.079f + n * .0045f), iz, .0125f) * Ry(90)).plate(ngon(.0056f, 6, n * 17.f), .0036f, .0005f); t.mt(M_ALU_DARK).at(ix - q * .034f, iz, .0125f).box(.0060f, .0170f, .0150f, .0014f);
      t.mt(M_STEEL).at(ix, iz, 0).cyl(.0058f, .066f, .0006f, 24); }
    // drive: final-drive case behind the sprocket, motor can reaching into the tub, sealed cable
    { float sx = X(SPR.x), sz = SPR.y; k.mt(M.frame).at(sx, sz, -.0330f).lathe({{0, -.0180f}, {.0285f, -.0180f}, {.0300f, -.0160f}, {.0300f, .0010f}, {.0255f, .0040f}, {.0150f, .0040f}}, .0014f, 56); { Pen m = k.at(T(sx, sz, -.0510f) * Rx(180)); m.mt(M_STEEL_DARK).lathe({{.0232f, -.001f}, {.0232f, .0030f}, {.0215f, .0044f}, {0, .0044f}}, .0008f, 48); boltsCircle(m, .0264f, 6, .0024f, F_SOCKET, -1, 24); for (int i = 0; i < 5; i++) m.mt(M_STEEL_DARK).at(0, -.0110f + i * .0055f, .0050f).box(.0300f - fabsf(i - 2.f) * .0050f, .0014f, .0022f, .0005f); m.mt(M_ALU_BRUSHED).at(.0f, .0165f, .0046f).plate(rrect(.0160f, .0052f, .0010f), .0008f, .0002f); m.mt(M.inkB).at(0, .0165f, .0050f).text("DRIVE 28 V", .0020f, 0, .16f); } boltsCircle(k.at(sx, sz, .0016f - .0330f), .0275f, 6, .0024f, F_SOCKET, -1, 10); { // cast torque arm from the final drive to the tub: tapered web, ribs, bolted boss
            float q = sx > 0 ? -1.f : 1.f; std::vector<vec2> c = {{-.0120f, -.0220f}, {.0440f, -.0130f}, {.0620f, -.0130f}, {.0620f, .0130f}, {.0440f, .0130f}, {-.0120f, .0220f}}; for (auto& v : c) v = v2(sx + q * v.x, .0955f + v.y); if (q < 0) std::reverse(c.begin(), c.end()); Path pp = fillet(to3(c), .0060f, 6, true); Poly o; for (auto v : pp) if (o.empty() || length(o.back() - v2(v.x, v.y)) > 1e-5f) o.push_back({v.x, v.y}); k.mt(M.aluD).at(0, 0, -.0370f).plate(o, .0070f, .0014f); Pen in = k.at(T(0, 0, -.0405f) * Rx(180)); for (int r = -1; r <= 1; r += 2) in.mt(M.aluD).bar({sx + q * .0300f, -.0955f + r * .0135f, .0010f}, {sx + q * .0560f, -.0955f + r * .0085f, .0010f}, .0030f, .0040f, .0008f);
            for (int r = -1; r <= 1; r += 2) boltHex(in.at(sx + q * .0560f, -.0955f + r * .0038f, .0004f), .0028f); } }
    // return roller bracket
    k.mt(M_ALU).at(X(ROLLER.x), .1190f, .0f).box(.012f, .024f, .0080f, .0016f);
    // mud: smeared along the beam's upper face, caked at the arm hubs, thrown up the beam sides from the lower run
    for (int i = 0; i < 4; i++) mudPatch(g.at(-.112f + i * .072f + .006f * (i & 1), side * TY, .1103f), .070f, .0096f, .0052f - .0007f * (i % 3), .50f + .05f * (i % 2), 40 + i + side, M.mud, 70, 12); crumbs(g, T(0, side * TY, .1106f), .24f, .006f, 8, .0022f, 40 + side);
    for (int f = -1; f <= 1; f += 2) { Pen b = k.at(f > 0 ? T(0, 0, .0052f) : T(0, 0, -.0052f) * Ry(180)); for (int i = 0; i < 5; i++) spray(b.at(0, 0, .0002f), {-.130f + i * .062f, .0800f}, 80.f + 9 * (i % 3), .028f, 36, 30, .0013f, 300 + i + 9 * f + side, M.mud); mudPatch(b.at(-.090f + .05f * f, .0822f, -.0004f), .110f, .0085f, .0026f, .42f, 47 + f + side, M.mud, 80, 10); }
    return id;
}
int statusMesh(Scene& sc) {   // the lit segments of the status bar: seven green, one amber, one dead
    int id = sc.mesh("bot_status"); Pen g = sc.pen(id, M_LED_GREEN); Pen f = g.at(sideF(0, .058f, -.0023f)); for (int i = 0; i < 8; i++) f.mt(i == 6 ? M_LED_OFF : i == 7 ? M_LED_AMBER : M_LED_GREEN).at(-.0474f + i * .01355f, 0, 0).plate(rrect(.0112f, .0098f, .0014f), .0012f, .0004f); return id;
}
}  // namespace bot

// ================================================================ reference poses (degrees), nozzle height for a base on the floor
extern const float BOT_REST[5]   = {10, 83, -33.9f, 221.1f, 0};  // stowed: upper arm upright beside the head, forearm down behind it, wrist in the deck cradle, open hand turned up and back
extern const float BOT_MIST_L[5] = {90, 86, 156, 168, 0};       // nozzle ~1.05 m up on its left (+Y), spraying slightly upwards at a shelf 1.0-1.3 m high
extern const float BOT_MIST_R[5] = {-90, 86, 156, 168, 0};      // the same on its right (-Y)
extern const float BOT_PAUSE_L[5] = {90, 92, 142, 179, 0};      // spray stopped, hand level: for the look at the camera
extern const float BOT_LOW[5]    = {-42, 122, 82, 146, 0};      // arm lowered ahead and to its right, hand near the floor

// Greenhouse shot: robot at (4.35, .02), body turned to 206 degrees so it faces the visitor three-quarter with its right side to the +Y rack.
// The arm then works in the picture plane: swan-neck over the rail, nozzle just in front of the +Y foliage, clear of the head.
extern const float BOT_TEND_BASE = 206.f;
extern const float BOT_TEND[5]      = {-114, 104, 172, 205, 0};
extern const float BOT_TEND_LOOK[5] = {-104, 92, 146, 184, 0};
extern const float BOT_TEND_HEAD[2] = {-68, 16}, BOT_TEND_LOOK_HEAD[2] = {-21, 30};   // yaw, pitch

// ================================================================ rig
using namespace bot;
enum { R_BODY = 0, R_TANK, R_CHASSIS, R_FRAME_L, R_FRAME_R, R_STATUS, R_NECK, R_HEAD, R_LID_L, R_LID_R, R_EYE_L, R_EYE_R, R_TURRET, R_UPPER, R_FORE, R_WRIST, R_HAND, R_FING_A, R_FING_B, R_DRESS, R_SPR_L, R_SPR_R, R_IDL_L, R_IDL_R, R_ROAD, R_ROLL_L = R_ROAD + 6, R_ROLL_R, R_LINKS };
static std::map<const Scene*, std::array<float, 8>> g_dressPose; static std::map<const Scene*, int> g_hoseMat;

RobotRig buildRobot(Scene& sc) {
    Mats M = mats(sc); RobotRig r; int k = 0; auto add = [&](int mesh, const char* n) { int i = sc.add(mesh, Xf{}, 3.1f + 1.7f * k++, n); sc.inst[i].tint = 0; r.parts.push_back(i); return i; };
    add(bodyMesh(sc, M), "bot_body"); add(tankMesh(sc, M), "bot_tank"); add(chassisMesh(sc, M), "bot_chassis"); add(trackFrameMesh(sc, M, 1), "bot_frame_l"); add(trackFrameMesh(sc, M, -1), "bot_frame_r"); add(statusMesh(sc), "bot_status");
    add(neckMesh(sc, M), "bot_neck"); add(headMesh(sc, M), "bot_head"); add(lidMesh(sc, M, 1), "bot_lid_l"); add(lidMesh(sc, M, -1), "bot_lid_r"); int e = eyeMesh(sc, M); add(e, "bot_eye_l"); add(e, "bot_eye_r");
    add(turretMesh(sc, M), "bot_turret"); add(upperMesh(sc, M), "bot_upper"); add(foreMesh(sc, M), "bot_fore"); add(wristMesh(sc, M), "bot_wrist"); add(handMesh(sc, M), "bot_hand"); int f = fingerMesh(sc, M); add(f, "bot_finger_a"); add(f, "bot_finger_b"); add(sc.mesh("bot_dress"), "bot_dress");
    int sp = sprocketMesh(sc, M), id = idlerMesh(sc, M), rw = roadWheelMesh(sc, M.aluD), ro = rollerMesh(sc), li[3] = {linkMesh(sc, M, 0), linkMesh(sc, M, 1), linkMesh(sc, M, 2)}; add(sp, "bot_sprocket_l"); add(sp, "bot_sprocket_r"); add(id, "bot_idler_l"); add(id, "bot_idler_r"); for (int i = 0; i < 6; i++) add(rw, ""); add(ro, "bot_roller_l"); add(ro, "bot_roller_r");
    for (int i = 0; i < 2 * belt().n; i++) { int q = add(li[hashf(i, 17u) < .22f ? 0 : hashf(i, 17u) < .62f ? 1 : 2], ""); sc.inst[q].tint = hashf(i, 91u) * 2 - 1; }
    sc.inst[r.parts[R_BODY]].seed = sc.inst[r.parts[R_TANK]].seed = sc.inst[r.parts[R_CHASSIS]].seed = 6.9f;   // same wear as in the robot/body view
    g_dressPose.erase(&sc); g_hoseMat[&sc] = M.hose; poseRobot(sc, r, {}); return r;
}

void poseRobot(Scene& sc, RobotRig& r, const RobotPose& p) {
    auto X = [&](int i) -> Xf& { return sc.inst[r.parts[i]].xf; }; const Xf& B = p.base;
    for (int i = R_BODY; i <= R_STATUS; i++) X(i) = B;
    // head and arm: forward kinematics in robot space
    ArmFrames f; const float* q = p.arm; if (q[0] == 0 && q[1] == 0 && q[2] == 0 && q[3] == 0 && q[4] == 0) q = BOT_REST;   // an unset arm is a stowed arm
     float a1 = 180 - q[1];
    f.neck = T(NX, 0, DECK) * Rz(p.headYaw); f.head = f.neck * T(0, 0, ZP) * Ry(-p.headPitch);
    f.turret = T(AX, AY, DECK) * Rz(q[0]); f.upper = f.turret * T(0, 0, ZS) * Ry(-a1); f.fore = f.upper * T(L1, 0, 0) * Ry(180 - (q[1] < 40 ? fmaxf2(q[2], FOLD) : q[2])); f.wrist = f.fore * T(L2, 0, 0) * Ry(q[3] - W0); f.hand = f.wrist * T(WX, YF, 0) * Rx(q[4]);
    X(R_NECK) = B * f.neck; X(R_HEAD) = B * f.head; X(R_TURRET) = B * f.turret; X(R_UPPER) = B * f.upper; X(R_FORE) = B * f.fore; X(R_WRIST) = B * f.wrist; X(R_HAND) = B * f.hand;
    float lid = p.eye >= 1 ? -8.f * fminf2(1.f, (p.eye - 1) / .3f) : 58.f * powf(1 - fmaxf2(0.f, p.eye), .8f);
    for (int s = 0; s < 2; s++) { Xf e = B * f.head * T(EYE.x, s ? -EYE.y : EYE.y, EYE.z); X(R_LID_L + s) = e * Ry(lid + (s ? 2.5f : 0.f)); X(R_EYE_L + s) = e; sc.inst[r.parts[R_EYE_L + s]].emit = p.eye * (s ? .62f : 1.f); }
    float open = lerp(13.f, -9.f, saturate(p.grip)); X(R_FING_A) = B * f.hand * T(.0720f, 0, 0) * T(0, 0, .0125f) * Ry(-open); X(R_FING_B) = B * f.hand * T(.0720f, 0, 0) * Rx(180) * T(0, 0, .0125f) * Ry(-open);
    r.nozzle = (B * f.hand).pt(NOZZLE);
    // flexible hose and cable loops: rebuilt only when a joint moved
    X(R_DRESS) = B; std::array<float, 8> key = {p.headYaw, p.headPitch, q[0], q[1], q[2], q[3], q[4], 1.f}; auto it = g_dressPose.find(&sc);
    if (it == g_dressPose.end() || it->second != key) { int m = sc.inst[r.parts[R_DRESS]].mesh; dress(sc.meshes[m], f, g_hoseMat.count(&sc) ? g_hoseMat[&sc] : (int)M_CABLE_BLUE); sc.touch(m); g_dressPose[&sc] = key; }
    // running gear
    const Belt& b = belt(); std::vector<vec2> pin(b.n + 1); for (int i = 0; i <= b.n; i++) pin[i] = b.at(i * b.p + p.track);
    float spr = (b.thSpr - (.5f * b.p - b.sSpr + p.track) / b.rs) / DEG;   // tooth at a link centre
    for (int s = 0; s < 2; s++) {
        float y = s ? -TY : TY; Xf ax = Rx(s ? 90.f : -90.f); auto place = [&](int i, float x, float z, float deg) { X(i) = B * T(x, y, z) * Ry(deg) * ax; };
        X(R_SPR_L + s) = B * T(SPR.x, y, SPR.y) * Ry(-spr) * ax; place(R_IDL_L + s, IDLER.x, IDLER.z, p.track / (IDLER.r + INNER) / DEG); for (int i = 0; i < 3; i++) place(R_ROAD + s * 3 + i, ROAD[i].x, ROAD[i].z, p.track / (ROAD[i].r + INNER) / DEG + i * 31.f + s * 50.f); place(R_ROLL_L + s, ROLLER.x, ROLLER.z, p.track / (ROLLER.r + INNER) / DEG);
        for (int i = 0; i < b.n; i++) { vec2 a = pin[i], c = pin[i + 1], d = normalize(c - a); vec3 x = {d.x, 0, d.y}, z = {-d.y, 0, d.x}; X(R_LINKS + s * b.n + i) = B * xf_cols(x, cross(z, x), z, {a.x, y, a.y}); }
    }
}

// ================================================================ registered views
static const float WEAR_SEED = 6.9f;   // picks where the shared paint shader puts its scuffs on casing and fenders
static void addAll(Scene& sc, std::initializer_list<int> ms) { for (int m : ms) { int i = sc.add(m, Xf{}, WEAR_SEED); sc.inst[i].tint = 0; } }
static void demoTrack(Scene& sc) {   // left track unit alone: buildRobot, then drop everything else
    RobotRig r = buildRobot(sc); RobotPose p; p.track = .013f; poseRobot(sc, r, p); std::vector<Inst> keep; int n = belt().n; for (int i = 0; i < (int)r.parts.size(); i++) { bool k = i == R_FRAME_L || i == R_SPR_L || i == R_IDL_L || (i >= R_ROAD && i < R_ROAD + 3) || i == R_ROLL_L || (i >= R_LINKS && i < R_LINKS + n); if (k) keep.push_back(sc.inst[r.parts[i]]); } sc.inst = keep; sc.names.clear();
}
static void demoBody(Scene& sc) { Mats M = mats(sc); addAll(sc, {bodyMesh(sc, M), tankMesh(sc, M), chassisMesh(sc, M), statusMesh(sc)}); }
static void posed(Scene& sc, RobotPose p) { RobotRig r = buildRobot(sc); poseRobot(sc, r, p); }
static void demoFull(Scene& sc) { posed(sc, {}); }
static void demoLook(Scene& sc) { RobotPose p; p.headYaw = -52; p.headPitch = 24; std::copy(BOT_PAUSE_L, BOT_PAUSE_L + 5, p.arm); p.track = .3f; p.eye = 1.05f; posed(sc, p); }
static void demoMist(Scene& sc) { RobotPose p; p.headYaw = 42; p.headPitch = 26; std::copy(BOT_MIST_L, BOT_MIST_L + 5, p.arm); p.track = .1f; p.grip = .3f; posed(sc, p); }
static void demoLow(Scene& sc) { RobotPose p; p.headYaw = -20; p.headPitch = -8; std::copy(BOT_LOW, BOT_LOW + 5, p.arm); p.eye = .7f; posed(sc, p); }
static void demoTend(Scene& sc) { RobotPose p; p.base = Rz(BOT_TEND_BASE); p.headYaw = BOT_TEND_HEAD[0]; p.headPitch = BOT_TEND_HEAD[1]; std::copy(BOT_TEND, BOT_TEND + 5, p.arm); p.track = .1f; posed(sc, p); }
static void demoTendLook(Scene& sc) { RobotPose p; p.base = Rz(BOT_TEND_BASE); p.headYaw = BOT_TEND_LOOK_HEAD[0]; p.headPitch = BOT_TEND_LOOK_HEAD[1]; std::copy(BOT_TEND_LOOK, BOT_TEND_LOOK + 5, p.arm); p.track = .1f; p.eye = 1.1f; posed(sc, p); }
REGISTER_ASSET("robot/pose_tend", demoTend)
REGISTER_ASSET("robot/pose_tend_look", demoTendLook)
REGISTER_ASSET("robot/track_unit", demoTrack)
REGISTER_ASSET("robot/body", demoBody)
REGISTER_ASSET("robot/full", demoFull)
REGISTER_ASSET("robot/pose_look", demoLook)
REGISTER_ASSET("robot/pose_mist", demoMist)
REGISTER_ASSET("robot/pose_low", demoLow)
static void demoBlink(Scene& sc) { RobotPose p; p.eye = .25f; p.headPitch = 8; p.headYaw = 10; p.track = .0071f; posed(sc, p); }
REGISTER_ASSET("robot/pose_drowsy", demoBlink)
