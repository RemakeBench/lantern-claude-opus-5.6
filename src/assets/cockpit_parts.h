// Private helpers of the tug cockpit set (cockpit*.cpp). Panels are drawn in "panel space": x = right, y = up as the pilot reads it,
// +Z = towards the pilot.
#pragma once
#include <algorithm>
#include "../core/font.h"
#include "modules.h"
namespace ck {
struct Bld {                       // one build of the set: every part() is its own mesh + instance placed at `root`
    Scene& sc; Xf root{};
    Pen part(const std::string& name, int mat, float seed = -1) { int id = sc.mesh(name); sc.add(id, root, seed, ""); Pen p = sc.pen(id, mat); p.edgeW = .0024f; return p; }   // wear hugs the edges: a wide band turns into a drawn outline
    // lit key/lens instance: named cp_lit_<n> (or `name`), emission scaled by Inst::emit
    int litNo = 0; std::map<int, int> glowMat;
    void lamp(const Xf& at, const std::function<void(const Pen&)>& draw, int mat, float emit, const std::string& name = "");
};
// panel frame at azimuth/elevation (degrees, az + = left) and distance from the eye, facing the eye; extra tilt in panel space
Xf eyeXf(float az, float el, float dist, float roll = 0, float yaw = 0, float pitch = 0);
Xf planeXf(vec3 a, vec3 b, vec3 c, vec3 origin);           // frame whose plane holds a,b,c; +Z = normal of (b-a)x(c-a); +Y towards world up
Poly filletPoly(const Poly& p, float r, int seg = 6);
Poly mirrorPoly(Poly p);                                    // x -> -x, keeps CCW
Poly arcBand(float r0, float r1, float a0, float a1, int n = 24);   // clock angles in degrees, 0 = up, clockwise
void ringPlate(const Pen& g, const Poly& mid, float out, float in, float th, float bevel);   // frame that follows a contour
void boltsAlong(const Pen& g, const Poly& loop, float pitch, float d, Fast f, uint32_t seed, float missing = 0.f, int mat = -1);

inline Prof pf(const std::vector<vec2>& p, float bev, bool closed, float crease = 28.f, int seg = 2, float w = .0024f) { return prof(p, bev, closed, crease, seg, w); }   // sweep section with a narrow wear band
inline Pen ew(Pen p, float w) { p.edgeW = w; return p; }     // Pen::plate fills narrow rims when bevel + wear width exceed half the rim: set the width by hand

// ---- controls (panel space, sitting on z = 0)
void moduleBox(const Pen& g, const Poly& outline, float depth, float wall, int shellMat, int backMat);  // open tray; rim at z=0
void modulePlate(const Pen& g, float w, float h, const std::string& title, int mat = M_DARK_INT, int ink = M_INK_WHITE, float cap = .0042f, uint32_t seed = 1);
void label(const Pen& g, const std::string& s, float cap = .0034f, int ink = M_INK_WHITE, int align = 0);
void sw(const Pen& g, const std::string& lab, bool up, float s = .0085f, int ink = M_INK_WHITE, const char* hi = nullptr, const char* lo = nullptr);
void swGuard(const Pen& g, const std::string& lab, bool open, float s = .0095f, int ink = M_INK_WHITE);
void breaker(const Pen& g, const std::string& amps, bool popped, float r = .0052f);
void breakerRow(const Pen& g, float w, const std::vector<std::string>& labs, const std::vector<int>& amps, int popped = -1, int blank = -1);
void breakerX(const Pen& g, int style, const std::string& amps);
void breakerSet(const Pen& g, float w, const std::vector<std::string>& labs, const std::vector<int>& amps, const std::vector<int>& styles);   // mixed breaker types, see breakerX
void dial(const Pen& g, float r, const std::string& title, const std::string& unit, float lo, float hi, float step, float val, vec2 ok, vec2 bad, bool square = true);
void rotary(const Pen& g, float r, const std::vector<std::string>& pos, int sel, const std::string& title, int ink = M_INK_WHITE);
void rheostat(const Pen& g, float r, float v, const std::string& title, int ink = M_INK_WHITE);
void key(Bld& b, const Pen& g, float w, float h, const std::string& lab, int litMat, float emit, const Xf& world, const std::string& name = "");   // litMat < 0: dark key
void eyeball(const Pen& g, float r, float tiltX, float tiltY);           // swivel air outlet
void speaker(const Pen& g, float r);
void tHandle(const Pen& g, float w, const std::string& lab);              // pull handle in a hazard-striped recess
void grabBar(const Pen& g, float len, float h, float r, int grip = M_RUBBER_BLACK);   // machined posts, rubber sleeved bar
void flood(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name);       // small hooded flood lamp on a stalk base, shines along +Z
void cardClip(const Pen& g, float w, float h, const std::string& title, const std::vector<std::string>& lines, int ticked);   // aluminium clipboard, card, spring clip
void note(const Pen& g, float w, float h, const std::vector<std::string>& lines, uint32_t seed, int paper = -1, int ink = -1, float weight = .050f);   // taped paper note with a curled corner
void catSticker(const Pen& g, float r);                                    // round die-cut "NINE LIVES" sticker
void ribbonClip(const Pen& g, float w);                                    // adhesive cable saddle

void worn(const Pen& g, float w, float h, uint32_t seed, float amount = 1.f);   // hand wear: fine specks and slipped-tool scratches crowding the middle of the patch
void scuffs(const Pen& g, float w, float h, uint32_t seed, float amount = 1.f);  // boot height: rubber streaks and dirt that thickens towards y = -h/2
void tapeLabel(const Pen& g, float w, float h, const std::string& s, uint32_t seed);   // handwritten masking tape
void buckle(const Pen& g, float w);                                        // ladder-lock slider for a strap of width w running along X
void hexBolt(const Pen& g, float d, int mat = M_STEEL_DARK);               // washer + chamfered hex head, same look as the kit's boltHex at a third of its triangles
void gland(const Pen& g, float r);                                         // cable gland, cable radius r leaves along +Z at about 3 r
void dog(const Pen& g, float s);                                           // hatch dog, hook points along +Y
void weather(Scene& sc, size_t firstMesh, float amount = 1.f);             // swaps the stock interior paints of this set's meshes for more worn versions

// ---- use marks: printed layers whose own noise breaks them up, so they read as rubbed paint, boot rubber and dirt
enum Mark { MK_BARE = 0, MK_BARE_THIN, MK_BOOT, MK_DIRT, MK_DIRT_THIN, MK_DIM_INK };
constexpr int MARK_LEVELS = 5;
int markMat(Bld& b, Mark k, int level = 4);                                                      // level 0 (a few specks) .. 4 (nearly solid)
void blob(Bld& b, const Pen& g, float w, float h, Mark k, uint32_t seed, float lift = .0002f, int top = 4);   // irregular patch: solid-ish heart, fading to scattered specks at the rim
void rub(Bld& b, const Pen& g, float w, float h, uint32_t seed);                             // paint rubbed through to metal, thin at the rim
void bootMarks(Bld& b, const Pen& g, float w, float h, uint32_t seed, bool corners = true);  // dirt rising from the floor, black rubber smears, bare corners
void rubTube(Bld& b, const Pen& g, const Path& p, float r, uint32_t seed);                    // worn sleeve on a rail of radius r
void cornerAngle(const Pen& g, vec3 lo, vec3 hi, int sx, int sy, float leg, float t = .0022f, float bend = .0030f);   // bent-sheet corner post, outer corner on lo-hi
void hoodLamp(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name);    // round flood with a brow and an open warm lens
void stripLamp(Bld& b, const Pen& g, const Xf& world, float len, float emit, const std::string& name, bool lit = true);   // tube lamp along x, open towards -y, shines along +Z
void clipLamp(Bld& b, const Pen& g, const Xf& world, float emit, const std::string& name);    // small enamel work lamp, shines along +Z
void hand(const Pen& g, const std::string& s, float cap, uint32_t seed, float weight = .055f);  // handwriting: slanted, uneven strokes; left aligned, y = 0 middle
void oddRivet(const Pen& g, float d, uint32_t seed);                                          // mostly rivets; now and then a screw, a bolt or an empty hole
Xf& ballBase(const Scene* sc);                                                               // rest frame of the attitude ball instance "att_ball"   // hooded tube lamp along x, shines along +Z

void handWheel(const Pen& g, float R, int spokes, int mat = M_RED_PAINT, bool taped = false);   // smooth forged rim, tapered spokes with fillets at the rim, turned hub; axis Z, rim centre at origin. taped: cloth tape on some of the grips
void grabRail(const Pen& g, float len, float so = .055f, float r = .0165f, int mat = M_YELLOW_RAIL);   // along X: cast feet with split clamps and pinch screws, ribbed rubber sleeve between ferrules
void toolRoll(Bld& b, const Pen& g, float R, float L);                                        // canvas roll along X, axis at z = 0: spiral ends, stitched flap, two buckled straps, tool handles
void usePatch(const Pen& g, float w, float h, const std::vector<vec4>& spots, float edge = .40f, float dirt = .9f, uint32_t seed = 1, float cell = .0045f);   // same paint once more, finely divided: spots {x, y, radius, strength} are rubbed and grubby (paint shader does the look)
void rimDirt(const Pen& g, const Poly& line, float d0, float d1, float strength = 1.f);       // band beside a contour, dirty at offset d0 and clean at d1
void floorDirt(const Pen& g, vec3 p, vec3 q, vec3 n, float h, float strength = 1.f);          // band of wall between floor points p and q, dirty at the foot
int coat(Bld& b, int base, vec3 tone, float rough, float wear, float grime, float bump = 0, float bumpScale = 900);   // own paint for one group of parts

void paintChips(Bld& b, const Pen& g, float w, float h, int n, uint32_t seed, float size = .0045f, float stretch = 1.f);   // small losses of varied size over an area: ragged primer rim round bare metal; stretch > 1: scrapes along x

// ---- sub-assemblies (TUG frame)
void shell(Bld& b);
void canopy(Bld& b);
void canopyDress(Bld& b);      // sight, card, note, looms, de-ice leads, grab bars
void dash(Bld& b);             // glare shield, front panels, shoulder pods, structure
void sideConsoles(Bld& b);
void overhead(Bld& b);
void lower(Bld& b);            // stick pedestals, pedals, centre pedestal, seat rail
int crtUnit(Bld& b);           // returns the image id
int stickMesh(Scene& sc, bool left);
Xf stickBase(bool left);
constexpr vec3 CRT_C{.695f, 0, -.452f};
}
