// The contract between asset builders and the film. Everything is metres.
//
// INTERIOR modules: local +X = direction of travel along the station axis, +Y = left, +Z = up, floor (walking face) z = 0,
//   origin = centre of the entry opening at floor level. The film chains them: corridor -> avionics -> greenhouse -> cupola.
//   Standard clear cross-section: |y| <= 1.05, 0 <= z <= 2.15, rounded corners. Module walls have real thickness and are closed
//   from outside (no light leaks) except for the openings named here.
// EXTERIOR: station frame: spine along X, +Z = away from Earth. TUG frame: pilot's eye = origin, +X = forward, +Z = up, +Y = left.
#pragma once
#include "assets.h"

// ------------------------------------------------------------------ exterior station (ext_spine*.cpp, ext_ring*.cpp)
// Spine truss x in [-92, 78]; habitat ring centred at x=+22, axis X, centreline radius 27, tube ~5.5 wide (x) x 4.5 deep (radial);
// pressurised core modules along the spine x in [0, 92]; the dock port sits at x = 96 facing +X (built by buildDockPort);
// mirror assembly attaches at x = -80 (built by buildMirror). buildStationExterior places all of them.
constexpr float DOCK_X = 96.f, RING_X = 22.f, RING_R = 27.f, MIRROR_X = -80.f;
void buildStationExterior(Scene& sc, const Xf& root);     // calls the four below
void buildSpine(Scene& sc, const Xf& root);               // truss, core modules, tanks, radiators, antennas, cable runs; station frame
void buildRing(Scene& sc, const Xf& root);                // habitat ring + spokes; station frame (already offset to RING_X)
// ------------------------------------------------------------------ mirror, dock, tug exterior (ext_mirror*.cpp, dock*.cpp, tug_ext*.cpp)
// Mirror local frame: gimbal at the origin on the spine axis; dish rim radius ~48, dish opens towards local +Z; film picks the tilt.
void buildMirror(Scene& sc, const Xf& root);
// Dock port local frame: +X = outward (towards the arriving tug), origin = centre of the mating ring face. Outer cone radius ~1.9,
// mating ring radius 0.62. Visible from 40 m down to 1.5 m. Lights are instances named "dock_light_0..n" (emissive).
void buildDockPort(Scene& sc, const Xf& root);
void poseDock(Scene& sc, float close);   // structural latch hooks "dock_hook_0..11": 0 open, 1 closed (relative to the current pose of the port)
// Tug exterior in the TUG frame (eye at origin). Docking probe ring centre at (3.1, 0, -0.95). RCS nozzles; thruster plume cones are
// separate emissive instances "tug_plume_0..n" (hidden by default) so the film can pulse them.
void buildTugExterior(Scene& sc, const Xf& root);
constexpr float TUG_PROBE_X = 3.1f, TUG_PROBE_Z = -0.95f;
// ------------------------------------------------------------------ tug cockpit (cockpit*.cpp), TUG frame
// Contains the CRT (an image + MK_SCREEN material), sticks as instances "stick_l"/"stick_r" whose local origin is the pivot ball.
// Grip cylinder of each stick: radius 0.021, axis = stick local +Z, centre of the grip at local (0,0,STICK_GRIP_Z).
constexpr float STICK_GRIP_Z = 0.185f;
struct CockpitRig { int crtImage = -1; int stickL = -1, stickR = -1; Xf stickLBase, stickRBase; };   // bases: pivot frames in the TUG frame
CockpitRig buildCockpit(Scene& sc, const Xf& root);
struct DockingState { float range = 40, speed = .4f; float x = 0, y = 0, z = 0; float pitch = 0, yaw = 0, roll = 0; int phase = 0; float t = 0; };  // phase 0 approach, 1 contact, 2 hard dock
void setDockLamps(Scene& sc, const CockpitRig& r, int phase);   // ALIGN / CAPTURE / hard-dock annunciators
void drawCrt(Scene& sc, const CockpitRig& r, const DockingState& s);
// ------------------------------------------------------------------ corridor (corridor*.cpp)
// Module length 9.0. Airlock hatch frame at x=0 (opening 0.95 wide x 1.25 high... rounded, centre z=1.05), same at x=9.
// Three portholes on the +Y wall at x = 2.6, 4.9, 7.2, centre z = 1.50, clear diameter 0.46: real openings with glass.
constexpr float CORRIDOR_LEN = 9.f;
void buildCorridor(Scene& sc, const Xf& root);
// Floating loose items as separate instances "float_card", "float_pen", "float_pouch", "float_tie", "float_tape", ... : meshes centred at
// their own origin; build function places them at rest positions; the film moves them. The grab rail the hand uses: a handrail on the -Y wall
// whose tube axis runs along X at (y,z) = (-0.93, 1.32), from x=3.2 to x=4.6, radius 0.0165.
void buildFloaters(Scene& sc, const Xf& root);
// ------------------------------------------------------------------ avionics bay + greenhouse hatch (avionics*.cpp)
// Length 6.0, racks both sides, aisle |y| <= 0.55, entry open at x=0. The flight recorder sits in the right-hand rack (-Y side) at x=2.9,
// its front plate at y=-0.55, centre z=1.28, and slides out along +Y. LEDs as instances "rec_led_0..".
constexpr float AVIONICS_LEN = 6.f;
struct AvionicsRig { int recorder = -1; Xf recorderHome; int ribbonMesh = -1; std::vector<int> leds, strips; vec3 handleLocal; };
AvionicsRig buildAvionics(Scene& sc, const Xf& root);
void poseRecorder(Scene& sc, const AvionicsRig& r, float unlatch, float pull);   // unlatch 0..1 flips the two latches; pull metres (0..0.55), rebuilds the ribbon
// Hatch: local frame like a module (x=0 plane is the avionics side face, opening rounded rect 1.0 x 1.45, centre z=1.05, sill at z~0.32).
// Door instance "hatch_door" hinged on the +Y side, opens AWAY from the viewer (into +X). Crank "hatch_crank": a two-grip handwheel/crank.
struct HatchRig { int door = -1, crank = -1; std::vector<int> dogs; Xf doorHome, crankHome; vec3 gripLocal; };
HatchRig buildHatch(Scene& sc, const Xf& root);
void poseHatch(Scene& sc, const HatchRig& r, float crankDeg, float open);        // open 0..1 (0..105 degrees)
// ------------------------------------------------------------------ greenhouse + cupola (greenhouse*.cpp)
// Length 10, |y| <= 1.7, height 2.7, aisle |y| <= 0.6 with a guide rail in the floor for the robot; 4-tier hydroponic racks on both sides,
// grow lights above every tier, vine netting; end wall at x=10 opens into the cupola (opening radius ~0.95, centre z=1.35).
constexpr float GREENHOUSE_LEN = 10.f;
void buildGreenhouse(Scene& sc, const Xf& root);
void buildCupola(Scene& sc, const Xf& root);     // local origin = centre of the opening, +X = outward. ~2.2 m wide, 6 side panes + round top pane, frames, shutters
// Water droplets: closed M_WATER blobs, radius 2-9 mm; instances "drop_*"
void buildDroplets(Scene& sc, const Xf& root, int n, uint32_t seed);
// ------------------------------------------------------------------ plants (plants*.cpp)
enum PlantType { PL_LETTUCE = 0, PL_RED_LETTUCE, PL_CHARD, PL_BASIL, PL_HERB, PL_STRAWBERRY, PL_PEPPER, PL_TOMATO, PL_COUNT };
constexpr int PLANT_VARIANTS = 6;
// Mesh id for one plant; origin = where the stem leaves the medium, +Z = growth direction. Cached per Scene+type+variant. Natural size in metres.
int plantMesh(Scene& sc, int type, int variant);
int vineMesh(Scene& sc, float w, float h, uint32_t seed);   // vine climbing a net panel of size w x h in the local XZ plane (Y = away from the net), root at the bottom edge
// ------------------------------------------------------------------ robot (robot*.cpp)
// About 0.62 long x 0.46 wide x 0.55 tall. Local +X = forward, origin on the floor under the body centre.
struct RobotPose { Xf base; float headYaw = 0, headPitch = 0; float arm[5] = {0, 0, 0, 0, 0}; float track = 0; float eye = 1; float grip = 0; };
struct RobotRig { std::vector<int> parts; vec3 nozzle; };
RobotRig buildRobot(Scene& sc);
void poseRobot(Scene& sc, RobotRig& r, const RobotPose& p);   // also writes r.nozzle (world position of the mist nozzle)
// ------------------------------------------------------------------ suit and tablet (suit*.cpp, tablet*.cpp)
// Arm mesh = gloved hand + cuff ring + sleeve to beyond the elbow. GRIP frame: origin = centre of the gripped cylinder, +Z = cylinder axis on the thumb
// side, +X = from the palm through the cylinder (away from the wearer). forearm = direction from the wrist towards the elbow, in the grip frame.
enum HandPose { HP_GRIP = 0, HP_OPEN, HP_POINT_THUMB };
struct ArmSpec { HandPose pose = HP_GRIP; bool left = false; float gripR = 0.021f; vec3 forearm{-1, 0, -.25f}; float curl = 1.f; uint32_t seed = 1; bool lamp = false; };
int armMesh(Scene& sc, const ArmSpec& a);
// Tablet with both hands. Local frame: screen centre = origin, screen faces +Z, +Y = up on screen. ~0.27 x 0.185 x 0.034.
struct TabletRig { int body = -1, image = -1, handL = -1, handR = -1; int button = -1; };
TabletRig buildTablet(Scene& sc, const Xf& root);
struct TabletState { int screen = 0; float t = 0; float press = 0; std::string clock = "14:22:07"; };   // screen 0 decision, 1 cancelled + tow
void poseTablet(Scene& sc, const TabletRig& r, const Xf& root, const TabletState& s);   // redraws the UI, moves the right thumb (press 0..1)
