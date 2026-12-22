#pragma once
#include <memory>
#include <vector>
#include "../core/scene.h"
struct RenderOpts { int w = 320, h = 180, spp = 4, slices = 1; bool clay = false, denoise = true; int frame = 0; bool aovOnly = false; };
struct Backend {
    virtual ~Backend() {}
    virtual const char* name() = 0;
    // Uploads whatever changed (meshes when sc.meshesDirty, materials, textures flagged dirty) and starts a frame.
    virtual void begin(Scene& sc, const RenderOpts& o) = 0;
    // Renders samples [s0, s0+n) with the instance transforms currently in sc; camera moves c0 -> c1 during the slice.
    virtual void slice(Scene& sc, const Camera& c0, const Camera& c1, int s0, int n) = 0;
    // Denoise, bloom, tone map; returns 8-bit RGB.
    virtual void finish(Scene& sc, std::vector<uint8_t>& rgb) = 0;
};
std::unique_ptr<Backend> makeCpuBackend();
std::unique_ptr<Backend> makeGpuBackend();   // only in GPU builds
void fillParams(Params& P, const Scene& sc, const RenderOpts& o);
void packMesh(const Mesh& m, std::vector<VAttr>& v);
void buildInstances(const Scene& sc, std::vector<InstGPU>& out);
bool instHidden(const Scene& sc, size_t i);
float lightPower(const Light& l);
void overlayTitle(const Scene& sc, int w, int h, std::vector<uint8_t>& rgb);
