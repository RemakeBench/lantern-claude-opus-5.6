// Plain CUDA kernels: frame resolve, camera post chain, Earth map synthesis.
#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <cuda_fp16.h>
#include "kernels.h"
#include "earth.h"
#include "earthgen.h"
#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(10); } } while (0)

template <class F> __global__ void forKernel(F f, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) f(i); }
struct GpuFor { template <class F> void operator()(int n, F f) const { forKernel<<<(n + 255) / 256, 256>>>(f, n); CK(cudaGetLastError()); } };

void kResolve(vec3* c, vec3* a, vec3* n, int count, float inv) { GpuFor{}(count, [=] __device__(int i) { c[i] = c[i] * inv; a[i] = vmin(a[i] * inv, v3(1)); n[i] = n[i] * inv; }); CK(cudaDeviceSynchronize()); }
void kPost(const PostP& q, vec3* hdr, PostBuf B, uint8_t* out) { postProcess(GpuFor{}, q, hdr, B, out); CK(cudaDeviceSynchronize()); }

static uint64_t makeTex(cudaArray_t arr) {
    cudaResourceDesc rd{}; rd.resType = cudaResourceTypeArray; rd.res.array.array = arr; cudaTextureDesc td{}; td.addressMode[0] = td.addressMode[1] = cudaAddressModeClamp; td.filterMode = cudaFilterModeLinear; td.readMode = cudaReadModeElementType; td.normalizedCoords = 1;
    cudaTextureObject_t t = 0; CK(cudaCreateTextureObject(&t, &rd, &td, nullptr)); return (uint64_t)t;
}
// Fills a half-float RGBA array of n x n texels with f(u,v) row block by row block.
template <class F> static uint64_t fillMap(int n, cudaArray_t& arr, F f) {
    cudaChannelFormatDesc cd = cudaCreateChannelDescHalf4(); CK(cudaMallocArray(&arr, &cd, n, n)); const int rows = 512; __half* buf; CK(cudaMalloc(&buf, (size_t)n * rows * 8));
    for (int y0 = 0; y0 < n; y0 += rows) {
        int r = n - y0 < rows ? n - y0 : rows; __half* b = buf; GpuFor{}(n * r, [=] __device__(int i) { int x = i % n, y = y0 + i / n; vec4 v = f((x + .5f) / n, (y + .5f) / n); b[4 * i] = __float2half_rn(v.x); b[4 * i + 1] = __float2half_rn(v.y); b[4 * i + 2] = __float2half_rn(v.z); b[4 * i + 3] = __float2half_rn(v.w); });
        CK(cudaDeviceSynchronize()); CK(cudaMemcpy2DToArray(arr, 0, y0, buf, (size_t)n * 8, (size_t)n * 8, r, cudaMemcpyDeviceToDevice));
    }
    CK(cudaFree(buf)); return makeTex(arr);
}
void kEarthGen(EarthMaps& m, const EarthP& E, int n) {
    if (m.region == E.region && m.n == n) return;
    if (m.texA) { cudaDestroyTextureObject(m.texA); cudaDestroyTextureObject(m.texB); cudaFreeArray((cudaArray_t)m.arrA); cudaFreeArray((cudaArray_t)m.arrB); }
    int reg = E.region; cudaArray_t a, b;
    m.texA = fillMap(n, a, [=] __device__(float u, float v) { return earthCloudTexel(reg, u, v); });
    m.texB = fillMap(n / 2, b, [=] __device__(float u, float v) { return earthGroundTexel(reg, u, v); });
    m.arrA = a; m.arrB = b; m.n = n; m.region = reg;
}
void kEarthEnv(const EarthP& E0, vec4* env, int w, int h) { EarthP E = E0; GpuFor{}(w * h, [=] __device__(int i) { vec3 d = envDir((i % w + .5f) / w, (i / w + .5f) / h, E); vec3 c = v3(0); for (int k = 0; k < 4; k++) c += skyFull(E, v3(0), d, (k + .5f) / 4, true) * .25f; env[i] = v4(c.x, c.y, c.z, 0); }); CK(cudaDeviceSynchronize()); }
