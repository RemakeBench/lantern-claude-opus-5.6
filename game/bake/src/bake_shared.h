// Structures shared by host and device code of the baker.
#pragma once
#include "core/math.h"

constexpr int MAXG = 8;                       // light groups (atlas layers)
enum BMode : int { MODE_LM = 0, MODE_PROBE, MODE_VIEW, MODE_LOOK, MODE_CUBE };   // lightmap texels, equirect probe, path-traced camera, camera that reads the atlas, ambient cubes (x = 6 directions, repeated; y = point)
enum BMeshFlags : int { BM_ALPHA = 1, BM_TWOSIDED = 2, BM_NOCAST = 4, BM_FLIPY = 8 };
enum BLightType : int { BL_RECT = 0, BL_SPHERE, BL_SPOT, BL_TUBE, BL_SUN };
enum BLightFlags : int { BF_PORTAL = 1, BF_TWOSIDED = 2, BF_VISIBLE = 4, BF_INDIRECT = 8 };   // INDIRECT: its direct light is left out of lightmaps and cubes
enum { BMASK_CAST = 1, BMASK_NOCAST = 2 };

struct BTex { int w = 0, h = 0; const uint8_t* px = nullptr; uint64_t obj = 0; };
struct BTri { uint32_t inst, prim; };       // one triangle of the flattened level
struct BMesh { const vec3* P; const vec3* N; const vec2* UV; const vec2* LM /* UV: albedo image, LM: lightmap */; const uint32_t* I; vec3 color; int tex; vec3 emit; int flags; };
struct BInst { Xf o2w, w2o; int mesh, group; float lx, ly, ls; int lm; };   // atlas texel = (lx, ly) + uv * ls;  group: light group of its emission or -1
struct BLight {
    int type = BL_RECT, flags = 0, group = 0; vec3 pos{0, 0, 0}; float radius = 0;
    vec3 u{1, 0, 0}, v{0, 1, 0}, n{0, 0, 1};  // rect: half extents and emitting direction; tube: u = half axis; spot: n = direction; sun: n = towards the sun
    vec3 L{1, 1, 1};                          // radiance; spot: radiant intensity; sun: irradiance at normal incidence
    float cosIn = 0, cosOut = -1, power = 1;
};
struct BParams {
    int mode = 0, w = 0, h = 0, spp0 = 0, sppN = 0, maxBounce = 12, nG = 1, nL = 0, nSun = 0; uint32_t exclude = 0; bool portals = false;
    float aoDist = .5f, clampInd = 0;
    int gBegin[MAXG + 1] = {};                // lights are sorted by group: group g owns [gBegin[g], gBegin[g+1])
    vec3 sky[MAXG] = {};                      // constant sky radiance per group
    int layout = 0; vec3 camP{0, 0, 0}, camX{1, 0, 0}, camY{0, 1, 0}, camZ{0, 0, 1};   // probe layout: 0 three.js, 1 z-up. camX/Y already scaled by the field of view; camZ looks forward
    const BMesh* meshes = nullptr; const BInst* inst = nullptr; const BLight* lights = nullptr; const BLight* suns = nullptr; const BTex* tex = nullptr;
    vec3* E = nullptr; vec3* D = nullptr;     // [group][texel] sums of irradiance (or radiance) and of luminance-weighted direction
    float* ao = nullptr; float* cnt = nullptr; float* rej = nullptr; vec3* alb = nullptr; vec3* nrm = nullptr;
    const vec3* atlas = nullptr; int atlasN = 0;   // MODE_LOOK: finished irradiance, all groups added up
    const vec3* pts = nullptr;                // MODE_CUBE: the points
    const BTri* tris[2] = {};                 // OptiX: triangle -> instance and triangle of its mesh, for the solid and the cut-out part of the level
    uint64_t scene = 0, uvs = 0;              // OptiX traversables: the level, and the lightmapped meshes laid out flat in atlas space
};
