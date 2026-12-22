// Scene container: meshes, instances, materials, lights, textures, camera, sky.
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "mesh.h"
#include "../render/shared.h"

struct Image {              // RGBA8
    int w = 0, h = 0; std::vector<uint8_t> px; bool dirty = true;
    void resize(int W, int H) { w = W; h = H; px.assign((size_t)W * H * 4, 0); }
};

struct Inst {
    int mesh = 0; Xf xf{};
    float seed = 0;            // decorrelates procedural wear between copies
    float emit = 1;            // multiplies emission of MK_EMIT / MK_SCREEN materials in this instance
    float tint = 0;            // -1..1 colour variation (scaled by material tint)
    int mask = MASK_SOLID; int light = -1; int mat = -1;  // mat: override every triangle's material
    bool hidden = false;
    int follow = -1;           // internal: glass/ink/water part split off from instance `follow`
};

struct Scene {
    std::deque<Mesh> meshes;
    std::vector<Inst> inst;
    std::vector<Mat> mats;
    std::vector<Light> lights;
    std::vector<Image> images;
    std::map<std::string, int> names;           // instance name -> index
    Camera cam; EarthP earth; Medium med;
    vec3 sunDir{0, 1, 0}, sunL{0, 0, 0}; float sunVol = 0, sunGobo = 0, sunSize = .27f; vec3 beamO{0, 0, 0}; float beamStep = 0, beamR = .2f, beamK = 0; vec3 wetO{0, 0, 0}, wetD{0, 0, 1}; float wetR = 0;   // sunSize: angular radius in degrees
    vec3 ambient{0, 0, 0};
    float exposure = 1.f; int maxDepth = 6; float clampIndirect = 12.f;
    float visor = 0;                             // helmet visor edge amount (post)
    float fade = 1, title = 0;                   // post: fade to black, title card alpha
    float bloom = .05f, flare = 0; float vignette = .25f, saturation = 1.32f;
    bool meshesDirty = true;

    Scene();                                     // installs the material palette (see mats.h)
    int mesh(const std::string& name) { meshes.emplace_back(); meshes.back().name = name; return (int)meshes.size() - 1; }
    // Pen that draws into mesh `id`
    Pen pen(int id, int mat = 0) { Pen p; p.m = &meshes[id]; p.mat = mat; return p; }
    int add(int mesh, const Xf& xf, float seed = -1, const std::string& name = "");
    int find(const std::string& n) const { auto i = names.find(n); return i == names.end() ? -1 : i->second; }
    Inst& operator[](const std::string& n) { return inst.at(find(n)); }
    int mat(const Mat& m) { mats.push_back(m); return (int)mats.size() - 1; }
    // lights
    int rectLight(vec3 pos, vec3 normal, vec3 upv, float w, float h, vec3 radiance, float vol = 0);
    int sphereLight(vec3 pos, float r, vec3 radiance, float vol = 0);
    int spotLight(vec3 pos, vec3 dir, float radius, float innerDeg, float outerDeg, vec3 intensity, float vol = 0);
    int tubeLight(vec3 a, vec3 b, float r, vec3 radiance, float vol = 0);
    int image(int w, int h) { images.emplace_back(); images.back().resize(w, h); return (int)images.size() - 1; }
    // Splits glass, printed ink and water triangles into their own instances (they need different ray masks). Called by the
    // viewer/film after a set is built; instance indices handed out by add() stay valid.
    void finalize();
    // Call after editing a mesh's vertices in place (same triangle count or not): re-uploads just that mesh.
    void touch(int meshId) { if (meshId < (int)version.size()) version[meshId]++; }
    std::vector<int> version;                    // per mesh
    size_t triCount() const; size_t triInstanced() const;
};
