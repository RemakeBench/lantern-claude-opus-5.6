// OptiX host side: acceleration structures, launch, denoise, post, readback.
#include <OpenImageDenoise/oidn.hpp>
#include <cuda_runtime.h>
#include <optix.h>
#include <optix_function_table_definition.h>
#include <optix_stack_size.h>
#include <optix_stubs.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include "backend.h"
#include "kernels.h"
#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(10); } } while (0)
#define OX(x) do { OptixResult r_ = (x); if (r_ != OPTIX_SUCCESS) { fprintf(stderr, "OptiX error %d (%s) at %s:%d\n", r_, optixGetErrorName(r_), __FILE__, __LINE__); exit(11); } } while (0)

struct DBuf { void* p = nullptr; size_t cap = 0; void need(size_t n) { if (n <= cap) return; if (p) cudaFree(p); cap = n + n / 8 + 64; CK(cudaMalloc(&p, cap)); } void up(const void* s, size_t n) { need(n ? n : 1); if (n) CK(cudaMemcpy(p, s, n, cudaMemcpyHostToDevice)); } void free() { if (p) cudaFree(p); p = nullptr; cap = 0; } CUdeviceptr d() const { return (CUdeviceptr)p; } };
template <class T> struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) Rec { char h[OPTIX_SBT_RECORD_HEADER_SIZE]; T d; };
struct Empty { int x; };

