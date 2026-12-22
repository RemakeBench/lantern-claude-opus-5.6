// Camera response: glare, exposure, AgX-like tone curve, vignette, helmet visor, grain. Same code on CPU and GPU:
// `pf(n, lambda)` is a parallel-for, KL marks the kernel lambdas.
#pragma once
#include "../core/math.h"
#if defined(__CUDACC__)
#define KL [=] __device__
#else
#define KL [=]
#endif
struct PostP { int w, h, frame; float exposure, bloom, flare, vignette, visor, grain; vec2 sun; float sat; };
struct PostBuf { vec3* lv[10]; vec3* tmp[10]; int lw[10], lh[10]; int n; };   // bloom pyramid; lv[0] is half res

HD vec3 agx(vec3 v, float sat) {
    vec3 a = {0.842479062253094f * v.x + 0.0784335999999992f * v.y + 0.0792237451477643f * v.z,
              0.0423282422610123f * v.x + 0.878468636469772f * v.y + 0.0791661274605434f * v.z,
              0.0423756549057051f * v.x + 0.0784336f * v.y + 0.879142973793104f * v.z};
    auto curve = [](float x) {
        x = clampf((log2f(fmaxf2(x, 1e-10f)) + 12.47393f) / 16.5f, 0.f, 1.f);
        float x2 = x * x, x4 = x2 * x2;
        return saturate(15.5f * x4 * x2 - 40.14f * x4 * x + 31.96f * x4 - 6.868f * x2 * x + 0.4298f * x2 + 0.1191f * x - 0.00232f);
    };
    a = {curve(a.x), curve(a.y), curve(a.z)};
    // look: a touch more contrast and saturation than neutral AgX
    a = {powf(a.x, 1.30f), powf(a.y, 1.30f), powf(a.z, 1.30f)};
    float l = lum(a); a = v3(l) + (a - v3(l)) * sat;
    vec3 o = {1.19687900512017f * a.x - 0.0980208811401368f * a.y - 0.0990297440797205f * a.z,
              -0.0528968517574562f * a.x + 1.15190312990417f * a.y - 0.0989611768448433f * a.z,
              -0.0529716355144438f * a.x - 0.0980434501171241f * a.y + 1.15107367264116f * a.z};
    return {saturate(o.x), saturate(o.y), saturate(o.z)};
}
HD vec3 bil(const vec3* p, int w, int h, float x, float y) {
    x = clampf(x, 0, w - 1.001f); y = clampf(y, 0, h - 1.001f); int i = (int)x, j = (int)y; float fx = x - i, fy = y - j; int i1 = i + 1 < w ? i + 1 : i, j1 = j + 1 < h ? j + 1 : j;
    return lerp(lerp(p[j * w + i], p[j * w + i1], fx), lerp(p[j1 * w + i], p[j1 * w + i1], fx), fy);
}
template <class PF> void postProcess(PF pf, PostP q, vec3* hdr, PostBuf B, uint8_t* out) {
    int W = q.w, H = q.h; float ex = q.exposure;
    for (int l = 0; l < B.n; l++) {   // downsample; first level tames isolated super-bright pixels
        const vec3* s = l ? B.lv[l - 1] : hdr; int sw = l ? B.lw[l - 1] : W, sh = l ? B.lh[l - 1] : H; vec3* d = B.lv[l]; int dw = B.lw[l], dh = B.lh[l]; bool first = l == 0;
        pf(dw * dh, KL(int k) {
            float x = (k % dw + .5f) * sw / dw - .5f, y = (k / dw + .5f) * sh / dh - .5f; vec3 a = v3(0); float wt = 0;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec3 c = bil(s, sw, sh, x + i * 1.2f, y + j * 1.2f) * (first ? ex : 1.f); float ww = (2 - (i < 0 ? -i : i)) * (2 - (j < 0 ? -j : j)); if (first) ww /= 1.f + maxc(c) * .12f; a += c * ww; wt += ww; }
            d[k] = a / wt; });
    }
    if (q.flare > 0 && B.n > 3) {     // aperture starburst: per arm four passes of a directional filter with steps 1, 4, 16, 64, so rays are continuous and taper
        const int dw = B.lw[1], dh = B.lh[1], n = dw * dh; vec3* s = B.lv[1]; vec3 *src = B.tmp[0], *acc = src + n, *pa = src + 2 * n, *pb = src + 3 * n; const float L = dw * .060f, fl = q.flare; const float er = dw / 250.f;
        pf(n, KL(int k) { vec3 c = s[k]; float m = maxc(c); int x = k % dw, y = k / dw; for (int j = 0; j < 8; j++) { float a = j * TAU / 8, X = x + er * cosf(a), Y = y + er * sinf(a); if (X >= 0 && Y >= 0 && X < dw - 1 && Y < dh - 1) m = fminf2(m, maxc(bil(s, dw, dh, X, Y))); }   /* eroded core: thin rays */ src[k] = vmin(c * (fmaxf2(0.f, m - 20.f) / fmaxf2(m, 1e-4f)), v3(260.f)); acc[k] = v3(0); });
        for (int arm = 0; arm < 12; arm++) {
            const float an = (arm * 30.f + 11.f) * DEG, cx = cosf(an), sy = sinf(an), La = L * (arm & 1 ? .22f + .30f * hashf((uint32_t)arm, 77u) : .55f + .75f * hashf((uint32_t)arm, 78u)), g = arm & 1 ? .22f + .3f * hashf((uint32_t)arm, 79u) : .35f + .65f * hashf((uint32_t)arm, 80u);   /* blades are never equal */ vec3 *x0 = src, *x1 = pa;
            for (int p = 0; p < 4; p++) {
                const float st = (float)(1 << (2 * p)); const vec3* in = x0; vec3* o = x1;
                pf(n, KL(int k) { float x = (float)(k % dw), y = (float)(k / dw); vec3 v = v3(0); float w = 0; for (int j = 0; j < 4; j++) { float e = expf(-j * st / La), X = x + cx * j * st, Y = y + sy * j * st; w += e; if (X < 0 || Y < 0 || X > dw - 1 || Y > dh - 1) continue; v += bil(in, dw, dh, X, Y) * e; } o[k] = v / w; });
                x0 = o; x1 = o == pa ? pb : pa;
            }
            const vec3* r = x0; pf(n, KL(int k) { acc[k] += r[k] * g; });
        }
        pf(n, KL(int k) { s[k] += acc[k] * v3(1.f, .82f, .58f) * (4.6f * fl); });
    }
    for (int l = B.n - 2; l >= 0; l--) {   // upsample and accumulate
        const vec3* s = B.lv[l + 1]; int sw = B.lw[l + 1], sh = B.lh[l + 1]; vec3* d = B.lv[l]; int dw = B.lw[l], dh = B.lh[l];
        pf(dw * dh, KL(int k) {
            float x = (k % dw + .5f) * sw / dw - .5f, y = (k / dw + .5f) * sh / dh - .5f; vec3 a = v3(0);
            if (sw > 130) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) a += bil(s, sw, sh, x + i, y + j) * ((2 - (i < 0 ? -i : i)) * (2 - (j < 0 ? -j : j)) / 16.f); }
            else { const float bw[5] = {1.f, 4.f, 6.f, 4.f, 1.f}; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) a += bil(s, sw, sh, x + i, y + j) * (bw[i + 2] * bw[j + 2] / 256.f); }   // wide smooth kernel on the small levels
            d[k] = lerp(d[k], a, .62f); });
    }
    const vec3* bl = B.lv[0]; int bw = B.lw[0], bh = B.lh[0];
    pf(W * H, KL(int k) {
        int x = k % W, y = k / W; float u = (x + .5f) / W * 2 - 1, v = (y + .5f) / H * 2 - 1, as = (float)W / H;
        vec3 c = hdr[k] * ex; vec3 b = bil(bl, bw, bh, (x + .5f) * bw / W - .5f, (y + .5f) * bh / H - .5f);
        if (q.flare > 0) b = b * lerp(v3(1), v3(1.10f, .88f, .62f), saturate(q.flare)); c = lerp(c, b, q.bloom);
        float r2 = (u * u * as * as + v * v) / (as * as + 1); c = c * (1.f - q.vignette * smoothstep(.15f, 1.15f, r2) * 1.1f);
        if (q.visor > 0) {   // out-of-focus helmet opening: dark rim, faint cool edge light, breath haze low
            float su = fabsf(u) / 1.075f, sv = fabsf(v - .02f) / 1.10f; float e = powf(powf(su, 5.f) + powf(sv, 4.f), 1.f / 4.5f);
            float dark = smoothstep(.93f, 1.055f, e), rim = expf(-sqr((e - .955f) / .018f));
            c = c * (1 - dark * .965f * q.visor) + (b * v3(.10f, .13f, .16f) + v3(.0022f, .0028f, .0034f)) * (rim * q.visor * (.5f + .5f * (v < 0 ? 1.f : .4f)));
        }
        vec3 o = agx(c, q.sat);
        uint32_t h = hash3(x, y, q.frame * 7 + 1); float g = (u01(h) + u01(hash1(h)) - 1.f), l = lum(o); float amp = q.grain * (.35f + 1.3f * l * (1 - l) * 2.f);
        o = o + v3(g * amp) + v3((u01(hash1(h + 5)) - .5f) / 255.f);
        for (int i = 0; i < 3; i++) out[3 * (size_t)k + i] = (uint8_t)(saturate(o[i]) * 255.f + .5f); });
}
