// OptiX device program: one raygen that runs the shared path integrator. All shading happens here; hit groups are empty and
// results are read from the hit object, which also lets RTX 40+ GPUs reorder threads by what they hit.
#include <optix.h>
#include "shade.h"

extern "C" { __constant__ __align__(16) unsigned char params[sizeof(Params)]; }   // raw storage: Params has default member values
#define LP (*reinterpret_cast<const Params*>(params))
static __forceinline__ __device__ float3 f3(vec3 v) { return make_float3(v.x, v.y, v.z); }

struct OptixTr {
    template <bool SORT> __device__ __forceinline__ bool trace(vec3 o, vec3 d, float tmax, int mask, Hit& h) {
        optixTraverse(LP.handle, f3(o), f3(d), 0.f, tmax, 0.f, OptixVisibilityMask(mask), OPTIX_RAY_FLAG_DISABLE_ANYHIT | OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT, 0, 1, 0);
        if (SORT) optixReorder();
        if (!optixHitObjectIsHit()) return false;
        h.t = optixHitObjectGetRayTmax(); h.inst = optixHitObjectGetInstanceId(); h.prim = optixHitObjectGetPrimitiveIndex();
        h.b1 = __uint_as_float(optixHitObjectGetAttribute_0()); h.b2 = __uint_as_float(optixHitObjectGetAttribute_1());
        return true;
    }
    __device__ __forceinline__ bool closest(vec3 o, vec3 d, float tmax, int mask, Hit& h) { return trace<true>(o, d, tmax, mask, h); }
    __device__ __forceinline__ bool probe(vec3 o, vec3 d, float tmax, int mask, Hit& h) { return trace<false>(o, d, tmax, mask, h); }
    __device__ __forceinline__ bool occluded(vec3 o, vec3 d, float tmax) {
        if (!(tmax > 0)) return false;
        optixTraverse(LP.handle, f3(o), f3(d), 0.f, tmax, 0.f, OptixVisibilityMask(MASK_SOLID | MASK_SHADOWONLY), OPTIX_RAY_FLAG_DISABLE_ANYHIT | OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT | OPTIX_RAY_FLAG_TERMINATE_ON_FIRST_HIT, 0, 1, 0);
        return optixHitObjectIsHit();
    }
};

extern "C" __global__ void __raygen__path() {
    const uint3 ix = optixGetLaunchIndex(); const int x = ix.x, y = ix.y; const size_t k = (size_t)y * LP.w + x;
    OptixTr tr; vec3 L = v3(0), a = v3(0), n = v3(0);
    for (int s = 0; s < LP.sppN; s++) { SampleOut r = tracePath(LP, tr, x, y, LP.spp0 + s); L += r.L; a += r.alb; n += r.nrm; }
    LP.accum[k] += L; LP.albedo[k] += a; LP.normal[k] += n;
}
extern "C" __global__ void __miss__none() {}