struct GpuMesh { DBuf P, V, I, M, gas; OptixTraversableHandle h = 0; };
struct GpuBackend : Backend {
    OptixDeviceContext ctx = nullptr; OptixPipeline pipe = nullptr; OptixShaderBindingTable sbt{}; DBuf sbtBuf, paramBuf, instBuf, optInst, iasBuf, iasTmp, matBuf, lightBuf, texBuf, meshBuf, gasTmp;
    std::vector<GpuMesh> gm; std::vector<int> ver; std::vector<MeshGPU> mg; std::vector<InstGPU> ig; std::vector<uint64_t> to; std::vector<cudaArray_t> ta; std::vector<Tex> tex;
    DBuf acc, alb, nrm, out, ldr; RenderOpts op; int done = 0; EarthMaps em; DBuf env; std::vector<DBuf> pyr; std::string ident;
    oidn::DeviceRef od; oidn::FilterRef of; int ow = 0, oh = 0; double tTrace = 0;
    const char* name() override { return ident.c_str(); }
    GpuBackend() {
        CK(cudaInitDevice(0, 0, 0)); CK(cudaSetDevice(0)); cudaDeviceProp pr; CK(cudaGetDeviceProperties(&pr, 0)); OX(optixInit()); OptixDeviceContextOptions o{}; o.logCallbackLevel = 2; o.logCallbackFunction = [](unsigned l, const char* t, const char* m, void*) { fprintf(stderr, "[optix %u %s] %s\n", l, t, m); };
        OX(optixDeviceContextCreate(0, &o, &ctx)); unsigned rt = 0; optixDeviceContextGetProperty(ctx, OPTIX_DEVICE_PROPERTY_RTCORE_VERSION, &rt, sizeof rt); unsigned ser = 0; optixDeviceContextGetProperty(ctx, OPTIX_DEVICE_PROPERTY_SHADER_EXECUTION_REORDERING, &ser, sizeof ser);
        int drv = 0; cudaDriverGetVersion(&drv); char b[256]; snprintf(b, sizeof b, "GPU backend: %s, %.1f GB, OptiX %d.%d, RT cores v%u.%u, SER %s, CUDA driver %d", pr.name, pr.totalGlobalMem / 1e9, OPTIX_VERSION / 10000, (OPTIX_VERSION % 10000) / 100, rt / 10, rt % 10, ser ? "yes" : "no", drv); ident = b; printf("%s\n", b); fflush(stdout);
        OptixModuleCompileOptions mo{}; mo.optLevel = OPTIX_COMPILE_OPTIMIZATION_LEVEL_3; mo.debugLevel = OPTIX_COMPILE_DEBUG_LEVEL_NONE; OptixPipelineCompileOptions po{}; po.traversableGraphFlags = OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_SINGLE_LEVEL_INSTANCING; po.numPayloadValues = 0; po.numAttributeValues = 2; po.pipelineLaunchParamsVariableName = "params"; po.usesPrimitiveTypeFlags = OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;
        std::ifstream f(LANTERN_PTX, std::ios::binary); std::string ir((std::istreambuf_iterator<char>(f)), {}); if (ir.empty()) { fprintf(stderr, "cannot read %s\n", LANTERN_PTX); exit(12); } char log[8192]; size_t ls = sizeof log; OptixModule mod; OptixResult r = optixModuleCreate(ctx, &mo, &po, ir.data(), ir.size(), log, &ls, &mod); if (r != OPTIX_SUCCESS) { fprintf(stderr, "module: %s\n", log); OX(r); }
        OptixProgramGroupOptions go{}; OptixProgramGroupDesc d[3]{}; d[0].kind = OPTIX_PROGRAM_GROUP_KIND_RAYGEN; d[0].raygen = {mod, "__raygen__path"}; d[1].kind = OPTIX_PROGRAM_GROUP_KIND_MISS; d[1].miss = {mod, "__miss__none"}; d[2].kind = OPTIX_PROGRAM_GROUP_KIND_HITGROUP; OptixProgramGroup pg[3]; ls = sizeof log; OX(optixProgramGroupCreate(ctx, d, 3, &go, log, &ls, pg));
        OptixPipelineLinkOptions lo{}; lo.maxTraceDepth = 1; ls = sizeof log; r = optixPipelineCreate(ctx, &po, &lo, pg, 3, log, &ls, &pipe); if (r != OPTIX_SUCCESS) { fprintf(stderr, "pipeline: %s\n", log); OX(r); }
        OptixStackSizes ss{}; for (auto g : pg) OX(optixUtilAccumulateStackSizes(g, &ss, pipe)); unsigned a1, a2, a3; OX(optixUtilComputeStackSizes(&ss, 1, 0, 0, &a1, &a2, &a3)); OX(optixPipelineSetStackSize(pipe, a1, a2, a3, 2));
        Rec<Empty> rec[3]{}; for (int i = 0; i < 3; i++) OX(optixSbtRecordPackHeader(pg[i], &rec[i])); sbtBuf.up(rec, sizeof rec); sbt.raygenRecord = sbtBuf.d(); sbt.missRecordBase = sbtBuf.d() + sizeof(Rec<Empty>); sbt.missRecordStrideInBytes = sizeof(Rec<Empty>); sbt.missRecordCount = 1; sbt.hitgroupRecordBase = sbtBuf.d() + 2 * sizeof(Rec<Empty>); sbt.hitgroupRecordStrideInBytes = sizeof(Rec<Empty>); sbt.hitgroupRecordCount = 1;
        od = oidn::newCUDADevice(0, nullptr); od.commit(); const char* em_; if (od.getError(em_) != oidn::Error::None) { fprintf(stderr, "OIDN: %s\n", em_); exit(13); }
    }
    void buildMesh(const Mesh& m, GpuMesh& g, MeshGPU& o) {
        std::vector<VAttr> va; packMesh(m, va); g.P.up(m.P.data(), m.P.size() * 12); g.V.up(va.data(), va.size() * sizeof(VAttr)); g.I.up(m.I.data(), m.I.size() * 4); g.M.up(m.M.data(), m.M.size() * 2);
        o = {(const vec3*)g.P.p, (const VAttr*)g.V.p, (const uint32_t*)g.I.p, (const uint16_t*)g.M.p}; if (m.M.empty()) { g.h = 0; return; }
        OptixBuildInput bi{}; bi.type = OPTIX_BUILD_INPUT_TYPE_TRIANGLES; CUdeviceptr vb = g.P.d(); unsigned fl = OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT; auto& t = bi.triangleArray; t.vertexBuffers = &vb; t.numVertices = (unsigned)m.P.size(); t.vertexFormat = OPTIX_VERTEX_FORMAT_FLOAT3; t.vertexStrideInBytes = 12; t.indexBuffer = g.I.d(); t.numIndexTriplets = (unsigned)m.M.size(); t.indexFormat = OPTIX_INDICES_FORMAT_UNSIGNED_INT3; t.indexStrideInBytes = 12; t.flags = &fl; t.numSbtRecords = 1;
        OptixAccelBuildOptions bo{}; bo.buildFlags = OPTIX_BUILD_FLAG_ALLOW_COMPACTION | OPTIX_BUILD_FLAG_PREFER_FAST_TRACE; bo.operation = OPTIX_BUILD_OPERATION_BUILD; OptixAccelBufferSizes bs; OX(optixAccelComputeMemoryUsage(ctx, &bo, &bi, 1, &bs)); gasTmp.need(bs.tempSizeInBytes); DBuf raw; raw.need(bs.outputSizeInBytes); DBuf cs; cs.need(8); OptixAccelEmitDesc ed{cs.d(), OPTIX_PROPERTY_TYPE_COMPACTED_SIZE};
        OX(optixAccelBuild(ctx, 0, &bo, &bi, 1, gasTmp.d(), bs.tempSizeInBytes, raw.d(), bs.outputSizeInBytes, &g.h, &ed, 1)); CK(cudaDeviceSynchronize()); size_t c = 0; CK(cudaMemcpy(&c, cs.p, 8, cudaMemcpyDeviceToHost)); g.gas.free(); CK(cudaMalloc(&g.gas.p, c)); g.gas.cap = c; OX(optixAccelCompact(ctx, 0, g.h, g.gas.d(), c, &g.h)); CK(cudaDeviceSynchronize()); raw.free(); cs.free();
    }
    void refresh(Scene& sc) { bool ch = false; for (size_t i = 0; i < ver.size() && i < sc.version.size(); i++) if (ver[i] != sc.version[i]) { buildMesh(sc.meshes[i], gm[i], mg[i]); ver[i] = sc.version[i]; ch = true; } if (ch) meshBuf.up(mg.data(), mg.size() * sizeof(MeshGPU)); }
    void textures(Scene& sc) {
        bool ch = false, same = sc.images.size() == ta.size(); if (same) for (size_t i = 0; i < ta.size(); i++) if (tex[i].w != sc.images[i].w || tex[i].h != sc.images[i].h) same = false;
        if (!same) { for (auto t : to) if (t) cudaDestroyTextureObject(t); for (auto a : ta) if (a) cudaFreeArray(a); to.assign(sc.images.size(), 0); ta.assign(sc.images.size(), nullptr); tex.assign(std::max<size_t>(1, sc.images.size()), Tex{}); for (auto& i : sc.images) i.dirty = true; ch = true; }
        for (size_t i = 0; i < sc.images.size(); i++) { Image& im = sc.images[i]; if (!im.dirty) continue; im.dirty = false; if (!ta[i]) { cudaChannelFormatDesc cd = cudaCreateChannelDesc<uchar4>(); CK(cudaMallocArray(&ta[i], &cd, im.w, im.h)); cudaResourceDesc rd{}; rd.resType = cudaResourceTypeArray; rd.res.array.array = ta[i]; cudaTextureDesc td{}; td.addressMode[0] = td.addressMode[1] = cudaAddressModeClamp; td.filterMode = cudaFilterModeLinear; td.readMode = cudaReadModeNormalizedFloat; td.normalizedCoords = 1; cudaTextureObject_t t; CK(cudaCreateTextureObject(&t, &rd, &td, nullptr)); to[i] = t; tex[i].w = im.w; tex[i].h = im.h; tex[i].obj = t; ch = true; }
            CK(cudaMemcpy2DToArray(ta[i], 0, 0, im.px.data(), (size_t)im.w * 4, (size_t)im.w * 4, im.h, cudaMemcpyHostToDevice)); }
        if (ch || !texBuf.p) texBuf.up(tex.data(), tex.size() * sizeof(Tex));
    }
    void begin(Scene& sc, const RenderOpts& o) override {
        op = o; done = 0; tTrace = 0; size_t n = (size_t)o.w * o.h * 12; acc.need(n); alb.need(n); nrm.need(n); out.need(n); CK(cudaMemset(acc.p, 0, n)); CK(cudaMemset(alb.p, 0, n)); CK(cudaMemset(nrm.p, 0, n));
        if (sc.meshesDirty) { for (auto& g : gm) { g.P.free(); g.V.free(); g.I.free(); g.M.free(); g.gas.free(); } gm.assign(sc.meshes.size(), {}); mg.assign(sc.meshes.size(), {}); for (size_t i = 0; i < gm.size(); i++) buildMesh(sc.meshes[i], gm[i], mg[i]); ver = sc.version; meshBuf.up(mg.data(), mg.size() * sizeof(MeshGPU)); gasTmp.free(); sc.meshesDirty = false; }
        matBuf.up(sc.mats.data(), sc.mats.size() * sizeof(Mat));
    }
    void slice(Scene& sc, const Camera& c0, const Camera& c1, int s0, int n) override {
        refresh(sc); textures(sc); buildInstances(sc, ig); instBuf.up(ig.data(), ig.size() * sizeof(InstGPU)); std::vector<OptixInstance> oi; oi.reserve(ig.size());
        for (size_t i = 0; i < ig.size(); i++) { if (instHidden(sc, i) || !gm[ig[i].mesh].h) continue; OptixInstance q{}; memcpy(q.transform, ig[i].o2w.m, 48); q.instanceId = (unsigned)i; q.visibilityMask = sc.inst[i].mask & 255; q.flags = OPTIX_INSTANCE_FLAG_DISABLE_ANYHIT; q.traversableHandle = gm[ig[i].mesh].h; oi.push_back(q); }
        optInst.up(oi.data(), oi.size() * sizeof(OptixInstance)); OptixBuildInput bi{}; bi.type = OPTIX_BUILD_INPUT_TYPE_INSTANCES; bi.instanceArray.instances = oi.empty() ? 0 : optInst.d(); bi.instanceArray.numInstances = (unsigned)oi.size(); OptixAccelBuildOptions bo{}; bo.buildFlags = OPTIX_BUILD_FLAG_PREFER_FAST_TRACE; bo.operation = OPTIX_BUILD_OPERATION_BUILD; OptixAccelBufferSizes bs; OX(optixAccelComputeMemoryUsage(ctx, &bo, &bi, 1, &bs)); iasTmp.need(bs.tempSizeInBytes); iasBuf.need(bs.outputSizeInBytes);
        OptixTraversableHandle ias = 0; OX(optixAccelBuild(ctx, 0, &bo, &bi, 1, iasTmp.d(), bs.tempSizeInBytes, iasBuf.d(), bs.outputSizeInBytes, &ias, nullptr, 0));
        std::vector<Light> L = sc.lights; for (auto& l : L) l.power = lightPower(l); lightBuf.up(L.data(), L.size() * sizeof(Light));
        Params P; fillParams(P, sc, op); P.cam0 = c0; P.cam1 = c1; P.spp0 = s0; P.sppN = n; P.accum = (vec3*)acc.p; P.albedo = (vec3*)alb.p; P.normal = (vec3*)nrm.p; P.meshes = (const MeshGPU*)meshBuf.p; P.inst = (const InstGPU*)instBuf.p; P.mats = (const Mat*)matBuf.p; P.lights = (const Light*)lightBuf.p; P.tex = (const Tex*)texBuf.p; P.handle = ias;
        if (P.earth.on == 1) { kEarthGen(em, P.earth, 16384); P.earth.texA = em.texA; P.earth.texB = em.texB; P.earth.envW = 256; P.earth.envH = 128; env.need(256 * 128 * 16); P.earth.envLo = nullptr; kEarthEnv(P.earth, (vec4*)env.p, 256, 128); P.earth.envLo = (const vec4*)env.p; }
        paramBuf.up(&P, sizeof P); auto t0 = std::chrono::steady_clock::now(); OX(optixLaunch(pipe, 0, paramBuf.d(), sizeof P, &sbt, op.w, op.h, 1)); CK(cudaDeviceSynchronize()); tTrace += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); done += n;
    }
    void finish(Scene& sc, std::vector<uint8_t>& rgb) override {
        auto t0 = std::chrono::steady_clock::now(); kResolve((vec3*)acc.p, (vec3*)alb.p, (vec3*)nrm.p, op.w * op.h, 1.f / done); vec3* src = (vec3*)acc.p;
        if (op.denoise) {
            if (ow != op.w || oh != op.h) {   // prefilter the guide layers, then denoise colour with clean guides
                ow = op.w; oh = op.h; size_t n = (size_t)ow * oh * 12; of = od.newFilter("RT"); auto bc = od.newBuffer(acc.p, n), ba = od.newBuffer(alb.p, n), bn = od.newBuffer(nrm.p, n), bo = od.newBuffer(out.p, n); of.setImage("color", bc, oidn::Format::Float3, ow, oh); of.setImage("albedo", ba, oidn::Format::Float3, ow, oh); of.setImage("normal", bn, oidn::Format::Float3, ow, oh); of.setImage("output", bo, oidn::Format::Float3, ow, oh); of.set("hdr", true); of.set("cleanAux", true); of.set("quality", oidn::Quality::High); of.commit();
            }
            of.set("inputScale", sc.exposure); of.commit(); of.execute(); const char* e; if (od.getError(e) != oidn::Error::None) fprintf(stderr, "OIDN: %s\n", e); src = (vec3*)out.p;
        }
        double tD = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        PostP q{op.w, op.h, op.frame, sc.exposure, sc.bloom, sc.flare, sc.vignette, sc.visor, .011f, {0, 0}, sc.saturation}; PostBuf B{}; int w = op.w, h = op.h; if (pyr.size() < 20) pyr.resize(20);
        for (int l = 0; l < 10 && w > 12 && h > 7; l++) { w = (w + 1) / 2; h = (h + 1) / 2; pyr[2 * l].need((size_t)w * h * 12); pyr[2 * l + 1].need((size_t)(w + 4) * (h + 4) * 12); B.lv[l] = (vec3*)pyr[2 * l].p; B.tmp[l] = (vec3*)pyr[2 * l + 1].p; B.lw[l] = w; B.lh[l] = h; B.n = l + 1; }
        ldr.need((size_t)op.w * op.h * 3); kPost(q, src, B, (uint8_t*)ldr.p); rgb.resize((size_t)op.w * op.h * 3); CK(cudaMemcpy(rgb.data(), ldr.p, rgb.size(), cudaMemcpyDeviceToHost)); overlayTitle(sc, op.w, op.h, rgb);
        double tA = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf("  trace %.3fs denoise %.3fs post %.3fs\n", tTrace, tD, tA - tD);
    }
};
std::unique_ptr<Backend> makeGpuBackend() { return std::make_unique<GpuBackend>(); }
