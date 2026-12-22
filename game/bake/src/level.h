// The game level as the baker sees it. A level folder holds level.json, level.bin and raw RGBA8 sRGB albedo files. World space: metres, z up.
// level.json (? = optional, with its default):
//   meshes[]    name, vertexCount, indexCount, offsets {pos, nrm, uv, uv1?, idx} (byte offsets into level.bin: float32 x3, x3, x2, x2, uint32; multiples of 4),
//               albedo? {file, w, h, flipY? false} (first row = v 0, repeats) times albedoScale? [1,1,1]; without an image color? [1,1,1] is the albedo (linear). emissive? [0,0,0] (radiance), group? (light group of the emission),
//               alphaCut? false (alpha < 0.5 is a hole), doubleSided? false, cast? true (false: casts no shadow, lets rays through, may still have a lightmap)
//               uv is the lightmap UV, inside 0..1 and unique inside the mesh; with lmPick: "front" triangles may overlap, and a texel is baked for the one with the largest local x. The albedo image is sampled with uv1 when present, otherwise with uv. rough and metal are ignored.
//   instances[] mesh, matrix (16 floats, column-major), lm? {x, y, size, pad?} (texels), group? (overrides the mesh's). Other fields (zone, ...) are ignored.
//   lights[]    type, group and:  rect {pos, normal, up, w, h, radiance, twoSided?}   portal {same as rect; normal points into the room}   sphere {pos, radius, radiance}
//               spot {pos, dir, radius, inner, outer, intensity} (degrees)   tube {a, b, radius, radiance}   sky {radiance}
//               sun {dir (towards the sun), irradiance (at normal incidence, the film's sunL; "radiance" is read as the same thing), size? 0.27 (angular radius in degrees)}
//               indirectOnly? false: lightmaps and cubes get only the bounced part of this light (for light the game draws itself)
//               visible? false: probes and check views also see the light's shape itself (portals always are)
//   groups?     layer order; without it, the groups in the order the lights use them (at most 8). Lights of unlisted groups are left out.
//   exclude?    groups that are indirectOnly as a whole. Probes always show everything.
//   cubes?[]    [x, y, z]: points for ambient cubes (irradiance for six directions)
//   probes?[]   {name, pos}     cameras?[] {name, pos, look, fov?} (check views)
//   atlas? 4096, pad? 0 (texels kept free inside every tile: atlas texel = lm.xy + pad + uv * (size - 2 pad)), maxBounces? 12, aoDistance? 0.5 m, clampIndirect? 100 (0 = off),
//   directionPerGroup? false, probeSize? [512, 256], probeLayout? "three" ("zup": u = atan2(y, x)/2pi + 0.5, first row looks up)
#pragma once
#include <string>
#include <thread>
#include <vector>
#include "bake_shared.h"
struct LMesh { std::string name; std::vector<vec3> P, N; std::vector<vec2> UV, LM; std::vector<uint32_t> I; vec3 color{1, 1, 1}, emit{0, 0, 0}; int tex = -1, flags = 0, group = -1; bool usedLm = false, front = false; std::vector<vec3> charts() const; };   // charts: the lightmap UVs as a flat mesh; z orders triangles that overlap
struct LTex { int w, h; std::vector<uint8_t> px; };
struct LTile { int x, y, size, pad; };
struct LProbe { std::string name; vec3 pos; };
struct LCam { /* check view */ std::string name; vec3 pos, look; float fov; };
struct Level {
    std::vector<LMesh> meshes; std::vector<LTex> tex; std::vector<BInst> inst; std::vector<LTile> tiles; std::vector<BLight> lights, suns; std::vector<LProbe> probes; std::vector<vec3> cubes; std::vector<LCam> cams; std::vector<std::string> groups;
    vec3 sky[MAXG] = {}; int gBegin[MAXG + 1] = {}; int atlas = 4096, maxBounce = 12, probeW = 512, probeH = 256, layout = 0; uint32_t exclude = 0; float aoDist = .5f, clampInd = 0; bool portals = false, dirPerGroup = false; std::string excludeNames;
    void load(const std::string& dir);   // exits with a message when something is wrong
};
struct BakeBackend {
    virtual ~BakeBackend() {}
    virtual void init(const Level& L) = 0;
    virtual void start(BParams P) = 0;                       // clears the sums; pixel size P.w x P.h
    virtual void run(int spp0, int n) = 0;
    struct Sums { std::vector<vec3> E, D, alb, nrm; std::vector<float> ao, cnt, rej; };
    virtual void read(Sums& s) = 0;
    virtual void setAtlas(const std::vector<vec3>& a, int n) = 0;
    virtual void setPoints(const std::vector<vec3>& p) = 0;   // for MODE_CUBE
    // kind 0: HDR lightmap, 1: directional (-1..1) lightmap, 2: HDR image with albedo and normal. In place. Returns false if there is no denoiser.
    virtual bool denoise(std::vector<vec3>& img, int w, int h, int kind, std::vector<vec3>* alb, std::vector<vec3>* nrm) { return false; }
};
BakeBackend* makeCpu(); BakeBackend* makeGpu();
void fillBake(BParams& P, const Level& L);
template <class F> void par(int n, F f, int threads = 0) { int T = threads ? threads : (int)std::thread::hardware_concurrency(); if (T > n) T = n; if (T < 1) T = 1; std::vector<std::thread> t; for (int k = 0; k < T; k++) t.emplace_back([=, &f] { for (int i = k; i < n; i += T) f(i); }); for (auto& x : t) x.join(); }
