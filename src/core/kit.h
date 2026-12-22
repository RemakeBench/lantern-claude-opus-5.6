// Reusable functional parts. Every part sits on the plane z=0, faces +Z, is centred at the origin, and is drawn in local
// space of the Pen you pass (use g.at(...) to place it). Dimensions are metres. Materials are MatId values with sane defaults.
#pragma once
#include <string>
#include <vector>
#include "mats.h"
#include "mesh.h"

// ---- fasteners (d = thread diameter; head is ~1.6 d wide)
void boltHex(const Pen& g, float d, int mat = M_STEEL_DARK, float turn = -1);           // washer + chamfered hex head
void screwSocket(const Pen& g, float d, int mat = M_STEEL_DARK);                        // cylinder head, hex recess
void screwPan(const Pen& g, float d, int mat = M_STEEL, float turn = -1);               // domed head, cross slot
void rivet(const Pen& g, float d, int mat = M_ALU);
enum Fast { F_HEX, F_SOCKET, F_PAN, F_RIVET, F_QUARTER };
void fastener(const Pen& g, Fast f, float d, int mat = -1);
void quarterTurn(const Pen& g, float d, int mat = M_STEEL);                             // slotted quarter-turn panel fastener
void boltsRect(const Pen& g, float w, float h, float inset, float pitch, float d, Fast f = F_PAN, int mat = -1);   // around a w x h rectangle
void boltsCircle(const Pen& g, float R, int n, float d, Fast f = F_HEX, int mat = -1, float a0 = 0);

// ---- panels and openings
// Rounded-corner cover plate with fasteners; bottom at z=0, top at z=th.
void panel(const Pen& g, float w, float h, float th = 0.004f, float r = 0.012f, float pitch = 0.18f, Fast f = F_PAN, float fd = 0.005f);
void ventGrille(const Pen& g, float w, float h, int slats, int frameMat = M_ALU_DARK, int slatMat = M_ALU_DARK);   // framed louvre with depth (recess drawn proud: needs ~8 mm)
void ventSlots(const Pen& g, float w, float h, int n);                                  // plate of pen material with punched slots over a dark back
void meshGrille(const Pen& g, float w, float h, float pitch, int mat = M_STEEL_DARK);   // woven wire guard in a frame
void hatchSeal(const Pen& g, float w, float h, float r, float thick);                   // rubber D-section seal around a rounded rect

// ---- grips
void handrail(const Pen& g, float len, float standoff = 0.055f, float r = 0.0165f, int railMat = M_YELLOW_RAIL, int footMat = M_ALU_DARK);  // along X, cast feet bolted down
void handleU(const Pen& g, float len, float height, float r, int mat = M_STEEL);        // bent-rod equipment handle along X with collars
void footRestraint(const Pen& g);                                                        // pair of webbing loops on a bolted plate, 0.42 x 0.26

// ---- controls and indicators
void toggle(const Pen& g, float size = 0.012f, bool up = true, int leverMat = M_STEEL);  // panel nut + bat lever
void toggleGuarded(const Pen& g, float size = 0.012f, bool open = false);                // with red flip guard
void pushButton(const Pen& g, float w, float h, int capMat, const std::string& label = "", int inkMat = M_INK_BLACK, float press = 0);   // bezelled square key
void roundButton(const Pen& g, float r, int capMat, int bezelMat = M_ALU_DARK);
void knob(const Pen& g, float r, float turnDeg = 30, int mat = M_PLASTIC_BLACK);         // skirted, fluted, white index line
void knobRing(const Pen& g, float r, int ticks, float a0, float a1);                     // tick marks printed around a knob
void led(const Pen& g, float r, int lensMat, int bezelMat = M_STEEL_DARK);               // domed lens in a bezel
void gauge(const Pen& g, float r, float value, const std::string& unit, int ticks = 10); // round dial with needle and glass
void keypad(const Pen& g, int nx, int ny, float pitch, int capMat = M_PLASTIC_GREY);

// ---- hardware
void hinge(const Pen& g, float len, float leaf = 0.03f, int mat = M_ALU);                // knuckled piano-style hinge along X
void drawLatch(const Pen& g, float s = 0.06f, bool open = false, int mat = M_STEEL);     // over-centre draw latch, pulls along Y
void camLatch(const Pen& g, float s = 0.03f, float turnDeg = 0, int mat = M_STEEL);      // recessed quarter-turn paddle
void clampP(const Pen& g, float r, int mat = M_ALU);                                     // P-clip holding a pipe of radius r running along X at height r
void zipTie(const Pen& g, float r, int mat = M_PLASTIC_WHITE);                           // around a bundle of radius r whose axis is Z
void connector(const Pen& g, float r, int shellMat = M_ALU, int bootMat = M_RUBBER_BLACK, bool plug = true);   // round MIL connector: flange, knurled ring, backshell (axis +Z, length ~4.5 r)
void valveWheel(const Pen& g, float R, int spokes, int mat = M_RED_PAINT);               // handwheel, axis Z, hub at origin
void hoseCorrugated(const Pen& g, const Path& p, float r, int mat = M_RUBBER_BLACK);
void carabiner(const Pen& g, float len, int mat = M_STEEL);                              // lies in XY, long axis X
void springCoil(const Pen& g, float R, float r, float len, float turns, int mat = M_STEEL);   // axis Z from z=0

// ---- cables and pipes (paths in local space)
void cable(const Pen& g, const Path& ctrl, float r, int mat);                            // spline through ctrl points
// Loom: n cables loosely twisted along ctrl, with ties every `tie` metres. mats cycles through the colours.
void loom(const Pen& g, const Path& ctrl, int n, float r, const std::vector<int>& mats, float tie = 0.22f, uint32_t seed = 1);
void pipe(const Pen& g, const Path& corners, float r, float bend, int mat, bool fittings = true);   // hard line with bends and end fittings

// ---- signs
struct PlacardStyle { int plate = M_ALU_BRUSHED, ink = M_INK_BLACK; bool border = true; Fast fast = F_RIVET; float r = 0.004f; };
void placard(const Pen& g, float w, float h, const std::vector<std::string>& lines, PlacardStyle st = {}, float firstScale = 1.35f, int align = 0);  // text fits itself
void warnTriangle(const Pen& g, float s, int ink = M_INK_BLACK);                          // outlined triangle with "!"
void arrow(const Pen& g, float len, float w, int ink);                                    // printed arrow along +X
void hazardBar(const Pen& g, float w, float h, float period = 0.05f, int a = M_INK_YELLOW, int b = M_INK_BLACK);   // printed diagonal stripes (geometry, crisp)
void tape(const Pen& g, float len, float w, int mat = M_TAPE_GREY, uint32_t seed = 1);    // slightly wrinkled strip with torn ends along X
void strap(const Pen& g, const Path& ctrl, float w, int mat = M_STRAP_GREY, vec3 up = {0, 0, 1}, bool buckle = false);   // webbing along a path
