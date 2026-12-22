// Exports the film's Earth as 4096 px maps: earthmaps <out dir> [size]. Needs only CUDA (no OptiX, no OIDN).
// Row 0 of every image is north, column 0 is west.
#include <cuda_fp16.h>
#include <cuda_runtime.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb/stb_image_write.h"
#include "earth_export.h"
#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(10); } } while (0)
template <class F> __global__ void forKernel(F f, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) f(i); }
template <class F> static void gpuFor(int n, F f) { forKernel<<<(n + 255) / 256, 256>>>(f, n); CK(cudaGetLastError()); }
// Same map synthesis and storage (half float, linear filter, clamp) as the film renderer.
template <class F> static uint64_t fillMap(int n, cudaArray_t& arr, F f) {
    cudaChannelFormatDesc cd = cudaCreateChannelDescHalf4(); CK(cudaMallocArray(&arr, &cd, n, n)); const int rows = 256; __half* buf; CK(cudaMalloc(&buf, (size_t)n * rows * 8));
    for (int y0 = 0; y0 < n; y0 += rows) {
        int r = n - y0 < rows ? n - y0 : rows; __half* b = buf; gpuFor(n * r, [=] __device__(int i) { int x = i % n, y = y0 + i / n; vec4 v = f((x + .5f) / n, (y + .5f) / n); b[4 * i] = __float2half_rn(v.x); b[4 * i + 1] = __float2half_rn(v.y); b[4 * i + 2] = __float2half_rn(v.z); b[4 * i + 3] = __float2half_rn(v.w); });
        CK(cudaDeviceSynchronize()); CK(cudaMemcpy2DToArray(arr, 0, y0, buf, (size_t)n * 8, (size_t)n * 8, r, cudaMemcpyDeviceToDevice));
    }
    CK(cudaFree(buf)); cudaResourceDesc rd{}; rd.resType = cudaResourceTypeArray; rd.res.array.array = arr; cudaTextureDesc td{}; td.addressMode[0] = td.addressMode[1] = cudaAddressModeClamp; td.filterMode = cudaFilterModeLinear; td.readMode = cudaReadModeElementType; td.normalizedCoords = 1;
    cudaTextureObject_t t = 0; CK(cudaCreateTextureObject(&t, &rd, &td, nullptr)); return (uint64_t)t;
}
int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "."; const int N = argc > 2 ? atoi(argv[2]) : 4096, A = 16384, K = A / N; auto t0 = std::chrono::steady_clock::now(); auto sec = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    cudaDeviceProp pr; CK(cudaGetDeviceProperties(&pr, 0)); printf("%s\n", pr.name); std::vector<std::vector<uint8_t>> img(3 * EARTH_MAPS);
    for (int reg = 0; reg < 3; reg++) {
        EarthP E; E.region = reg; cudaArray_t a, b; E.texA = fillMap(A, a, [=] __device__(float u, float v) { return earthCloudTexel(reg, u, v); }); E.texB = fillMap(A / 2, b, [=] __device__(float u, float v) { return earthGroundTexel(reg, u, v); });
        const int rows = 128; uint8_t* d; CK(cudaMalloc(&d, (size_t)N * rows * 15)); std::vector<uint8_t> h((size_t)N * N * 15); vec3 sun = filmDaySun();
        for (int y0 = 0; y0 < N; y0 += rows) {
            gpuFor(N * rows, [=] __device__(int i) { int x = i % N, y = y0 + i / N; EarthOut s{}; for (int j = 0; j < K; j++) for (int k = 0; k < K; k++) s = s + earthSample(E, sun, (x + (k + .5f) / K) / N, 1.f - (y + (j + .5f) / K) / N); earthEncode(s, 1.f / (K * K), d + (size_t)i * 15); });
            CK(cudaDeviceSynchronize()); CK(cudaMemcpy(h.data() + (size_t)y0 * N * 15, d, (size_t)N * rows * 15, cudaMemcpyDeviceToHost));
        }
        CK(cudaFree(d)); cudaDestroyTextureObject(E.texA); cudaDestroyTextureObject(E.texB); cudaFreeArray(a); cudaFreeArray(b);
        for (int m = 0; m < EARTH_MAPS; m++) {
            auto& q = img[reg * EARTH_MAPS + m]; q.resize((size_t)N * N * 3); double av[3] = {}; size_t top[3] = {}; for (size_t i = 0; i < (size_t)N * N; i++) for (int k = 0; k < 3; k++) { uint8_t w = q[3 * i + k] = h[15 * i + 3 * m + k]; av[k] += w; top[k] += w == 255; }
            printf("region %d %-8s mean %.2f %.2f %.2f  at 255: %zu %zu %zu\n", reg, earthMapName(m), av[0] / N / N, av[1] / N / N, av[2] / N / N, top[0], top[1], top[2]);
        }
        printf("region %d done at %.1fs\n", reg, sec()); fflush(stdout);
    }
    stbi_write_png_compression_level = 6; std::vector<std::thread> th;
    for (int reg = 0; reg < 3; reg++) for (int m = 0; m < EARTH_MAPS; m++) { if (reg == 0 && m == 4) continue; th.emplace_back([&, reg, m] { std::string f = dir + "/r" + std::to_string(reg) + "_" + earthMapName(m) + ".png"; if (!stbi_write_png(f.c_str(), N, N, 3, img[reg * EARTH_MAPS + m].data(), N * 3)) fprintf(stderr, "cannot write %s\n", f.c_str()); }); }
    for (auto& t : th) t.join(); printf("written at %.1fs\n", sec());
}
