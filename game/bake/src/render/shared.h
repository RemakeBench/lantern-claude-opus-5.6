// Structures shared by host code and device code.
#pragma once
#include "../core/math.h"

enum MatKind : int {
    MK_PAINT = 0,   // paint over primer over metal: chips on edges, scratches, grime, streaks
    MK_METAL,       // bare metal (color = F0), optional brushing
    MK_DIEL,        // plastic, rubber, ceramic, painted plastic
    MK_FABRIC,      // woven cloth with sheen; uv in metres
    MK_GLASS,       // thin window sheet (one surface = whole pane): reflect or pass through, with dirt/fingerprints
    MK_LIQUID,      // solid refracting dielectric (water, lens). Closed mesh, outward normals
    MK_LEAF,        // thin translucent sheet; A.y = vein mask, uv = leaf coords (0..1 across, 0..1 along)
    MK_EMIT,        // light-emitting surface: emit * instance emission
    MK_SCREEN,      // emissive textured screen behind glass; uv 0..1
    MK_FOIL,        // crinkled MLI foil
    MK_MIRROR,      // solar mirror facet
    MK_DECAL,       // paint/print layer: like MK_DIEL but chips are see-through (geometry must float above its surface)
    MK_GLOW,        // see-through luminous gas shell (thruster plume): adds light, never blocks; uv = (around 0..1, along 0..1)
    MK_TEXTURED,    // MK_DIEL with color from texture `tex` at uv 0..1
    MK_JET          // ray-marched luminous volume inside a closed convex mesh; jet from the origin along +Z. pat = (nozzle radius, length scale, tan of the core angle, 0 vacuum plume / 1 mist), bumpScale = noise frequency, wear = turbulence
};
enum Pattern : int {
    PT_NONE = 0,
    PT_HAZARD,      // diagonal stripes color/color2, pat = (period m, -, -, -), uses object xy
    PT_PANELS,      // rectangular panel seams + per-panel tint, pat = (w, h, seam width, tint amount); uses uv
    PT_BRUSHED,     // brushing along uv.x
    PT_KNURL,       // diamond knurl bump, pat = (period)
    PT_TREAD,       // rubber anti-slip dots/bars, pat=(period)
    PT_PERF,        // perforated sheet: dark holes, pat = (period, radius)
    PT_CELLS,       // solar cells, uses uv, pat = (cell size)
    PT_QUILT,       // stitched diamond quilt bump, pat = (cell size, depth); uses uv
    PT_WEAVE,       // visible weave (straps, webbing), pat=(thread period)
    PT_RIBS,        // parallel ribs along uv.y, pat=(period)
    PT_PCB,         // circuit board traces
};
enum MatFlags : int { MF_NOWEAR_SCALE = 1, MF_CLAYKEEP = 2, MF_TWOSIDED = 4, MF_NOSHADOW = 8, MF_MASKDIRT = 16 };   // MASKDIRT: the vertex mask holds extra dirt (paint only)

struct Mat {
    int kind = MK_DIEL, flags = 0, tex = -1, pattern = 0;
    vec3 color{.8f, .8f, .8f}; float rough = .5f;
    vec3 color2{.35f, .3f, .22f}; float metallic = 0;   // color2: primer (paint), underside/vein (leaf), stripe 2, screen tint
    vec3 metal{.62f, .61f, .58f}; float metalRough = .38f;  // substrate under paint
    vec3 emit{0, 0, 0}; float coat = 0;                  // clearcoat weight 0..1
    float wear = 0;       // chips on edges and faces 0..1
    float scratch = 0;    // fine scratches 0..1
    float grime = 0;      // dirt in cavities (ray-traced occlusion) + blotches 0..1
    float streak = 0;     // streaking along streakDir 0..1
    vec4 pat{0, 0, 0, 0};
    vec3 streakDir{0, 0, 1}; float noise = 1.f;           // noise: scale multiplier of the wear patterns (1 = hand-size objects)
    float bump = 0; float bumpScale = 100.f;             // generic fine bump: height in metres, frequency 1/m
    float ior = 1.5f; float trans = 0;                   // trans: leaf/fabric diffuse transmission 0..1
    float sheen = 0; float dust = 0; float tint = 0; float aux = 0;   // tint: per-instance colour variation amount
};

