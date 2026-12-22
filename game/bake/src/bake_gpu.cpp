// OptiX backend: acceleration structures for the level and for its lightmap charts, launches, OIDN.
#include <OpenImageDenoise/oidn.hpp>
#include <cuda_runtime.h>
#include <optix.h>
#include <optix_function_table_definition.h>
#include <optix_stack_size.h>
#include <optix_stubs.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include "level.h"
#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(10); } } while (0)
#define OX(x) do { OptixResult r_ = (x); if (r_ != OPTIX_SUCCESS) { fprintf(stderr, "OptiX error %d (%s) at %s:%d\n", r_, optixGetErrorName(r_), __FILE__, __LINE__); exit(11); } } while (0)
struct DBuf { void* p = nullptr; size_t cap = 0; void need(size_t n) { if (n <= cap) return; free(); cap = n + 64; CK(cudaMalloc(&p, cap)); } void up(const void* s, size_t n) { need(n ? n : 1); if (n) CK(cudaMemcpy(p, s, n, cudaMemcpyHostToDevice)); } void free() { if (p) cudaFree(p); p = nullptr; cap = 0; } CUdeviceptr d() const { return (CUdeviceptr)p; } };
template <class T> struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) Rec { char h[OPTIX_SBT_RECORD_HEADER_SIZE]; T d; };
struct Empty { int x; };
struct Gpu : BakeBackend {
    OptixDeviceContext ctx = nullptr; OptixPipeline pipe = nullptr; OptixShaderBindingTable sbt{}; DBuf sbtBuf, paramBuf, meshB, instB, lightB, sunB, texB, tmp, sE, sD, sAo, sCnt, sRej, sAl, sNm, atl, ptB; std::vector<DBuf> keep; OptixTraversableHandle hs = 0, hu = 0; const BTri* tris[2] = {}; BParams P; oidn::DeviceRef od;
    Gpu() {
        CK(cudaSetDevice(0)); cudaDeviceProp pr; CK(cudaGetDeviceProperties(&pr, 0)); OX(optixInit()); OptixDeviceContextOptions o{}; o.logCallbackLevel = 2; o.logCallbackFunction = [](unsigned l, const char* t, const char* m, void*) { fprintf(stderr, "[optix %u %s] %s\n", l, t, m); }; OX(optixDeviceContextCreate(0, &o, &ctx));
        printf("GPU backend: %s, %.1f GB, OptiX %d.%d\n", pr.name, pr.totalGlobalMem / 1e9, OPTIX_VERSION / 10000, OPTIX_VERSION % 10000 / 100); fflush(stdout);
        OptixModuleCompileOptions mo{}; mo.optLevel = OPTIX_COMPILE_OPTIMIZATION_LEVEL_3; mo.debugLevel = OPTIX_COMPILE_DEBUG_LEVEL_NONE; OptixPipelineCompileOptions po{}; po.traversableGraphFlags = OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_SINGLE_LEVEL_INSTANCING; po.numPayloadValues = 0; po.numAttributeValues = 2; po.pipelineLaunchParamsVariableName = "params"; po.usesPrimitiveTypeFlags = OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;
        std::ifstream f(BAKE_IR, std::ios::binary); std::string ir((std::istreambuf_iterator<char>(f)), {}); if (ir.empty()) { fprintf(stderr, "cannot read %s\n", BAKE_IR); exit(12); } char log[8192]; size_t ls = sizeof log; OptixModule mod; OptixResult r = optixModuleCreate(ctx, &mo, &po, ir.data(), ir.size(), log, &ls, &mod); if (r != OPTIX_SUCCESS) { fprintf(stderr, "module: %s\n", log); OX(r); }
        OptixProgramGroupOptions go{}; OptixProgramGroupDesc d[3]{}; d[0].kind = OPTIX_PROGRAM_GROUP_KIND_RAYGEN; d[0].raygen = {mod, "__raygen__bake"}; d[1].kind = OPTIX_PROGRAM_GROUP_KIND_MISS; d[1].miss = {mod, "__miss__none"}; d[2].kind = OPTIX_PROGRAM_GROUP_KIND_HITGROUP; d[2].hitgroup.moduleAH = mod; d[2].hitgroup.entryFunctionNameAH = "__anyhit__cut"; OptixProgramGroup pg[3]; ls = sizeof log; r = optixProgramGroupCreate(ctx, d, 3, &go, log, &ls, pg); if (r != OPTIX_SUCCESS) { fprintf(stderr, "groups: %s\n", log); OX(r); }
        OptixPipelineLinkOptions lo{}; lo.maxTraceDepth = 1; ls = sizeof log; r = optixPipelineCreate(ctx, &po, &lo, pg, 3, log, &ls, &pipe); if (r != OPTIX_SUCCESS) { fprintf(stderr, "pipeline: %s\n", log); OX(r); }
        OptixStackSizes ss{}; for (auto g : pg) OX(optixUtilAccumulateStackSizes(g, &ss, pipe)); unsigned a1, a2, a3; OX(optixUtilComputeStackSizes(&ss, 1, 0, 0, &a1, &a2, &a3)); OX(optixPipelineSetStackSize(pipe, a1, a2, a3, 2));
        Rec<Empty> rec[3]{}; for (int i = 0; i < 3; i++) OX(optixSbtRecordPackHeader(pg[i], &rec[i])); sbtBuf.up(rec, sizeof rec); const unsigned st = sizeof(Rec<Empty>); sbt.raygenRecord = sbtBuf.d(); sbt.missRecordBase = sbtBuf.d() + st; sbt.missRecordStrideInBytes = st; sbt.missRecordCount = 1; sbt.hitgroupRecordBase = sbtBuf.d() + 2 * st; sbt.hitgroupRecordStrideInBytes = st; sbt.hitgroupRecordCount = 1;
        od = oidn::newCUDADevice(0, nullptr); od.commit(); const char* e; if (od.getError(e) != oidn::Error::None) { fprintf(stderr, "OIDN: %s\n", e); exit(13); }
    }
    template <class T> T* hold(const std::vector<T>& v) { keep.emplace_back(); keep.back().up(v.data(), v.size() * sizeof(T)); return (T*)keep.back().p; }
    OptixTraversableHandle gas(CUdeviceptr vb, size_t nv, CUdeviceptr ib, size_t nt, unsigned fl) {
        OptixBuildInput bi{}; bi.type = OPTIX_BUILD_INPUT_TYPE_TRIANGLES; auto& t = bi.triangleArray; t.vertexBuffers = &vb; t.numVertices = (unsigned)nv; t.vertexFormat = OPTIX_VERTEX_FORMAT_FLOAT3; t.vertexStrideInBytes = 12; t.indexBuffer = ib; t.numIndexTriplets = (unsigned)nt; t.indexFormat = OPTIX_INDICES_FORMAT_UNSIGNED_INT3; t.indexStrideInBytes = 12; t.flags = &fl; t.numSbtRecords = 1;
        OptixAccelBuildOptions bo{}; bo.buildFlags = OPTIX_BUILD_FLAG_PREFER_FAST_TRACE; bo.operation = OPTIX_BUILD_OPERATION_BUILD; OptixAccelBufferSizes bs; OX(optixAccelComputeMemoryUsage(ctx, &bo, &bi, 1, &bs)); tmp.need(bs.tempSizeInBytes); keep.emplace_back(); keep.back().need(bs.outputSizeInBytes); OptixTraversableHandle h = 0; OX(optixAccelBuild(ctx, 0, &bo, &bi, 1, tmp.d(), bs.tempSizeInBytes, keep.back().d(), bs.outputSizeInBytes, &h, nullptr, 0)); CK(cudaDeviceSynchronize()); return h;
    }
    OptixTraversableHandle ias(std::vector<OptixInstance>& v) {
        DBuf ib; ib.up(v.data(), v.size() * sizeof(OptixInstance)); OptixBuildInput bi{}; bi.type = OPTIX_BUILD_INPUT_TYPE_INSTANCES; bi.instanceArray.instances = v.empty() ? 0 : ib.d(); bi.instanceArray.numInstances = (unsigned)v.size(); OptixAccelBuildOptions bo{}; bo.buildFlags = OPTIX_BUILD_FLAG_PREFER_FAST_TRACE; bo.operation = OPTIX_BUILD_OPERATION_BUILD; OptixAccelBufferSizes bs; OX(optixAccelComputeMemoryUsage(ctx, &bo, &bi, 1, &bs)); tmp.need(bs.tempSizeInBytes); keep.emplace_back(); keep.back().need(bs.outputSizeInBytes);
        OptixTraversableHandle h = 0; OX(optixAccelBuild(ctx, 0, &bo, &bi, 1, tmp.d(), bs.tempSizeInBytes, keep.back().d(), bs.outputSizeInBytes, &h, nullptr, 0)); CK(cudaDeviceSynchronize()); ib.free(); return h;
    }
    void init(const Level& L) override {
        size_t n = L.meshes.size(); std::vector<BMesh> mg(n); std::vector<OptixTraversableHandle> gu(n, 0);
        for (size_t i = 0; i < n; i++) { const LMesh& m = L.meshes[i]; mg[i] = {hold(m.P), hold(m.N), hold(m.UV), hold(m.LM), hold(m.I), m.color, m.tex, m.emit, m.flags}; if (m.I.empty()) continue;
            if (m.usedLm) { std::vector<vec3> f = m.charts(); DBuf b; b.up(f.data(), f.size() * 12); gu[i] = gas(b.d(), f.size(), (CUdeviceptr)mg[i].I, m.I.size() / 3, OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT); b.free(); } }
        // The level becomes two world-space meshes (solid, cut-out). Vertices sit on a 1/16384 m grid, so walls of different instances that meet in space share
        // exactly the same edge and no ray slips between them.
        std::vector<OptixInstance> a, u; for (int part = 0; part < 2; part++) {
            std::vector<vec3> V; std::vector<uint32_t> I; std::vector<BTri> T; for (size_t i = 0; i < L.inst.size(); i++) { const LMesh& m = L.meshes[L.inst[i].mesh]; if ((m.flags & BM_NOCAST) || ((m.flags & BM_ALPHA) != 0) != (part == 1)) continue; uint32_t b = (uint32_t)V.size(); for (auto& p : m.P) { vec3 q = L.inst[i].o2w.pt(p); V.push_back({rintf(q.x * 16384.f) / 16384.f, rintf(q.y * 16384.f) / 16384.f, rintf(q.z * 16384.f) / 16384.f}); } for (size_t t = 0; t < m.I.size() / 3; t++) { for (int k = 0; k < 3; k++) I.push_back(b + m.I[3 * t + k]); T.push_back({(uint32_t)i, (uint32_t)t}); } }
            tris[part] = hold(T); if (T.empty()) continue; DBuf vb, ib; vb.up(V.data(), V.size() * 12); ib.up(I.data(), I.size() * 4); OptixInstance q{}; const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; memcpy(q.transform, id, 48); q.instanceId = part; q.visibilityMask = 255; q.traversableHandle = gas(vb.d(), V.size(), ib.d(), T.size(), part ? OPTIX_GEOMETRY_FLAG_NONE : OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT); a.push_back(q); vb.free(); ib.free();
        }
        for (size_t i = 0; i < L.inst.size(); i++) { const BInst& in = L.inst[i]; OptixInstance q{}; q.instanceId = (unsigned)i; q.visibilityMask = 255; q.flags = OPTIX_INSTANCE_FLAG_NONE; if (in.lm && gu[in.mesh]) { float t[12] = {in.ls, 0, 0, in.lx, 0, in.ls, 0, in.ly, 0, 0, 1, 0}; memcpy(q.transform, t, 48); q.traversableHandle = gu[in.mesh]; u.push_back(q); } }
        hs = ias(a); hu = ias(u); std::vector<BTex> tx; for (auto& t : L.tex) { cudaArray_t ar; cudaChannelFormatDesc cd = cudaCreateChannelDesc<uchar4>(); CK(cudaMallocArray(&ar, &cd, t.w, t.h)); CK(cudaMemcpy2DToArray(ar, 0, 0, t.px.data(), (size_t)t.w * 4, (size_t)t.w * 4, t.h, cudaMemcpyHostToDevice)); cudaResourceDesc rd{}; rd.resType = cudaResourceTypeArray; rd.res.array.array = ar; cudaTextureDesc td{}; td.addressMode[0] = td.addressMode[1] = cudaAddressModeWrap; td.filterMode = cudaFilterModeLinear; td.readMode = cudaReadModeNormalizedFloat; td.normalizedCoords = 1; td.sRGB = 1; cudaTextureObject_t o; CK(cudaCreateTextureObject(&o, &rd, &td, nullptr)); tx.push_back({t.w, t.h, nullptr, (uint64_t)o}); }
        meshB.up(mg.data(), n * sizeof(BMesh)); instB.up(L.inst.data(), L.inst.size() * sizeof(BInst)); lightB.up(L.lights.data(), L.lights.size() * sizeof(BLight)); sunB.up(L.suns.data(), L.suns.size() * sizeof(BLight)); texB.up(tx.data(), tx.size() * sizeof(BTex)); tmp.free();
    }
    void start(BParams p) override {
        P = p; size_t n = (size_t)P.w * P.h; auto z = [&](DBuf& b, size_t bytes) { b.need(bytes); CK(cudaMemset(b.p, 0, bytes)); return b.p; }; P.E = (vec3*)z(sE, n * 12 * P.nG); P.D = (vec3*)z(sD, n * 12 * P.nG); P.cnt = (float*)z(sCnt, n * 4); if (P.mode == MODE_LM || P.mode == MODE_CUBE) { P.ao = (float*)z(sAo, n * 4); P.rej = (float*)z(sRej, n * 4); } else { P.alb = (vec3*)z(sAl, n * 12); P.nrm = (vec3*)z(sNm, n * 12); }
        P.meshes = (const BMesh*)meshB.p; P.inst = (const BInst*)instB.p; P.lights = (const BLight*)lightB.p; P.suns = (const BLight*)sunB.p; P.tex = (const BTex*)texB.p; P.atlas = (const vec3*)atl.p; P.pts = (const vec3*)ptB.p; P.tris[0] = tris[0]; P.tris[1] = tris[1]; P.scene = hs; P.uvs = hu;
    }
    void run(int s0, int n) override { P.spp0 = s0; P.sppN = n; paramBuf.up(&P, sizeof P); OX(optixLaunch(pipe, 0, paramBuf.d(), sizeof P, &sbt, P.w, P.h, 1)); CK(cudaDeviceSynchronize()); }
    void read(Sums& s) override {
        size_t n = (size_t)P.w * P.h; auto get = [&](auto& v, const DBuf& b, size_t c) { v.resize(c); CK(cudaMemcpy(v.data(), b.p, c * sizeof(v[0]), cudaMemcpyDeviceToHost)); }; get(s.E, sE, n * P.nG); get(s.D, sD, n * P.nG); get(s.cnt, sCnt, n); if (P.mode == MODE_LM || P.mode == MODE_CUBE) { get(s.ao, sAo, n); get(s.rej, sRej, n); sE.free(); sD.free(); } else { get(s.alb, sAl, n); get(s.nrm, sNm, n); }
    }
    void setAtlas(const std::vector<vec3>& a, int n) override { atl.up(a.data(), a.size() * 12); }
    void setPoints(const std::vector<vec3>& p) override { ptB.up(p.data(), p.size() * 12); }
    bool denoise(std::vector<vec3>& im, int w, int h, int kind, std::vector<vec3>* al, std::vector<vec3>* nm) override {
        size_t n = (size_t)w * h * 12; auto buf = [&](std::vector<vec3>& v) { auto b = od.newBuffer(n); b.write(0, n, v.data()); return b; }; auto c = buf(im), o = od.newBuffer(n); auto f = od.newFilter(kind == 2 ? "RT" : "RTLightmap"); f.setImage("color", c, oidn::Format::Float3, w, h); f.setImage("output", o, oidn::Format::Float3, w, h); oidn::BufferRef a, b;
        if (kind == 2) { a = buf(*al); b = buf(*nm); f.setImage("albedo", a, oidn::Format::Float3, w, h); f.setImage("normal", b, oidn::Format::Float3, w, h); f.set("hdr", true); f.set("cleanAux", true); } else f.set("directional", kind == 1);
        f.commit(); f.execute(); const char* e; if (od.getError(e) != oidn::Error::None) { fprintf(stderr, "OIDN: %s\n", e); return false; } o.read(0, n, im.data()); return true;
    }
};
BakeBackend* makeGpu() { return new Gpu; }
