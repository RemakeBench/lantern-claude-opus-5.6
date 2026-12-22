// OptiX device program: one raygen that runs the shared integrator, and an any-hit program for cut-out textures.
#include <optix.h>
#include "bake_shade.h"
extern "C" { __constant__ __align__(16) unsigned char params[sizeof(BParams)]; }   // raw storage: BParams has default member values
#define LP (*reinterpret_cast<const BParams*>(params))
static __forceinline__ __device__ float3 f3(vec3 v) { return make_float3(v.x, v.y, v.z); }
struct OptixTr {
    __device__ __forceinline__ bool got(Hit& h) const { if (!optixHitObjectIsHit()) return false; h.t = optixHitObjectGetRayTmax(); h.inst = optixHitObjectGetInstanceId(); h.prim = optixHitObjectGetPrimitiveIndex(); h.b1 = __uint_as_float(optixHitObjectGetAttribute_0()); h.b2 = __uint_as_float(optixHitObjectGetAttribute_1()); return true; }
    __device__ __forceinline__ bool gotLevel(Hit& h) const { if (!got(h)) return false; const BTri t = LP.tris[h.inst][h.prim]; h.inst = t.inst; h.prim = t.prim; return true; }
    __device__ __forceinline__ bool closest(vec3 o, vec3 d, float tmax, Hit& h) const { optixTraverse(LP.scene, f3(o), f3(d), 0.f, tmax, 0.f, OptixVisibilityMask(255), OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT, 0, 1, 0); optixReorder(); return gotLevel(h); }
    __device__ __forceinline__ bool occluded(vec3 o, vec3 d, float tmax) const { if (!(tmax > 0)) return false; optixTraverse(LP.scene, f3(o), f3(d), 0.f, tmax, 0.f, OptixVisibilityMask(255), OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT | OPTIX_RAY_FLAG_TERMINATE_ON_FIRST_HIT, 0, 1, 0); return optixHitObjectIsHit(); }
    __device__ __forceinline__ bool uvHit(float x, float y, Hit& h) const { optixTraverse(LP.uvs, make_float3(x, y, -1.f), make_float3(0, 0, 1), 0.f, 2.f, 0.f, OptixVisibilityMask(255), OPTIX_RAY_FLAG_DISABLE_ANYHIT | OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT, 0, 1, 0); return got(h); }
};
extern "C" __global__ void __raygen__bake() { const uint3 ix = optixGetLaunchIndex(); OptixTr tr; launchPixel(LP, tr, (int)ix.x, (int)ix.y); }
extern "C" __global__ void __miss__none() {}
extern "C" __global__ void __anyhit__cut() { const float2 b = optixGetTriangleBarycentrics(); const BTri t = LP.tris[optixGetInstanceId()][optixGetPrimitiveIndex()]; if (meshTexel(LP, LP.meshes[LP.inst[t.inst].mesh], t.prim, b.x, b.y).w < .5f) optixIgnoreIntersection(); }