enum LightType : int { LT_RECT = 0, LT_DISK, LT_SPHERE, LT_SPOT, LT_TUBE };
struct Light {
    int type = LT_RECT; int flags = 0;    // flags 1: portal (radiance comes from the sky seen through it)
    vec3 pos{0, 0, 0}; float radius = 0;
    vec3 u{1, 0, 0}, v{0, 1, 0}, n{0, 0, 1};  // rect: half-extents u,v; n = emitting direction
    vec3 L{1, 1, 1};                          // radiance (area lights) or radiant intensity (spot)
    float cosIn = 0, cosOut = -1;             // spot cone
    float vol = 0;                            // how strongly it lights the dust (0 = not sampled by the volume)
    float power = 1;                          // selection weight, filled in by finalize
};
enum { LF_PORTAL = 1, LF_TWOSIDED = 2, LF_FILL = 4 };   // FILL: a photographer's fill card, never mirrored in glossy surfaces

struct VAttr { uint32_t n; float u, v; uint32_t a; };   // packed: octahedral normal, uv, 16:16 attributes
struct MeshGPU { const vec3* P; const VAttr* V; const uint32_t* I; const uint16_t* M; };
struct InstGPU {
    Xf o2w, w2o; int mesh; int light;     // light: index of the light this emissive geometry represents, or -1
    float seed, emit, tint, scale; uint32_t id; int matOverride;
};
enum { MASK_SOLID = 1, MASK_GLASS = 2, MASK_DECAL = 4, MASK_LIQUID = 8, MASK_CAMONLY = 16, MASK_SHADOWONLY = 32 };

struct Tex { int w = 0, h = 0, comp = 4; const uint8_t* px = nullptr; uint64_t obj = 0; };

struct Camera {
    Xf c2w;                    // -Z looks forward, +Y up, +X right
    float fovy = 40;           // degrees
    float focus = 3, aperture = 0;   // metres; aperture = lens radius
    float shutter = 0;
};

// Earth/sky. Station space is metres; the Earth frame is a rotation of station space.
struct EarthP {
    int on = 0;
    vec3 up{0, 1, 0};          // station-space direction away from the Earth's centre
    vec3 east{1, 0, 0}, north{0, 0, -1};
    float alt = 420.f;         // km above sea level
    vec3 sun{0, 1, 0};         // station-space direction towards the sun
    vec3 sunL{0, 0, 0};        // sun irradiance (film units)
    float ox = 0, oy = 0;      // sub-satellite point in the regional map, km
    float night = 0;           // city light gain
    float aurora = 0, auroraT = 0;
    float stars = 0;
    float expo = 1;
    int region = 0;
    float mapKm = 3200;        // regional map covers [-mapKm/2, mapKm/2]^2
    uint64_t texA = 0, texB = 0;     // CUDA textures: A = cloud (tau, height, thin, land), B = surface detail
    const vec4* cpuA = nullptr; const vec4* cpuB = nullptr; int mapN = 0;
    const vec4* envLo = nullptr; int envW = 0, envH = 0;   // low-res sky radiance for bounces
};

struct Medium {                // interior dust
    float sigma = 0;           // scattering coefficient, 1/m (0 = off)
    float g = .55f;            // Henyey-Greenstein
    float hetero = .5f; float freq = 1.2f;
    vec3 drift{0, 0, 0};
    vec3 air{0, 0, 0};         // radiance of humid air lit by everything around it (soft depth haze, noise-free)
    float maxDist = 30;
    vec3 lo{-1e9f, -1e9f, -1e9f}, hi{1e9f, 1e9f, 1e9f};   // dusty region
};

struct Params {
    int w, h, spp0, sppN, sppTotal, maxDepth;
    int clay, frame, slice, debug;
    Camera cam0, cam1;         // slice open / close
    vec3* accum; vec3* albedo; vec3* normal;
    const MeshGPU* meshes; const InstGPU* inst; const Mat* mats; const Light* lights; const Tex* tex;
    int nLights, nMats;
    float clampIndirect;
    vec3 ambient;              // tiny fill so blacks are not mathematically empty (0 outside)
    vec3 sunDir; float sunCos; vec3 sunL;   // sunL = irradiance at normal incidence
    float sunGobo;              // 0..1: grime and scratches on the panes break up interior sunlight
    float sunVol;               // gain of the sun shafts in the dust
    vec3 beamO; float beamStep, beamR, beamK;   // first porthole centre, spacing along x, radius, fall-off along the shaft (0 = plain shafts)
    vec3 wetO, wetD; float wetR;                 // spray cone: leaves inside it are wet (0 = none)
    EarthP earth; Medium med;
    uint64_t handle;
};
