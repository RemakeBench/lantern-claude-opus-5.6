// Greenhouse module internals shared by greenhouse*.cpp and cupola.cpp. Side-local frame of the racks: origin on the aisle
// centre line at floor level in the middle of a bay, +Y = away from the aisle, +Z up. sideXf() turns it to the left or right row.
#pragma once
#include "modules.h"
namespace gh {
constexpr float BX0 = 1.40f, BW = 1.25f;            // first bay starts at x = 1.40, six bays of 1.25 m end at 8.90
constexpr int NB = 6, NT = 4;
constexpr float YF = .66f, YB = 1.48f;              // front and back uprights
constexpr float GY[3] = {.765f, 1.065f, 1.365f};    // three gutters per tier
inline float tierZ(int t) { return .26f + .54f * t; }   // top of the gutter lids; t = 4 is the lamp rail above the top tier
inline float bayX(int b) { return BX0 + BW * (b + .5f); }
inline Xf sideXf(float x, bool right) { return right ? T(x, 0, 0) * Rz(180) : T(x, 0, 0); }
struct GM { int pebble, deck, deckDark, stain, film, liquid, nutrient, algae, pvc, pipeBlue, pipeGreen, wetSteel, label, galv, padVinyl, foam, saltInk, algaeInk, scuffInk, tankSteel, toolSteel, clearLiq[2], fog, anod, pipeBlack, wallCream, wallSage, scrapeInk, dustInk, crateGreen, crateGrey, redLeaf, plug, algaeSoft[3], mist, padLight, ringGrey, soil, seedLf[8], succ[4], rock[4], domeFog, domeRim, deckWet, peat, cloth, bottle[3]; };
GM gmats(Scene& sc);
// ---- helpers
Prof rectProf(float w, float h, float bevel);
Prof tslot(float w);
void ext(const Pen& g, vec3 a, vec3 b, const Prof& p, vec3 up = {0, 0, 1});
void cornerBracket(const Pen& g, float s, float w);     // legs along +X and +Y from the origin, width along Z
float handText(const Pen& g, const std::string& s, float cap, uint32_t seed, int ink, int align = 0, float weight = .15f, float R = 0);   // R > 0: wrapped on a cylinder whose axis is local Y
float labelText(const Pen& g, const std::string& s, float cap, uint32_t seed, int ink, int align = 0, float weight = .15f, float R = 0);   // printed capitals set by hand: clear letters, a little uneven
void ballValve(const Pen& g, float r, float turn, int handleMat);   // pipe axis X, handle on +Z
void tag(const Pen& g, const std::string& a, const std::string& b, uint32_t seed);     // stake label; spike goes down from z = 0, face towards -Y
void band(const Pen& g, const Path& p, float width, float thick, int mat, vec3 axis);     // webbing or steel band along p, width along `axis`
void blotch(const Pen& g, float r, float ry, uint32_t seed, int ink);                    // irregular printed stain on z = 0, faces +Z
void trackPrint(const Pen& g, float x0, float x1, float w, uint32_t seed, int ink, float keep = .8f);   // cleat marks of the tender's track along X, centred on y = 0
void scrapes(const Pen& g, float L, float spread, int n, uint32_t seed, int ink);          // one real scrape: a bundle of fine tapering parallel scratches along X
float textWrap(const Pen& g, const std::string& s, float cap, float R, int align = 0, float weight = .16f, float lift = .0007f);   // text round a cylinder of radius R, axis local Y, finely subdivided
void leafSolid(const Pen& g, float L, float W, float droop, float cup, float th, const std::function<float(float)>& shape, float wave, int seed, int nu = 16, int nv = 22);   // leaf with two skins; +Y tip, +Z upper side
void strayLeaf(const Pen& g, int kind, uint32_t seed);     // one shed leaf with petiole, lying in XY, 3-7 cm
void softRing(const Pen& g, const GM& m, float r0, float r1, uint32_t seed);              // algae collar that thins outwards in three washes
void ringStain(const Pen& g, float r0, float r1, uint32_t seed, int ink);                // ragged ring stain
// ---- rack
int ladderMesh(Scene& sc, const GM& m, bool endPanel, int variant = 0);
int bayMesh(Scene& sc, const GM& m, int tierMask, uint32_t seed, bool mirror = false);
int gutterMesh(Scene& sc, const GM& m, int sites, int variant);
int fixtureMesh(Scene& sc, const GM& m, int variant);
int diffuserMesh(Scene& sc);
int gutterEnd(Scene& sc, const GM& m);       // moulded drain cap for an open gutter end; origin at the bay line, gutter centre, lid top; faces -X
int gutterLoop(Scene& sc, const GM& m);      // hose from one drain cap to the next (30 cm apart along Y)
int backPanels(Scene& sc, const GM& m, int variant);      // rigid dressed backing of a bay, four panels high
void drips(const Pen& g, float W, float L, int n, uint32_t seed, int ink);     // thin run marks from y = 0 down to -Y, spread over W
void addNursery(Scene& sc, const GM& m, const Xf& at);     // origin on the tier top, centre
// ---- shell
void buildShell(Scene& sc, const GM& m, const Xf& root);
void buildFloor(Scene& sc, const GM& m, const Xf& root);
void buildOverhead(Scene& sc, const GM& m, const Xf& root);
int railSegment(Scene& sc, const GM& m, float len, bool stop);
// ---- plumbing, props, fans, dock
void buildServiceBay(Scene& sc, const GM& m, const Xf& bay);
void buildProps(Scene& sc, const GM& m, const Xf& root);
void demoPropsLayout(Scene& sc, const GM& m);     // the same props moved together for the asset viewer
int harvestShelf(Scene& sc, const GM& m);
void buildDock(Scene& sc, const GM& m, const Xf& at);
void addFan(Scene& sc, const Xf& at, int index, float seed);   // blades = instance "fan_<index>", spins about its local Z
}
