// Shared modelling helpers of the station exterior (spine + habitat ring).
//
// Hull skins are built from individual raised panels laid on a "Surf": a map from (u,v) in metres to a frame whose z axis is the
// outward normal. Flat facets, cylinders and cones all use the same panel, stencil, hatch and window code.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "modules.h"

namespace ext {
using Surf = std::function<Xf(float u, float v)>;
Surf flatS(const Xf& f = {});                               // plane z=0 of f
Surf cylX(float R);                                         // axis X, u = x, v = arc length; use arcV() for angles
Surf coneX(float x0, float R0, float x1, float R1);         // u = distance along the slope from (x0,R0), v = arc length measured at R0
inline float arcV(float R, float deg) { return -deg * DEG * R; }   // angle from +Y towards +Z -> v on cylX/coneX. +v = "up" of a stencil on the -Y side
inline vec3 polar(float x, float R, float deg) { return {x, R * cosf(deg * DEG), R * sinf(deg * DEG)}; }
Xf radial(float x, float R, float deg);                     // frame on a cylinder about X: z outward, x along station X

struct SkinMap { float u0 = 0, u1 = 1, v0 = 0, v1 = 1; int mat = -1; };   // rectangle of a painted skin texture in surface coordinates
struct Panel {              // one skin plate; rectangle in (u,v), rounded corners, bevelled rim, fastened-down edges and a slight oil-can bulge
    float u0 = 0, u1 = 1, v0 = 0, v1 = 1;
    float z = 0, th = .035f, bev = .008f, r = .035f;
    float ta = 0, tb = 0, dent = .004f;
    uint32_t seed = 1; int mat = M_WHITE_EXT; const SkinMap* map = nullptr;   // map: the face takes its colour from a skin texture, the bevel keeps `mat`
    float h(float u, float v) const;                        // height of the outer face above the surface
    float w() const { return u1 - u0; }
    float d() const { return v1 - v0; }
    vec2 c() const { return {(u0 + u1) * .5f, (v0 + v1) * .5f}; }
};
void drawPanel(const Pen& g, const Surf& s, const Panel& p, float cell = .3f);
void panelStuds(const Pen& g, const Surf& s, const Panel& p, float pitch, float d, int mat = M_STEEL_DARK, float inset = .05f, int skip = 0);
// Paint on panels: polygons/text in (u,v) are clipped to every panel and follow its surface, so stencils break at the seams.
struct Paint { Mesh m; Pen pen() { Pen p; p.m = &m; return p; } };
void drawPaint(const Pen& g, const Surf& s, const std::vector<Panel>& ps, const Paint& a, int ink, float lift = .0025f, vec2 off = {0, 0});

// Soft weathering painted into a texture that covers a whole unrolled hull: tone per plate, dirt that gathers at seams, runs from fasteners and vents, soot, bleaching.
struct Skin2 {
    SkinMap map; int w, h, image; float ppm; std::vector<vec3> col; std::vector<float> dirt, soot; uint32_t seed;
    Skin2(Scene& sc, float u0, float u1, float v0, float v1, float pxPerM, uint32_t seed, vec3 base, float grime = .45f, float rough = .52f);
    void plate(float u0, float u1, float v0, float v1, vec3 c, float edge = .35f);                        // tone of one plate, grime along its rim
    void run(vec2 o, vec2 dir, float len, float width, float amt);                                          // stain that starts at o and fades along dir
    void spot(vec2 o, vec2 r, float amt, bool sooty = false);                                              // soft elliptical stain or burn
    void tone(const std::function<vec3(float u, float v, vec3 c)>& f);
    void finish(Scene& sc, float cloud = .22f, vec3 dirtCol = {.30f, .235f, .165f});
};
// ---- cheap large-scale parts
void bx(const Pen& g, vec3 size, float bevel = .004f);                                              // chamfered box, 44 triangles
inline void bx(const Pen& g, float x, float y, float z, float b = .004f) { bx(g, v3(x, y, z), b); }
void bbar(const Pen& g, vec3 a, vec3 b, float w, float h, float bev = .004f, vec3 up = {0, 0, 1});   // chamfered bar
void tb(const Pen& g, vec3 a, vec3 b, float r, int n = 8);                                            // open plain tube
void stud(const Pen& g, float d, int mat = M_STEEL_DARK);                                          // low-poly hex bolt head on z=0
void studs(const Pen& g, vec3 a, vec3 b, float pitch, float d, int mat = M_STEEL_DARK);              // row on z=0 plane
void studRing(const Pen& g, float R, int n, float d, int mat = M_STEEL_DARK, float a0 = 0);
void strut(const Pen& g, vec3 a, vec3 b, float r, int mat, bool forks = true);                       // tube with necked ends and clevis forks
void tieRod(const Pen& g, vec3 a, vec3 b, float r = .012f);                                           // tension rod with turnbuckle
void wireRun(const Pen& g, const Path& p, float r, int mat, int n = 7);                                // thin low-poly cable along spline points
void clampBlock(const Pen& g, float w, float h, float d);                                              // two-bolt pipe clamp saddle: pipe along X at height h
void bandClamp(const Pen& g, float R, float w, int mat = M_ALU);                                       // band with a T-bolt, axis Z
void flange(const Pen& g, float r, float R, float th, int n, int mat = M_ALU);                         // bolted pipe flange pair, axis Z
void bellows(const Pen& g, float r, float len, int n, int mat = M_STEEL);                              // axis Z, centred
void latticeMember(const Pen& g, vec3 a, vec3 b, vec3 up, float w, float h, float bay, float rl, float rd, int mat);   // box lattice boom between two points

void gland(const Pen& g, float r, int mat = M_ALU);                                                    // bolted collar where a pipe or cable of radius r goes through a plate, axis Z from z=0
void plug(const Pen& g, float r);                                                                      // light mil-style plug for repeated equipment, axis +Z, length ~4.4 r
void hugRun(const Pen& g, const Surf& s, const std::vector<vec2>& uv, float h, float r, int mat, float clip = .45f, bool ends = true);   // conduit hugging a surface at height h with saddles and end glands

// ---- openings
void windowUnit(const Pen& g, float w, float h, int glass, bool shutter = false, uint32_t seed = 1);   // recessed framed window on z=0
void eraHatch(const Pen& g, float R, const std::string& name, int paint, float turn = 0);                // EVA hatch: coaming, ribbed door, hinge arms, dogs, crank
void roundPort(const Pen& g, float R, int glass);                                                       // porthole with deadlight ring
void exposedBay(const Pen& g, const Surf& s, float u0, float u1, float v0, float v1, float depth, uint32_t seed, int primer, bool loose = true);   // what a missing panel shows
// Metallised film as it really creases: flat facets between sharp random folds (flat-shaded, irregular). v wraps. P gives the taut surface, amp the slack in metres.
void foilShell(const Pen& g, int nu, int nv, const std::function<vec3(float u, float v)>& P, const std::function<float(float u, float v)>& amp, uint32_t seed, float fine = .35f, bool wrap = true, int back = -1, float th = .0012f);   // back: material of the other side, th metres behind
// Film pulled tight along pin lines and standing off between them: long soft rolls, straight folds of mixed size, calm and busy areas. u, v in 0..1 over len metres.
struct Film {
    struct Seg { vec2 a, b; float w, amp; }; vec2 len; bool wrap; float loft, crease; uint32_t seed; std::function<float(float, float)> pin; std::vector<Seg> segs; std::vector<std::vector<int>> cell; int cu = 1, cv = 1;
    Film(vec2 len, float loft, float crease, uint32_t seed, bool wrap, std::function<float(float u, float v)> pin);   // pin: metres to the nearest band, seam or edge
    float crumple = 0; std::function<float(float u, float v)> extra;   // crumple: strength of the sharp faceted crinkle at two scales; extra: added height, for laps
    float h(float u, float v) const;
    void crisp(const Pen& g, int nu, int nv, const std::function<vec3(float, float)>& P, float soft = .30f) const;   // skin with hard folds
    void skin(const Pen& g, int nu, int nv, const std::function<vec3(float, float)>& P) const;
    void tape(const Pen& g, const std::function<vec3(float, float)>& P, vec2 a, vec2 b, float w, int n, float th = .003f) const;   // strip with thickness that follows the folds
};
void warpMesh(Mesh& m, const std::function<vec3(vec3)>& f);                                                // moves vertices and turns the normals with them
void honeycomb(const Pen& g, float x0, float x1, float y0, float y1, float cell, float z0, float z1, const std::function<bool(float x, float y)>& in, int mat);   // open hexagonal core
// Sandwich plate torn open: the thin painted face sheet is peeled back from the edge x=0 in sharp folds; honeycomb and inner sheet stay behind with a ragged edge
void tornFlap(const Pen& g, float w, float d, float lift, uint32_t seed, int paint, int inner);
void grapple(const Pen& g, const std::string& id);                                                       // grapple fixture with target

// ---- per-build context: exterior material variants and a mesh cache
struct Ctx {
    Scene& sc;
    int rw[4], rwNew, rwOld, torn, goldSheet, silverSheet, goldDull, silverDull, cell[4], grease, inkY, inkB, dim, silverFine, bw[3], film, ramp[10], heatM[12], ink, stain, sheath, kapton, heat[6], bell[3], rod;   // ring paint (narrow range), clean stencil ink, seam stains, jacketed cable, solar blanket, heat-graded paint, nozzle metal
    int white[5], old, repl, primer, win, ceramic, gold, silver, mliDark, radi, sooty, sheet, bare;
    std::map<std::string, int> cache;
    explicit Ctx(Scene& s);
    int mesh(const std::string& name, const std::function<void(Pen)>& f);       // cached
    int add(int m, const Xf& x, float seed, float tint = 0, const std::string& name = "");
};

// ---- second layer of hardware on a plain skin plate
enum Detail { D_COVER = 0, D_LOUVRE, D_BEADS, D_LIFT, D_SERVICE, D_HANDHOLD, D_SENSOR, D_COUNT };
void navLamp(Ctx& c, const Pen& g, float r = .045f);      // small guarded bulkhead lamp still burning, axis +Z
void litRoom(Ctx& c, const Pen& g, float w, float h, uint32_t seed, bool round = false);   // lit cabin seen through a window: back wall, side walls, lamp, silhouettes; z=0 at the glass backing
void panelDetail(Ctx& c, const Pen& g, const Surf& s, const Panel& p, int kind, uint32_t seed);
void seamStains(Ctx& c, const Pen& g, const Surf& s, const Panel& p, vec2 dir, uint32_t seed, int n);    // stains that start at the fasteners and run along dir

// ---- families (origin and orientation in the comments of the implementation)
constexpr int BOX_KINDS = 14;
int boxMesh(Ctx& c, int kind, int alt = 0);                       // equipment boxes on z=0, facing +Z
vec2 boxSize(int kind);                              // footprint
int tankMesh(Ctx& c, int kind);                      // 0 long gold MLI tank, 1 helium sphere pair, 2 white cryo tank; axis X, origin = tank centre
int trussBay(Ctx& c, int v);                         // main truss bay x 0..4, half-width TR
int trussFrame(Ctx& c);                              // closing frame at an open truss end, x = 0
int trussTray(Ctx& c, int v);                        // utility tray x 0..4 on z=0
int keelBay(Ctx& c, int v);                          // keel truss bay x 0..3
int railRun(Ctx& c);                                 // EVA translation rail + handrails, x 0..4, z=0
void buildAntennaDish(Ctx& c, const Xf& r, float az, float el, float seed);
void buildAntennaMast(Ctx& c, const Xf& r, float seed);
void buildWhips(Ctx& c, const Xf& r, float seed);
void buildThrusterPod(Ctx& c, const Xf& r, float seed);
void buildRadiator(Ctx& c, const Xf& r, uint32_t seed, int damage, float slew = 0);      // root at origin, deploys along +Y, width along X
void buildSolarWing(Ctx& c, const Xf& r, uint32_t seed);                 // root at origin, extends along +Y
void buildPowerModule(Ctx& c, const Xf& r);                              // station frame, x -34..-6
void buildCoreModules(Ctx& c, const Xf& r);                              // station frame, x 0..92
void spineImpl(Ctx& c, const Xf& r);
void ringImpl(Ctx& c, const Xf& r);
constexpr float TR = 1.8f;                            // main truss half-width (longeron centre)
}  // namespace ext
