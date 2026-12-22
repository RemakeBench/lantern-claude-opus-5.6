// Mac smoke test of the Earth export at a small size (no GPU): earth_cpu <region> <map n> <out n> <out prefix>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb/stb_image_write.h"
#include "../src/earth_export.h"
int main(int c, char** a) {
    int reg = atoi(a[1]), n = atoi(a[2]), N = atoi(a[3]); std::vector<vec4> A((size_t)n * n), B((size_t)n * n); EarthP E; E.region = reg; E.cpuA = A.data(); E.cpuB = B.data(); E.mapN = n;
    auto par = [](int cnt, auto f) { std::vector<std::thread> t; int T = 4; for (int k = 0; k < T; k++) t.emplace_back([=] { for (int i = k; i < cnt; i += T) f(i); }); for (auto& x : t) x.join(); };
    par(n, [&, reg, n](int y) { for (int x = 0; x < n; x++) { float u = (x + .5f) / n, v = (y + .5f) / n; A[(size_t)y * n + x] = earthCloudTexel(reg, u, v); B[(size_t)y * n + x] = earthGroundTexel(reg, u, v); } });
    std::vector<uint8_t> px((size_t)N * N * 15); par(N, [&](int y) { for (int x = 0; x < N; x++) earthEncode(earthSample(E, filmDaySun(), (x + .5f) / N, 1.f - (y + .5f) / N), 1.f, &px[((size_t)y * N + x) * 15]); });
    for (int m = 0; m < 5; m++) { std::vector<uint8_t> q((size_t)N * N * 3); double av[3] = {}; int mx[3] = {}; for (size_t i = 0; i < (size_t)N * N; i++) for (int k = 0; k < 3; k++) { int w = q[3 * i + k] = px[15 * i + 3 * m + k]; av[k] += w; mx[k] = w > mx[k] ? w : mx[k]; } stbi_write_png((std::string(a[4]) + "_r" + a[1] + "_" + earthMapName(m) + ".png").c_str(), N, N, 3, q.data(), N * 3); printf("r%d %-8s mean %.1f %.1f %.1f max %d %d %d\n", reg, earthMapName(m), av[0] / N / N, av[1] / N / N, av[2] / N / N, mx[0], mx[1], mx[2]); }
}
