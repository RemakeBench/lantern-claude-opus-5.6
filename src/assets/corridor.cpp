// Corridor module (beat 3): assembly and stand-alone views of every part family.
#include "modules.h"
namespace cor {
extern const float RG[7];
Xf wL(float, float, float); Xf wR(float, float, float); Xf sec(float); Xf ceilX(float, float, float);
void skin(Scene&, const Xf&); int ringMesh(Scene&); void walls(Scene&, const Xf&); void floorDeck(Scene&, const Xf&); void ceiling(Scene&, const Xf&);
void hatches(Scene&, const Xf&); int hatchFrameMesh(Scene&); int hatchDoorMesh(Scene&); void hatchArms(const Pen&); void portholes(Scene&, const Xf&); int portholeMesh(Scene&); int deadlightMesh(Scene&, const char*, float, float, float);
void equipment(Scene&, const Xf&); void handrails(Scene&, const Xf&); int equipPreview(Scene&, int); void quiltPreview(Scene&); void railPreview(Scene&); void floaters(Scene&, const Xf&, bool);
}
using namespace cor;

void buildCorridor(Scene& sc, const Xf& root) {
    skin(sc, root); int r = ringMesh(sc); for (int i = 1; i < 6; i++) sc.add(r, root * T(RG[i], 0, 0), 5.f + 11 * i);
    walls(sc, root); floorDeck(sc, root); ceiling(sc, root); hatches(sc, root); portholes(sc, root); equipment(sc, root);
}

// ---------------------------------------------------------------- stand-alone views
static void film(Scene& sc) {   // rough stand-in for the film's light, used only by the viewer (--ownlights)
    sc.sunDir = normalize(v3(.36f, .78f, .52f)); sc.sunL = v3(60.f, 56.f, 49.f); sc.sunVol = 1; sc.med.sigma = .035f; sc.med.lo = {0, -1.05f, 0}; sc.med.hi = {9, 1.05f, 2.15f}; sc.ambient = v3(.035f, .038f, .045f); sc.exposure = 1.f; sc.maxDepth = 6; sc.rectLight({-.6f, 0, 1.6f}, {1, 0, -.1f}, {0, 0, 1}, .5f, .5f, v3(1.6f, 1.7f, 1.9f));
}
static void lit(Scene& sc) { sc.ambient = v3(.035f, .038f, .045f); for (float x : {.8f, 2.3f, 3.8f, 5.2f, 6.8f, 8.3f}) sc.rectLight({x, 0, 1.92f}, {0, 0, -1}, {1, 0, 0}, .5f, .3f, v3(9.f, 8.7f, 8.2f)); }
static void full(Scene& sc) { buildCorridor(sc, Xf{}); buildFloaters(sc, Xf{}); film(sc); lit(sc); }   // --ownlights: inspection lights
REGISTER_ASSET("corridor/full", full)
static void filmA(Scene& sc) { buildCorridor(sc, Xf{}); buildFloaters(sc, Xf{}); film(sc); }                                                                                                                                          // --ownlights: sun through the portholes only
REGISTER_ASSET("corridor/film", filmA)
static void frameA(Scene& sc) { sc.add(hatchFrameMesh(sc), Xf{}); }
REGISTER_ASSET("corridor/hatch_frame", frameA)
static void doorA(Scene& sc) { sc.add(hatchDoorMesh(sc), Rx(90)); }
REGISTER_ASSET("corridor/hatch_door", doorA)
static void wallsA(Scene& sc) { walls(sc, Xf{}); skin(sc, Xf{}); floorDeck(sc, Xf{}); ceiling(sc, Xf{}); equipment(sc, Xf{}); portholes(sc, Xf{}); lit(sc); int r = ringMesh(sc); for (int i = 1; i < 6; i++) sc.add(r, T(RG[i], 0, 0), 5.f + 11 * i); }
REGISTER_ASSET("corridor/wall_panels", wallsA)
static void portA(Scene& sc) { int p = portholeMesh(sc), c = deadlightMesh(sc, "cor_deadlight1", -.628f, -.965f, .40f); sc.add(p, Rx(90)); sc.add(c, Rx(90)); int w = sc.mesh("w"); sc.pen(w, M_CREAM_INT).at(Rx(90)).at(-.25f, 0, -.006f).plate(rrect(1.5f, .8f, .01f), .012f, .002f, {circle(.300f, 72, {.25f, 0})}); sc.add(w, Xf{}); }
REGISTER_ASSET("corridor/porthole", portA)
static void ceilA(Scene& sc) { ceiling(sc, Xf{}); }
REGISTER_ASSET("corridor/ceiling_tray", ceilA)
static void floorA(Scene& sc) { floorDeck(sc, Xf{}); }
REGISTER_ASSET("corridor/floor", floorA)

static void equipA(Scene& sc) { const vec2 at[11] = {{-1.15f, .45f}, {-.35f, .45f}, {.15f, .45f}, {.60f, .45f}, {1.45f, .42f}, {-1.0f, -.45f}, {-.25f, -.42f}, {.62f, -.45f}, {1.72f, -.42f}, {2.45f, -.42f}, {2.25f, .48f}}; for (int i = 0; i < 11; i++) sc.add(equipPreview(sc, i), T(at[i].x, 0, at[i].y) * Rx(90) * (i == 9 ? Ry(180) : Rx(0)), 3.f * i); }
REGISTER_ASSET("corridor/equipment", equipA)
static void quiltA(Scene& sc) { quiltPreview(sc); }
REGISTER_ASSET("corridor/insulation", quiltA)
static void railA(Scene& sc) { railPreview(sc); }
REGISTER_ASSET("corridor/handrail", railA)
static void floatA(Scene& sc) { floaters(sc, Xf{}, true); }
REGISTER_ASSET("corridor/floaters", floatA)
// Light-tightness test: portholes and both hatchways plugged, very bright lights outside, nothing inside. Must render black.
static void leakA(Scene& sc) {
    buildCorridor(sc, Xf{}); int id = sc.mesh("plug"); Pen g = sc.pen(id, M_DARK_EXT); for (float x : {2.6f, 4.9f, 7.2f}) g.at(wL(x, 1.5f, -.192f)).cyl(.43f, .036f, .0005f, 64); g.at(T(9.006f, 0, 1.07f)).box(.02f, 2.6f, 2.7f, .001f); sc.add(id, Xf{});
    sc.sunDir = normalize(v3(-.25f, .80f, .55f)); sc.sunL = v3(4000.f); for (int s = -1; s <= 1; s += 2) { sc.rectLight({4.5f, s * 4.f, 1}, {0, (float)-s, 0}, {0, 0, 1}, 12, 6, v3(400)); sc.rectLight({4.5f, 0, 1 + s * 4.f}, {0, 0, (float)-s}, {1, 0, 0}, 6, 12, v3(400)); sc.rectLight({4.5f + s * 8.f, 0, 1}, {(float)-s, 0, 0}, {0, 0, 1}, 6, 6, v3(400)); }
}
REGISTER_ASSET("corridor/leaktest", leakA)
