// Botanical building blocks shared by plants*.cpp. One sheet generator makes every leaf, petal and sepal.
//
// Leaf local frame: petiole starts at the origin and grows along +Y, +Z is the upper (adaxial) face, X is across.
// The blade is a grid whose rows run along the lateral veins (midrib -> margin) and whose columns run along the leaf, so vein relief
// and vein masks fall exactly on mesh lines, and teeth sit exactly at vein ends. Ruffles are functions of margin arc length.
#pragma once
#include <algorithm>
#include "modules.h"

namespace plants {

struct Outline {                       // right half of a blade outline, base -> tip, in units of the blade length
    std::vector<vec2> q; bool polar = false; std::vector<float> veins, vs;   // veins: fixed vein positions (lobe tips), else evenly spread; vs: their strengths (0 = just a tooth)
    vec2 at(float p) const { float f = saturate(p) * (q.size() - 1); int i = std::min((int)f, (int)q.size() - 2); return lerp(q[i], q[i + 1], f - i); }
};
Outline outline(const std::vector<vec2>& ctrl);                                     // spline through control points, last one on the axis
Outline outlineLobes(const std::vector<vec3>& c, float phiMax, const std::function<float(float)>& web);   // union of round lobes (distance, degrees from the tip, radius) over a web
Outline outlinePolar(const std::function<float(float)>& R, float phiMax);           // R(degrees from the tip direction)

struct Leaf {
    const Outline* o = nullptr; float L = .1f, W = 1.f; uint32_t seed = 1;
    int mat = M_LEAF_LETTUCE, ribMat = M_STEM_GREEN; int detail = 1;     // detail multiplies the tessellation (close-up board)
    int nv = 6, fill = 2, nw = 8;      // lateral veins per side, filler rows between veins, columns per half
    int fine = 0, band = 4;            // extra rows per gap that exist only in the outer `band` columns (smooth, frilled margins)
    float vw = .012f, v0 = .08f, v1 = .94f, veinM = .8f;                            // vein half width (fraction of the outline), range, mask strength
    float lift = .7f, gap = .08f, arc = .12f, ribw = .035f;                         // vein slope, blunt-tip gap, vein curvature, midrib mask width
    float pet = 0, petBend = 0, rp = .0022f, r0 = .0018f, r1 = .0004f, flat = 1.f, chan = 0;   // petiole length/bend, radii: petiole base, blade base, tip
    float b1 = 0, b2 = 0, sway = 0, twist = 0;                                      // midrib: bend (deg, + = towards the upper face), sideways, roll
    float keel = 0, arch0 = 0, arch1 = 0, roll = 0;                                 // cross-section: V angle, curvature at base / tip (deg), margin roll
    float und = 0, undN = 2.2f, rA = 0, rN = 4, rP = 2.5f, rT = .5f, r2 = .35f, r3 = .12f;     // undulation; margin ruffle: amplitude/L, waves per side, onset, omega folding, octaves
    float puff = 0, groove = 0, bump = 0, bumpN = 14;                               // quilting between veins, vein groove, savoy blisters
    float tooth = 0, toothFwd = .5f, dent = 0;                                                // serration size/L
    float pale = 0, paleT = .3f, dry = 0;                                           // pale base (mask), brown margin amount
    std::vector<vec3> holes;                                                        // x, y, radius in units of L
    bool rib = true; int ribN = 8; bool ribBlend = true;                            // rib: ridge grown out of the sheet's own underside; ribBlend: it fades into the blade colour
    bool frill = false; float round = 0, lobe = 0, shade = 0, lace = 0, laceN = 18, laceP = 9;                                            // frill: ruffles from noise at three scales (no fixed pitch); round: 1 = crenate teeth; lobe: rounded margin lobes that alternate up and down; lace: height/L of the dense small ruffle on the rim, laceN waves per side; shade: 0..1 darker (lower, inner leaves)
    float irr = .030f;                                                              // irregularity of the outline
};
struct Frames {                        // frames along petiole + midrib: X side, Y tangent, Z upper normal. t = 0 blade base, 1 tip
    std::vector<Xf> f; float t0 = 0, t1 = 1;
    Xf at(float t) const;
};
Frames leafFrames(const Leaf& l);
Frames leaf(const Pen& g, const Leaf& l);

Xf leafAt(vec3 pos, vec3 dir, vec3 up);                                             // leaf frame: Y = dir, Z as close to `up` as possible
Xf nodeAt(vec3 pos, vec3 axis, float az, float el);                                 // on a stem with direction `axis`: leaves at azimuth az, el degrees above perpendicular
// Tapered stem through a dense path; sq > 0 squares the section, node > 0 swells it at the given arc fractions
void stem(const Pen& g, const Path& p, float r0, float r1, int n = 10, float sq = 0, const std::vector<float>& nodes = {}, float swell = .25f);
Path arcPath(vec3 a, vec3 da, vec3 b, vec3 db, int n);                              // smooth cubic from a to b
struct Crowd { std::vector<vec4> s; float hit(vec3 c, float r) const { float h = 0; for (auto& q : s) { float d = length(v3(q.x, q.y, q.z) - c), w = q.w + r; if (d < w) h += (w - d) / r; } return h; } void put(vec3 c, float r) { s.push_back({c.x, c.y, c.z, r}); } };   // keeps blades from growing through each other
// Living stalk: fibres, uneven thickness, and a colour that runs from the material's `color` to its `color2` where mask(t) is 1
void stalkStem(const Pen& g, const Path& p, float r0, float r1, int n, uint32_t seed, float wob, const std::function<float(float)>& mask, const std::vector<float>& nodes = {}, float swell = .25f);
void hermite(const Pen& g, vec3 a, vec3 da, vec3 b, vec3 db, float r0, float r1, int n = 7, int seg = 9);    // thin curved stalk
Path wander(vec3 a, vec3 dir, float len, int n, float wob, vec3 pull, float pullK, Rng& r);                  // growing shoot: random walk that turns towards `pull`
vec3 pathAt(const Path& p, float t, vec3* tan = nullptr);                           // position and tangent at arc fraction t
void hairs(const Pen& g, const Path& p, float r0, float r1, int n, float len, uint32_t seed);

struct PM {                            // extra material variants
    int letIn, letMid, letYel, redLf, redMid, redIn, lettuce, basilLf, strawLf, vineLf, beanLf, beanNew, beanYel, dryLf, petalW, petalY, ribPale, ribRose, chardR, chardY, chardP, chardW, chardLf, chardLR, chardLY, chardLP, chardLW, ribGreen, basilNew, basilYel,
        strYel, seed, berryPink, berryPale, tomLf, tomYel, vineNew, vineYel, dill, fennel, chive, chiveFl, thyme, coriander, oregano, sepal, cord, twine, pepLf, pod, cuke, pollen,
        redRunner, bronze, letOld, chardOld, redOld, berryBlush, fruitDark, felt, feltWet, beanDk, beanLt, vineDk, vineLt, pepStem, pepStreak, pepStreakG, pepOrTurn, petalC, strawPet, tomStem, basilLt, basilDk, bark, bark1, bark2, seedDark, fenSheath, pepNew, tomNew, strawNew, gourdLf, chivePale, berryRed, tomRed, tomRedB, tomTurn, tomBreak, tomGreen, pepRed, pepTurn, pepOrange, pepGreen, cukeF, gourdF, gourdG, podF, basilStem, tomOrange, petalLilac, budGreen, barkGreen;
};
PM pm(Scene& sc);

void lettuce(Scene& sc, Pen g, int v);
void redLettuce(Scene& sc, Pen g, int v);
void chard(Scene& sc, Pen g, int v);
void basil(Scene& sc, Pen g, int v);
void herb(Scene& sc, Pen g, int v);
void strawberry(Scene& sc, Pen g, int v);
void pepper(Scene& sc, Pen g, int v);
void tomato(Scene& sc, Pen g, int v);
void fruitBody(const Pen& g, float len, float bend, int nu, int nv, const std::function<float(float, float)>& rad, float flat = 1.f);   // closed body along +Z, rad(t, angle)
void sepals(const Pen& g, int mat, int n, float L, float W, float up, float curl, float r0, Rng& r);
extern std::vector<Leaf>* g_capture;                                                 // when set, leaf() records its parameters (leaf close-up asset)
void petals5(const Pen& g, int mat, float R, float cup, int n, uint32_t seed, const Outline& o, float jitter = 1.f);   // corolla opening towards +Z
}
