// bake <level folder> <out folder> [--spp N] [--probe-spp N] [--view-spp N] [--cam name,x,y,z,lookx,looky,lookz[,fov]]... [--cpu] [--no-denoise] [--raw]
//      --look <bake folder>: bakes nothing, only draws the --cam views from an existing bake (quick, also with --cpu)
// Lightmaps (one irradiance atlas per light group, ambient occlusion, dominant direction), reflection probes, optional check views.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb/stb_image_write.h"
#include "level.h"
using Img = std::vector<vec3>;
static double now() { static auto t0 = std::chrono::steady_clock::now(); return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
static uint16_t half(float f) {   // round to nearest even, clamps to the largest half
    if (!(f == f)) return 0; if (f > 65504.f) f = 65504.f; if (f < -65504.f) f = -65504.f; uint32_t x; memcpy(&x, &f, 4); uint32_t s = x >> 16 & 0x8000; int e = (int)(x >> 23 & 255) - 112; uint32_t m = x & 0x7fffff;
    if (e <= 0) { if (e < -10) return (uint16_t)s; m |= 0x800000; int sh = 14 - e; uint32_t r = m >> sh, rem = m & ((1u << sh) - 1), h = 1u << (sh - 1); if (rem > h || (rem == h && (r & 1))) r++; return (uint16_t)(s | r); }
    uint32_t r = (uint32_t)e << 10 | m >> 13, rem = m & 0x1fff; if (rem > 0x1000 || (rem == 0x1000 && (r & 1))) r++; return (uint16_t)(s | r);
}
static void writeFile(const std::string& f, const void* p, size_t n) { FILE* o = fopen(f.c_str(), "wb"); if (!o || fwrite(p, 1, n, o) != n) { fprintf(stderr, "cannot write %s\n", f.c_str()); exit(4); } fclose(o); }
static void writeHalf(const std::string& f, const Img& c, const std::vector<uint8_t>* mask) { std::vector<uint16_t> h(c.size() * 4); par(256, [&](int b) { for (size_t i = c.size() * b / 256; i < c.size() * (b + 1) / 256; i++) { h[4 * i] = half(c[i].x); h[4 * i + 1] = half(c[i].y); h[4 * i + 2] = half(c[i].z); h[4 * i + 3] = half(!mask ? 1.f : (*mask)[i] == 1 ? 1.f : (*mask)[i] == 2 ? .5f : 0.f); } }); writeFile(f, h.data(), h.size() * 2); }
static void png8(const std::string& f, int w, int h, int ch, const std::vector<uint8_t>& p) { if (!stbi_write_png(f.c_str(), w, h, ch, p.data(), w * ch)) { fprintf(stderr, "cannot write %s\n", f.c_str()); exit(4); } }
static float pct(std::vector<float> v, double q) { if (v.empty()) return 0; size_t k = std::min(v.size() - 1, (size_t)(q * v.size())); std::nth_element(v.begin(), v.begin() + k, v.end()); return v[k]; }
static void tone(const std::string& f, const Img& c, int w, int h, float white, int maxW = 1024) {
    int s = std::max(1, w / maxW), W = w / s, H = h / s; std::vector<uint8_t> o((size_t)W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { vec3 a = v3(0); for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) a += c[(size_t)(y * s + j) * w + x * s + i]; a = a * (1.3f / (white * s * s)); for (int k = 0; k < 3; k++) o[3 * ((size_t)y * W + x) + k] = (uint8_t)(255.f * powf(saturate(a[k] / (1 + .45f * a[k])), 1 / 2.2f) + .5f); } png8(f, W, H, 3, o);
}
// Fills holes tile by tile: 16 rings of neighbour averages past the charts, the rest gets the tile's mean, so filtering and mipmaps never meet black.
// mask: 1 baked, 0 hole; afterwards 2 = filled. Nothing crosses a tile border.
static void dilate(const Level& L, Img& im, std::vector<uint8_t>& mask, int rings = 16) {
    const int N = L.atlas; par((int)L.tiles.size(), [&](int ti) {
        const LTile& t = L.tiles[ti]; const int S = t.size; auto at = [&](int x, int y) { return (size_t)(t.y + y) * N + t.x + x; }; std::vector<int> fr, nx; std::vector<uint8_t> seen((size_t)S * S, 0); double sx = 0, sy = 0, sz = 0; size_t n = 0;
        auto push = [&](int x, int y, std::vector<int>& q) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= S || b >= S) continue; if (!mask[at(a, b)] && !seen[(size_t)b * S + a]) { seen[(size_t)b * S + a] = 1; q.push_back(b * S + a); } } };
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) if (mask[at(x, y)] == 1) { vec3 c = im[at(x, y)]; sx += c.x; sy += c.y; sz += c.z; n++; push(x, y, fr); }
        if (!n) { for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) im[at(x, y)] = v3(0); return; }
        for (int r = 0; r < rings && !fr.empty(); r++) {
            std::vector<vec3> val(fr.size()); for (size_t k = 0; k < fr.size(); k++) { int x = fr[k] % S, y = fr[k] / S; vec3 a = v3(0); float w = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int p = x + i, q = y + j; if (p < 0 || q < 0 || p >= S || q >= S || !mask[at(p, q)]) continue; float g = i && j ? .5f : 1.f; a += im[at(p, q)] * g; w += g; } val[k] = a / w; }
            for (size_t k = 0; k < fr.size(); k++) { size_t i = at(fr[k] % S, fr[k] / S); im[i] = val[k]; mask[i] = 2; } nx.clear(); for (int q : fr) push(q % S, q / S, nx); fr.swap(nx);
        }
        vec3 m = v3((float)(sx / n), (float)(sy / n), (float)(sz / n)); for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) if (!mask[at(x, y)]) { im[at(x, y)] = m; mask[at(x, y)] = 2; }
    });
}
int main(int argc, char** argv) {
    std::string in, out, look; int spp = 256, pspp = 0, vspp = 256; bool cpu = false, den = true, raw = false; std::vector<LCam> cams; now();
    for (int i = 1; i < argc; i++) { std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? atoi(argv[++i]) : 0; }; if (a == "--spp") spp = next(); else if (a == "--probe-spp") pspp = next(); else if (a == "--view-spp") vspp = next(); else if (a == "--cpu") cpu = true; else if (a == "--no-denoise") den = false; else if (a == "--raw") raw = true; else if (a == "--look") { if (i + 1 < argc) look = argv[++i]; } else if (a == "--cam") { char nm[64] = "cam"; LCam c{"", {}, {}, 65}; if (i + 1 >= argc || sscanf(argv[++i], "%63[^,],%f,%f,%f,%f,%f,%f,%f", nm, &c.pos.x, &c.pos.y, &c.pos.z, &c.look.x, &c.look.y, &c.look.z, &c.fov) < 7) { fprintf(stderr, "--cam name,x,y,z,lookx,looky,lookz[,fov]\n"); return 2; } c.name = nm; cams.push_back(c); } else if (in.empty()) in = a; else out = a; }
    if (out.empty() || spp < 1 || spp > 4096) { fprintf(stderr, "bake <level folder> <out folder> [--spp 1..4096] [--probe-spp N] [--view-spp N] [--cam name,x,y,z,lookx,looky,lookz[,fov]]... [--cpu] [--no-denoise] [--raw]\n"); return 2; } if (!pspp) pspp = std::min(4096, std::max(256, spp * 2));
    Level L; L.load(in); for (auto& c : cams) L.cams.push_back(c); std::unique_ptr<BakeBackend> B(cpu ? makeCpu() : makeGpu()); B->init(L); double tInit = now(); printf("scene ready at %.1fs\n", tInit); fflush(stdout);
    const int N = L.atlas, G = (int)L.groups.size(); const size_t NN = (size_t)N * N; std::string js; char b[1024]; std::vector<std::thread> writers; stbi_write_png_compression_level = 4;
    double tLm = 0, tDen = 0; bool denoised = false; size_t nValid = 0, nRej = 0;
    if (!look.empty()) {
        Img all(NN, v3(0)); std::vector<uint16_t> h(NN * 4); for (auto& g : L.groups) { FILE* f = fopen((look + "/irr_" + g + ".bin").c_str(), "rb"); if (!f || fread(h.data(), 2, h.size(), f) != h.size()) { fprintf(stderr, "cannot read irr_%s.bin of a %d atlas in %s\n", g.c_str(), N, look.c_str()); return 4; } fclose(f);
            for (size_t i = 0; i < NN; i++) for (int k = 0; k < 3; k++) { uint16_t x = h[4 * i + k]; int e = x >> 10 & 31, m = x & 1023; all[i][k] += e ? ldexpf(1 + m / 1024.f, e - 15) : ldexpf((float)m, -24); } }
        B->setAtlas(all, N); for (auto& c : L.cams) { BParams P; fillBake(P, L); P.mode = MODE_LOOK; P.w = 960; P.h = 540; P.exclude = 0; P.atlasN = N; P.camP = c.pos; vec3 z = normalize(c.look - c.pos), x = normalize(cross(z, fabsf(z.z) > .99f ? v3(0, 1, 0) : v3(0, 0, 1))), y = cross(x, z); float k = tanf(c.fov * .5f * DEG); P.camZ = z; P.camX = x * (k * P.w / P.h); P.camY = y * k;
            B->start(P); B->run(0, 16); BakeBackend::Sums S; B->read(S); const size_t M = (size_t)P.w * P.h; Img im(M, v3(0)); std::vector<float> v(M); for (size_t i = 0; i < M; i++) { for (int g = 0; g < G; g++) im[i] += S.E[g * M + i] / fmaxf2(S.cnt[i], 1); v[i] = lum(im[i]); } tone(out + "/look_" + c.name + ".png", im, P.w, P.h, fmaxf2(pct(v, .97), 1e-9f)); }
        printf("%zu views drawn at %.1f s\n", L.cams.size(), now()); return 0;
    }
    if (!L.tiles.empty()) {
        BParams P; fillBake(P, L); P.mode = MODE_LM; P.w = P.h = N; B->start(P); double t0 = now(); const int step = cpu ? spp : 8; for (int s = 0; s < spp; s += step) { B->run(s, std::min(step, spp - s)); if (s / step % 8 == 0) { printf("lightmap %d/%d spp, %.1fs\n", std::min(spp, s + step), spp, now() - t0); fflush(stdout); } } tLm = now() - t0;
        BakeBackend::Sums S; B->read(S); size_t cov = 0; double samples = 0; std::vector<uint8_t> mask(NN, 0), strong(NN, 0);
        for (size_t i = 0; i < NN; i++) { float n = S.cnt[i], r = S.rej[i]; if (n + r <= 0) continue; cov++; samples += n + r; if (n >= 1 && n >= .25f * (n + r)) { mask[i] = 1; if (n >= spp / 8.f) strong[i] = 1; } else if (r > 0) nRej++; }
        // a texel only grazed by a chart is noisy: take its neighbours instead when there are any
        for (auto& t : L.tiles) for (int y = 0; y < t.size; y++) for (int x = 0; x < t.size; x++) { size_t i = (size_t)(t.y + y) * N + t.x + x; if (mask[i] != 1 || strong[i]) continue; bool nb = false; for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) { int p = x + k, q = y + j; if (p >= 0 && q >= 0 && p < t.size && q < t.size) nb = nb || strong[(size_t)(t.y + q) * N + t.x + p]; } if (nb) mask[i] = 0; }
        for (auto m : mask) nValid += m; printf("lightmap: %.2f M texels on charts, %.2f M kept, %.2f M buried inside geometry; %.1f s, %.0f M texel samples/s\n", cov / 1e6, nValid / 1e6, nRej / 1e6, tLm, samples / 1e6 / std::max(1e-3, tLm)); fflush(stdout);
        double t1 = now(); std::vector<Img> E(G); Img all(NN, v3(0)); js += "\"layers\": {\n"; std::vector<uint8_t> fm;
        auto clean = [&](Img& im, int kind) { fm = mask; dilate(L, im, fm); if (!den || std::all_of(im.begin(), im.end(), [](const vec3& c) { return c.x == 0 && c.y == 0 && c.z == 0; })) return;   /* a black layer stays exactly black */ Img keep = im; if (!B->denoise(im, N, N, kind, nullptr, nullptr)) { im = std::move(keep); return; } denoised = true; if (kind == 0) for (auto& c : im) c = vmax(c, v3(0)); fm = mask; dilate(L, im, fm); for (size_t i = 0; i < im.size(); i++) if (!fm[i]) im[i] = v3(0); };
        auto finish = [&](const Img& d, const std::string& name) { std::vector<uint8_t> o(NN * 3); for (size_t i = 0; i < NN; i++) for (int k = 0; k < 3; k++) o[3 * i + k] = (uint8_t)(saturate(d[i][k] * .5f + .5f) * 255.f + .5f); writers.emplace_back([=, o = std::move(o)] { png8(out + "/" + name + ".png", N, N, 3, o); }); };
        Img D(NN, v3(0)); std::vector<float> Y(NN, 0);
        for (int g = 0; g < G; g++) {
            E[g].assign(NN, v3(0)); Img dg(L.dirPerGroup ? NN : 0, v3(0)); for (size_t i = 0; i < NN; i++) if (S.cnt[i] > 0) { E[g][i] = S.E[g * NN + i] / S.cnt[i]; vec3 d = S.D[g * NN + i] / S.cnt[i]; D[i] += d; Y[i] += lum(E[g][i]); if (L.dirPerGroup) dg[i] = d / fmaxf2(lum(E[g][i]), 1e-12f); }
            if (raw) writeFile(out + "/raw_" + L.groups[g] + ".f32", E[g].data(), NN * 12);
            clean(E[g], 0); std::vector<float> v; v.reserve(nValid); double mean[3] = {}; vec3 mx = v3(0); for (size_t i = 0; i < NN; i++) { if (mask[i] == 1) { v.push_back(lum(E[g][i])); for (int k = 0; k < 3; k++) mean[k] += E[g][i][k]; mx = vmax(mx, E[g][i]); } all[i] += E[g][i]; }
            float p50 = pct(v, .5), p99 = pct(v, .99), p999 = pct(v, .999); double nv = std::max<size_t>(1, nValid);
            snprintf(b, sizeof b, "  \"%s\": {\"file\": \"irr_%s.bin\", \"indirectOnly\": %s, \"max\": [%.5g, %.5g, %.5g], \"mean\": [%.5g, %.5g, %.5g], \"luminance\": {\"p50\": %.5g, \"p99\": %.5g, \"p999\": %.5g}%s}%s\n", L.groups[g].c_str(), L.groups[g].c_str(), L.exclude >> g & 1 ? "true" : "false", mx.x, mx.y, mx.z, mean[0] / nv, mean[1] / nv, mean[2] / nv, p50, p99, p999, L.dirPerGroup ? (", \"direction\": \"dir_" + L.groups[g] + ".png\"").c_str() : "", g + 1 < G ? "," : ""); js += b;
            writers.emplace_back([&, g, m = fm] { writeHalf(out + "/irr_" + L.groups[g] + ".bin", E[g], &m); }); tone(out + "/preview_irr_" + L.groups[g] + ".png", E[g], N, N, fmaxf2(p99, 1e-9f)); if (L.dirPerGroup) { clean(dg, 1); finish(dg, "dir_" + L.groups[g]); }
        }
        js += "},\n"; for (size_t i = 0; i < NN; i++) D[i] = D[i] / fmaxf2(Y[i], 1e-12f); clean(D, 1); finish(D, "dir");
        Img ao(NN, v3(1)); for (size_t i = 0; i < NN; i++) if (S.cnt[i] > 0) ao[i] = v3(S.ao[i] / S.cnt[i]); clean(ao, 0); { std::vector<uint8_t> o(NN); for (size_t i = 0; i < NN; i++) o[i] = (uint8_t)(saturate(ao[i].x) * 255.f + .5f); writers.emplace_back([=, o = std::move(o)] { png8(out + "/ao.png", N, N, 1, o); }); }
        if (raw) { writeFile(out + "/raw_cnt.f32", S.cnt.data(), NN * 4); writeFile(out + "/raw_rej.f32", S.rej.data(), NN * 4); writeFile(out + "/mask.u8", mask.data(), NN); } for (auto& t : writers) t.join(); writers.clear(); tDen = now() - t1; printf("dilate, denoise, write: %.1f s\n", tDen); fflush(stdout); S = {}; if (!L.cams.empty()) B->setAtlas(all, N);
    } else js += "\"layers\": {},\n";
    // probes
    double t2 = now(); js += "\"probes\": [\n"; const int W = L.probeW, H = L.probeH, pad = 32;
    auto image = [&](BParams& P, int n, int step) { B->start(P); for (int s = 0; s < n; s += step) B->run(s, std::min(step, n - s)); BakeBackend::Sums S; B->read(S); size_t M = (size_t)P.w * P.h; for (int g = 0; g < P.nG; g++) for (size_t i = 0; i < M; i++) S.E[g * M + i] = S.E[g * M + i] / fmaxf2(S.cnt[i], 1); for (size_t i = 0; i < M; i++) { S.alb[i] = S.alb[i] / fmaxf2(S.cnt[i], 1); S.nrm[i] = S.nrm[i] / fmaxf2(S.cnt[i], 1); } return S; };
    for (size_t p = 0; p < L.probes.size(); p++) {
        BParams P; fillBake(P, L); P.mode = MODE_PROBE; P.w = W; P.h = H; P.camP = L.probes[p].pos; P.exclude = 0; auto S = image(P, pspp, cpu ? pspp : 64); const size_t M = (size_t)W * H; Img sum(M, v3(0)); auto wrap = [&](const vec3* s) { Img o((size_t)(W + 2 * pad) * H); for (int y = 0; y < H; y++) for (int x = 0; x < W + 2 * pad; x++) o[(size_t)y * (W + 2 * pad) + x] = s[(size_t)y * W + (x - pad + W) % W]; return o; };
        Img al = wrap(S.alb.data()), nm = wrap(S.nrm.data()); snprintf(b, sizeof b, "  {\"name\": \"%s\", \"pos\": [%.4f, %.4f, %.4f], \"files\": {", L.probes[p].name.c_str(), P.camP.x, P.camP.y, P.camP.z); js += b;
        for (int g = 0; g < G; g++) { Img im(S.E.begin() + g * M, S.E.begin() + (g + 1) * M); if (den) { Img w = wrap(im.data()); if (B->denoise(w, W + 2 * pad, H, 2, &al, &nm)) { denoised = true; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) im[(size_t)y * W + x] = vmax(w[(size_t)y * (W + 2 * pad) + x + pad], v3(0)); } }
            std::string fn = "probe_" + L.probes[p].name + "_" + L.groups[g] + ".bin"; writeHalf(out + "/" + fn, im, nullptr); for (size_t i = 0; i < M; i++) sum[i] += im[i]; js += (g ? ", \"" : "\"") + L.groups[g] + "\": \"" + fn + "\""; }
        std::vector<float> v(M); for (size_t i = 0; i < M; i++) v[i] = lum(sum[i]); tone(out + "/preview_probe_" + L.probes[p].name + ".png", sum, W, H, fmaxf2(pct(v, .97), 1e-9f)); js += p + 1 < L.probes.size() ? "}},\n" : "}}\n";
    }
    js += "],\n"; double tPr = now() - t2; if (!L.probes.empty()) printf("%zu probes %dx%d at %d spp: %.1f s\n", L.probes.size(), W, H, pspp, tPr);
    // ambient cubes: 6 directions per point, each in 8 independent columns of 4096 samples
    if (!L.cubes.empty()) {
        const int R = cpu ? 1 : 8, n = cpu ? std::min(spp * 4, 4096) : 4096; const size_t K = L.cubes.size(); B->setPoints(L.cubes); BParams P; fillBake(P, L); P.mode = MODE_CUBE; P.w = 6 * R; P.h = (int)K; B->start(P); for (int s = 0; s < n; s += 256) B->run(s, std::min(256, n - s)); BakeBackend::Sums S; B->read(S); js += "\"cubes\": {\"count\": " + std::to_string(K) + ", \"files\": {";
        for (int g = 0; g < G; g++) { std::vector<float> o(K * 18, 0.f); for (size_t p = 0; p < K; p++) for (int a = 0; a < 6; a++) { vec3 e = v3(0); double c = 0, r = 0; for (int q = 0; q < R; q++) { size_t i = p * P.w + a + 6 * q; e += S.E[g * K * P.w + i]; c += S.cnt[i]; r += S.rej[i]; } if (c > 0) e = e * (float)(1 / c); for (int k = 0; k < 3; k++) o[(p * 6 + a) * 3 + k] = e[k]; if (!g && !a && r > .25 * (c + r)) printf("WARNING: cube %zu at %.2f %.2f %.2f seems to be inside geometry\n", p, L.cubes[p].x, L.cubes[p].y, L.cubes[p].z); } writeFile(out + "/cubes_" + L.groups[g] + ".bin", o.data(), o.size() * 4); js += (g ? ", \"" : "\"") + L.groups[g] + "\": \"cubes_" + L.groups[g] + ".bin\""; }
        js += "}},\n"; printf("%zu cubes at %d spp per direction\n", K, R * n);
    }
    // check views: the level lit by the finished atlas next to a path-traced picture of the same view
    for (auto& c : L.cams) {
        BParams P; fillBake(P, L); P.w = 960; P.h = 540; if (cpu) { P.w = 320; P.h = 180; } P.exclude = 0; P.atlasN = N; P.camP = c.pos; vec3 z = normalize(c.look - c.pos), x = normalize(cross(z, fabsf(z.z) > .99f ? v3(0, 1, 0) : v3(0, 0, 1))), y = cross(x, z); float k = tanf(c.fov * .5f * DEG); P.camZ = z; P.camX = x * (k * P.w / P.h); P.camY = y * k; const size_t M = (size_t)P.w * P.h; Img im[2];
        for (int m = 0; m < 2; m++) { P.mode = m ? MODE_LOOK : MODE_VIEW; if (m && L.tiles.empty()) break; auto S = image(P, m ? std::max(16, vspp / 8) : vspp, cpu ? 4096 : 32); im[m].assign(M, v3(0)); for (int g = 0; g < G; g++) for (size_t i = 0; i < M; i++) im[m][i] += S.E[g * M + i]; if (!m && den) B->denoise(im[m], P.w, P.h, 2, &S.alb, &S.nrm); }
        std::vector<float> v(M); for (size_t i = 0; i < M; i++) v[i] = lum(im[0][i]); float wh = fmaxf2(pct(v, .97), 1e-9f); tone(out + "/view_" + c.name + "_path.png", im[0], P.w, P.h, wh); if (!im[1].empty()) { tone(out + "/view_" + c.name + "_atlas.png", im[1], P.w, P.h, wh); double d = 0, s = 0, e = 0; for (size_t i = 0; i < M; i++) { float a = lum(im[0][i]), q = lum(im[1][i]); if (a > 3 * wh) continue; d += fabsf(a - q); e += q - a; s += a; } printf("view %s: atlas against path tracing: mean abs difference %.2f%%, bias %+.2f%%\n", c.name.c_str(), 100 * d / s, 100 * e / s); }
    }
    snprintf(b, sizeof b, "\"version\": 1, \"atlas\": %d, \"samples\": %d, \"probeSamples\": %d, \"maxBounces\": %d, \"aoDistance\": %.3f, \"denoised\": %s, \"exclude\": [%s],\n", N, spp, pspp, L.maxBounce, L.aoDist, denoised ? "true" : "false", L.excludeNames.c_str()); std::string head = std::string("{\n") + b;
    snprintf(b, sizeof b, "\"probeSize\": [%d, %d], \"probeLayout\": \"%s\",\n", W, H, L.layout ? "zup" : "three"); head += b;
    head += "\"format\": {\n  \"irr\": \"little-endian half float RGBA, atlas x atlas, first row is uv.y = 0 of the tile rows (lm.y small). RGB = irradiance in the units of the lights; diffuse radiance = albedo * RGB / pi (three.js lightMap with lightMapIntensity 1). A = 1 baked, 0.5 filled past a chart edge, 0 outside every tile\",\n  \"ao\": \"ao.png, 8-bit grey, same layout, 1 = open, linear\",\n  \"dir\": \"dir.png, RGB8, d = 2*rgb - 1 in world space (level axes). normalize(d) points to where most light comes from, length(d) is how directional it is (0..1)\",\n  \"probe\": \"little-endian half float RGBA, linear radiance, A = 1\",\n  \"cubes\": \"little-endian float32, points x 6 x RGB, directions +X -X +Y -Y +Z -Z: irradiance on a surface at the point facing that way\"\n},\n";
    snprintf(b, sizeof b, "\"timing\": {\"lightmapSeconds\": %.1f, \"postSeconds\": %.1f, \"probeSeconds\": %.1f, \"totalSeconds\": %.1f},\n\"texels\": {\"kept\": %zu, \"buried\": %zu}\n}\n", tLm, tDen, tPr, now(), nValid, nRej); js = head + js + b; writeFile(out + "/bake.json", js.data(), js.size()); printf("done at %.1f s\n", now());
}
