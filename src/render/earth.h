// Earth seen from orbit: atmosphere (Rayleigh, Mie, ozone), marched cloud deck with relief and shadows, ocean glint, land, night lights,
// aurora, airglow, stars. Units inside: km, local frame x=east, y=north, z=up at the station; origin at the Earth's centre.
#pragma once
#include "bsdf.h"
#include "earthgen.h"
constexpr float ER = 6371.f, ATM = 100.f;
#if !defined(__CUDA_ARCH__)
inline vec4 cpuTex(const vec4* t, int n, float u, float v) { if (!t) return {0, 1, 0, 0}; float x = clampf(u * n - .5f, 0, n - 1.001f), y = clampf(v * n - .5f, 0, n - 1.001f); int i = (int)x, j = (int)y; float fx = x - i, fy = y - j; return (t[j * n + i] * (1 - fx) + t[j * n + i + 1] * fx) * (1 - fy) + (t[(j + 1) * n + i] * (1 - fx) + t[(j + 1) * n + i + 1] * fx) * fy; }
inline vec4 mapA(const EarthP& E, float u, float v) { return cpuTex(E.cpuA, E.mapN, u, v); }
inline vec4 mapB(const EarthP& E, float u, float v) { return cpuTex(E.cpuB, E.mapN, u, v); }
#else
__device__ __forceinline__ vec4 mapA(const EarthP& E, float u, float v) { float4 r = tex2D<float4>((cudaTextureObject_t)E.texA, u, v); return {r.x, r.y, r.z, r.w}; }
__device__ __forceinline__ vec4 mapB(const EarthP& E, float u, float v) { float4 r = tex2D<float4>((cudaTextureObject_t)E.texB, u, v); return {r.x, r.y, r.z, r.w}; }
#endif
HD vec2 groundKm(const EarthP& E, vec3 P) { float rh = sqrtf(P.x * P.x + P.y * P.y); float th = atan2f(rh, P.z), k = rh > 1e-3f ? ER * th / rh : 1.f; return v2(P.x * k + E.ox, P.y * k + E.oy); }
HD vec2 mapUV(vec2 km) { return v2(mapInv(km.x) * .5f + .5f, mapInv(km.y) * .5f + .5f); }
// distance along the ray to a sphere of radius r around the centre; returns false if missed
HD bool sph(vec3 o, vec3 d, float ro, float r, float& t0, float& t1) { float b = dot(o, d), c = (ro - r) * (ro + r), D = b * b - c; if (D < 0) return false; float s = sqrtf(D); t0 = -b - s; t1 = -b + s; return t1 > 0; }
// Chapman function approximation (Schueler, GPU Pro 3)
HD float chap(float X, float h, float c) {
    float q = sqrtf(X + h);
    if (c >= 0) return q / (q * c + 1.f) * expf(-h);
    float x0 = sqrtf(fmaxf2(0.f, 1.f - c * c)) * (X + h), c0 = sqrtf(x0); return 2.f * c0 * expf(fminf2(X - x0, 40.f)) - q / (1.f - q * c) * expf(-h);
}
constexpr float HR = 8.f, HM = 1.2f;
HD vec3 betaR() { return v3(.005802f, .013558f, .0331f); }
HD vec3 betaO() { return v3(.000650f, .001881f, .000085f); }
constexpr float BM = .0032f, BMA = .00036f;
HD vec3 sunTrans(float alt, float mu) {   // transmittance from altitude alt towards the sun with zenith cosine mu
    float r = ER + alt; if (mu < 0) { float rp = r * sqrtf(fmaxf2(0.f, 1 - mu * mu)); if (rp < ER - 2.f) return v3(0); }
    float a = chap(ER / HR, alt / HR, mu) * HR, b = chap(ER / HM, alt / HM, mu) * HM; float oz = 15.f / fmaxf2(.10f, fabsf(mu) + .06f) * (mu < 0 ? 1.7f : 1.f) * expf(-sqr(fmaxf2(0.f, alt - 25.f) / 14.f));
    vec3 t = betaR() * a + v3((BM + BMA) * b) + betaO() * (oz * .55f); return vexp(-t);
}
HD vec3 toLocal(const EarthP& E, vec3 d) { return v3(dot(d, E.east), dot(d, E.north), dot(d, E.up)); }

HD vec3 skySunT(const EarthP& E, vec3 d) {
    if (E.on != 1) return v3(1); float mu = dot(d, E.up); if (mu > 0) return v3(1); float r = ER + E.alt, rp = r * sqrtf(1 - mu * mu), h = rp - ER; if (h < 0) return v3(0); if (h > ATM) return v3(1);
    vec3 t = betaR() * (sqrtf(TAU * rp * HR) * expf(-h / HR)) + v3((BM + BMA) * sqrtf(TAU * rp * HM) * expf(-h / HM)) + betaO() * (130.f * expf(-sqr((h - 22.f) / 14.f))); return vexp(-t);
}
HD vec3 stars(vec3 d, float gain) {
    vec3 c = v3(0); for (int l = 0; l < 2; l++) { float f = l ? 260.f : 110.f; vec3 q = d * f; Worley w = worley(q); float m = u01(hash1(w.id)); if (m < (l ? .35f : .12f)) { float b = powf(m / (l ? .35f : .12f), 6.f) + .03f; float s = expf(-sqr(w.f1 * (l ? 5.2f : 9.f))); float t = hashf(w.id, 3u); c += lerp(v3(1.f, .78f, .58f), v3(.72f, .84f, 1.f), t) * (b * s * (l ? .5f : 1.f)); } }
    return c * gain;
}
HD vec3 aurora(const EarthP& E, vec3 o, float ro, vec3 d, float tEnd, float xi) {
    float a0, a1, b0, b1; if (!sph(o, d, ro, ER + 420.f, a0, a1)) return v3(0); a0 = fmaxf2(a0, 0.f); a1 = fminf2(a1, tEnd); if (a1 <= a0) return v3(0);
    vec3 L = v3(0); const int N = 72; float dt = (a1 - a0) / N;
    for (int i = 0; i < N; i++) {
        float t = a0 + (i + xi) * dt; vec3 P = o + d * t; float alt = length(P) - ER; if (alt < 88.f || alt > 420.f) continue; vec2 g = groundKm(E, P); const float alt0 = alt;
        // two folded curtains following the auroral oval
        for (int k = 0; k < 2; k++) {
            alt = alt0; float s = g.x / 1000.f, yc = (k ? 1440.f + 240.f * gnoise(v3(s * .8f, 2.f, 6.f)) : 1130.f) - 72.f * s * s;
            // the curtain is an iso-line of a warped field, so it can double back on itself and break into arcs
            float yy = g.y / 1000.f, dy = g.y - yc + 205.f * gnoise(v3(s * 1.9f, yy * 1.5f, 3.f + k * 7 + E.auroraT * .010f)) + 70.f * gnoise(v3(s * 7.3f, yy * 5.f, 8.f + k + E.auroraT * .022f)) + 18.f * gnoise(v3(s * 27.f, yy * 16.f, 1.f + k + E.auroraT * .05f)); float wd = 15.f + 8.f * k; if (fabsf(dy) > wd * 4) continue; s += yy * .35f;
            float edge = 44.f * gnoise(v3(s * 4.f, 4.f + k, E.auroraT * .03f)) + 15.f * gnoise(v3(s * 19.f, 6.f + k, E.auroraT * .06f)) + 7.f * gnoise(v3(s * 70.f, 9.f + k, E.auroraT * .12f)); alt -= edge;
            float ray = .5f + .7f * fmaxf2(0.f, gnoise(v3(s * 62.f, E.auroraT * .22f, 5.f + k))) + .85f * fmaxf2(0.f, gnoise(v3(s * 190.f, E.auroraT * .3f, 2.f))); float br = .10f + 1.75f * powf(saturate(.42f + gnoise(v3(s * 2.6f, E.auroraT * .05f, 11.f + k)) * 1.7f + .75f * gnoise(v3(s * 9.f, E.auroraT * .08f, 21.f + k))), 1.35f);
            float lo = smoothstep(76.f, 146.f, alt), gr = lo * expf(-(alt - 100.f) / (13.f + 44.f * ray * ray)), rd = smoothstep(112.f, 225.f, alt) * expf(-fmaxf2(0.f, alt - 210.f) / (38.f + 46.f * fmaxf2(0.f, .4f + gnoise(v3(s * 11.f, E.auroraT * .05f, 9.f + k))))) * (1.f - smoothstep(300.f, 415.f, alt)), pk = expf(-sqr((alt - 96.f) / 5.f)); float sh = expf(-sqr(dy / wd)) * br * (k ? .45f : 1.f);
            L += (lerp(v3(.16f, 1.f, .40f), v3(.42f, 1.f, .62f), saturate(ray - .9f)) * (gr * ray) + v3(.60f, .16f, .22f) * (rd * .115f * (.5f + .5f * ray)) + v3(.42f, .85f, .30f) * (smoothstep(95.f, 135.f, alt) * expf(-fmaxf2(0.f, alt - 130.f) / 34.f) * .16f * ray) + v3(.55f, .15f, .6f) * (pk * .12f)) * (sh * dt * .0112f);
        }
    }
    return L * (E.aurora * .82f);
}
HD vec3 skyEarth(const EarthP& E, vec3 dS, float xi, bool low) {
    vec3 d = toLocal(E, dS), S = toLocal(E, E.sun); float ro = ER + E.alt; vec3 o = v3(0, 0, ro); vec3 EL = E.sunL; float t0, t1; float mu = dot(d, S);
    vec3 L = v3(0), T = v3(1); float g0, g1; bool ground = sph(o, d, ro, ER, g0, g1) && g0 > 0; bool atm = sph(o, d, ro, ER + ATM, t0, t1); t0 = fmaxf2(t0, 0.f);
    float tEnd = ground ? g0 : 1e9f; vec3 surf = v3(0); float cloudA = 0, tCloud = tEnd; vec3 cloudL = v3(0);
    if (atm) {
        float c0, c1; // --- clouds: march the 0..16 km shell
        if (sph(o, d, ro, ER + 16.f, c0, c1)) {
            float a = fmaxf2(c0, 0.f), b = ground ? g0 : c1; int N = low ? 8 : 34; float Tr = 1, wsum = 0, tw = 0; float len = b - a, dt = len / N; float se = S.z; 
            for (int i = 0; i < N && Tr > .015f; i++) {
                float t = a + (i + xi) * dt; vec3 P = o + d * t; float rr = length(P), alt = rr - ER; vec3 up = P / rr; vec2 km = groundKm(E, P), uv = mapUV(km); if (fabsf(km.x) > EARTH_H * .995f || fabsf(km.y) > EARTH_H * .995f) continue; vec4 m = mapA(E, uv.x, uv.y);
                float top = m.y, dens = 0; float cirA = m.z * expf(-sqr((alt - 11.f) / .9f)) * .10f;
                if (m.x > .02f && alt < top) { float base = fminf2(.7f, top * .4f); float pr = smoothstep(0.f, .35f, (top - alt) / fmaxf2(.5f, top * .35f)) * smoothstep(base * .3f, base, alt); float er = 1; if (!low && dt < 9.f) { float n = fbm(v3(km.x * .85f, km.y * .85f, alt * .9f), 3); er = saturate(.62f + 1.35f * n + m.x * .09f); } dens = m.x * pr * er / fmaxf2(1.f, top - base) ; }
                dens += cirA; if (dens <= 1e-4f) continue;
                float al = 1.f - expf(-dens * dt); float mus = dot(up, S); vec3 sT = sunTrans(alt + 2.5f, mus);
                // self shadowing: climb towards the sun over the height field
                float occ = 0; if (!low || i % 2 == 0) { vec3 hs = S - up * mus; float hl = length(hs); vec2 sd = hl > 1e-3f ? v2(hs.x, hs.y) * (1.f / hl) : v2(0, 0); float tn = fmaxf2(mus, .02f) / fmaxf2(hl, .05f); float jit = .7f + .6f * fractf(xi * 7.31f + i * .618f); for (int k = 0; k < (low ? 2 : 5); k++) { float s = (k == 0 ? .7f : k == 1 ? 1.8f : k == 2 ? 4.5f : k == 3 ? 11.f : 26.f) * jit; float hz = alt + s * tn; if (hz > 16) break; vec2 u2 = mapUV(km + sd * s); vec4 mm = mapA(E, u2.x, u2.y); occ += smoothstep(-.4f, 1.6f, mm.y - hz) * saturate(mm.x * .10f) * (k == 0 ? .5f : .75f); } }
                float slope = 1.f; if (!low) { float dx = fmaxf2(1.1f, t * .0011f); vec2 ua = mapUV(km + v2(dx, 0)), ub_ = mapUV(km + v2(0, dx)); float hx = mapA(E, ua.x, ua.y).y - top, hy = mapA(E, ub_.x, ub_.y).y - top; const float dw = dx * 6.f; vec2 uc = mapUV(km + v2(dw, 0)), ud = mapUV(km + v2(0, dw)); float hX = mapA(E, uc.x, uc.y).y - top, hY = mapA(E, ud.x, ud.y).y - top; const float ds = fmaxf2(.42f, t * .00045f); vec2 ue = mapUV(km + v2(ds, 0)), uf = mapUV(km + v2(0, ds)); float crisp = .25f + 1.05f * smoothstep(-.15f, .40f, gnoise(v3(km.x / 41.f, km.y / 41.f, 9.f)) + .5f * gnoise(v3(km.x / 13.f, km.y / 13.f, 3.f))), hs_ = crisp * dx / ds; float hx3 = (mapA(E, ue.x, ue.y).y - top) * hs_, hy3 = (mapA(E, uf.x, uf.y).y - top) * hs_; vec3 nn = normalize(v3(-(hx3 + hx * .95f + hX * .55f) / dx, -(hy3 + hy * .95f + hY * .55f) / dx, 1.f));   /* form at two scales, so the tops model like cloud and not like wool */ vec3 sl = S - up * mus; slope = clampf((nn.x * sl.x + nn.y * sl.y + nn.z * fmaxf2(mus, .03f)) / fmaxf2(mus, .12f), .12f, 1.75f); slope = lerp(slope, 1.f, .9f * saturate(cirA / dens)); }
                float vis = expf(-occ * 1.9f), depth = saturate((top - alt) / fmaxf2(1.f, top)); float day = saturate(mus * 6.f + .15f); float fw = .75f * hg(mu, .72f) * 4.f + .8f;
                vec3 sun = EL * sT * ((.08f + .29f * saturate(mus)) * (.13f + .87f * vis) * lerp(1.f, slope, .92f) * lerp(1.f, .62f, depth) * lerp(1.f, fw, .25f)); vec3 amb = EL * v3(.030f, .050f, .088f) * (day * lerp(1.f, .45f, depth)) * saturate(mus + .12f);
                vec3 c = sun + amb; if (!low) c = c * (lerp(.64f, 1.04f, saturate(m.x * .10f)) * (1.f + .16f * gnoise(v3(km.x / 85.f, km.y / 85.f, 4.f)) + .10f * gnoise(v3(km.x / 27.f, km.y / 27.f, 6.f)))); if (E.night > 0) { vec4 gb = mapB(E, uv.x, uv.y); c += v3(1.f, .62f, .30f) * (gb.z * E.night * .10f * saturate(.25f - mus * 3.f)); c += v3(.0300f, .0375f, .0490f) * ((E.region == 2 ? .16f : 1.f) * E.night * (.35f + .65f * depth) * lerp(1.f, slope, .30f) * .8f); }
                cloudL += c * (Tr * al); tw += t * Tr * al; wsum += Tr * al; Tr *= 1 - al;
            }
            cloudA = 1 - Tr; if (wsum > 1e-4f) tCloud = lerp(tEnd, tw / wsum, ground ? cloudA : 1.f); if (!ground && cloudA > 0) tEnd = 1e9f;
        }
        if (ground) {
            vec3 P = o + d * g0, n = normalize(P); vec2 km = groundKm(E, P), uv = mapUV(km); vec4 b = mapB(E, uv.x, uv.y); float mus = dot(n, S), nv = fmaxf2(.02f, -dot(n, d)); vec3 sT = sunTrans(.1f, mus); float day = saturate(mus);
            // cloud shadow on the surface
            float sh = 1; if (mus > .02f) { vec3 hs = S - n * mus; float hl = length(hs); vec2 sd = v2(hs.x, hs.y) * (1.f / fmaxf2(hl, 1e-3f)); float o_ = 0; for (int k = 0; k < 3; k++) { float z = k == 0 ? 1.2f : k == 1 ? 3.5f : 8.f; vec2 u2 = mapUV(km + sd * (z * hl / mus)); vec4 mm = mapA(E, u2.x, u2.y); if (mm.y > z) o_ += mm.x * .12f; } sh = expf(-o_); }
            vec3 sunE = EL * sT * (day * sh), skyE = EL * v3(.040f, .075f, .145f) * saturate(mus * 1.2f + .08f);
            if (b.x > 0) {
                float hh = b.x, ar = b.y; float det = low ? 0.f : fbm(v3(km.x * .11f, km.y * .11f, 2.f), 5); vec3 veg = lerp(v3(.014f, .036f, .010f), v3(.045f, .070f, .020f), saturate(ar * 1.3f + det)), dry = lerp(v3(.15f, .115f, .060f), v3(.26f, .21f, .13f), saturate(.5f + det)); vec3 alb = lerp(veg, dry, smoothstep(.42f, .72f, ar + .35f * det)); alb = lerp(alb, v3(.17f, .15f, .125f), smoothstep(.45f, .8f, hh)); alb = lerp(alb, v3(.75f, .77f, .8f), smoothstep(.86f, 1.05f, hh + .2f * det));
                surf = alb * (sunE + skyE) * (1.f / PI);
            } else {
                vec3 deep = v3(.0014f, .0068f, .0235f), sha = v3(.03f, .13f, .14f); float cur = low ? 0.f : fbm(v3(km.x * .012f, km.y * .012f, 7.f), 5); float cur2 = low ? 0.f : fbm(warp2(km, 90.f, 40.f, 3, 17.f) * (1.f / 260.f), 5, 18.f); vec3 alb = deep * (1.f + .9f * cur) + v3(.0004f, .0030f, .0034f) * sqr(saturate(cur2 * 1.8f + .15f)); alb = lerp(alb, sha, b.w * .55f); surf = alb * (sunE + skyE) * (1.f / PI) * 1.15f;
                // sun glint on a wind-roughened sea (Cox-Munk slopes), sky reflection by Fresnel
                float wind = 5.5f + 3.5f * cur; float s2 = .003f + .00512f * wind; vec3 h = normalize(S - d); float ch = fmaxf2(1e-3f, dot(h, n)), tan2 = (1 - ch * ch) / (ch * ch); float pd = expf(-tan2 / s2) / (PI * s2 * ch * ch * ch * ch), F = schlick1(.02f, saturate(dot(h, S)));
                if (mus > 0) surf += EL * sT * (sh * F * pd / (4.f * nv) * (E.region == 2 ? .015f : 1.25f)); surf += EL * v3(.030f, .050f, .085f) * (schlick1(.02f, nv) * saturate(mus * 1.5f + .05f));
            }
            if (E.night > 0) { float nt = saturate(.10f - mus * 7.f); float tw = .75f + .5f * gnoise(km * 2.3f); float c = b.z * tw; float hue = saturate(.45f + .9f * gnoise(km * .031f, 3.f) + .5f * gnoise(km * .4f, 8.f) + c * .10f); vec3 col = lerp(v3(1.f, .46f, .13f), lerp(v3(1.f, .74f, .42f), v3(.80f, .92f, 1.f), saturate(hue * 2.f - 1.f)), saturate(hue * 2.f)); surf += col * (c * E.night * nt) ; float ld = b.x > 0 ? .22f + 1.5f * sqr(saturate(.42f + .9f * fbm(v3(km.x * .012f, km.y * .012f, 5.f), 6))) + 1.2f * saturate(b.x * 1.4f - .25f) : .16f; if (b.x > 0) { vec2 u3 = mapUV(km + v2(4.f, 3.f)), u4 = mapUV(km + v2(14.f, 9.f)); ld *= clampf(1.f + (b.x - mapB(E, u3.x, u3.y).x) * 16.f + (b.x - mapB(E, u4.x, u4.y).x) * 7.f, .22f, 2.6f); }   /* moonlit relief */ surf += v3(.0080f, .0100f, .0135f) * (E.night * nt * ld); }
        }
        vec3 back = lerp(surf, v3(0), cloudA) + cloudL; bool opaque = ground || cloudA > .999f;
        // --- atmosphere: single scattering plus an isotropic multiple-scattering lift
        float te = ground ? tCloud : (cloudA > .5f ? tCloud : t1); int N = low ? 8 : 20; vec3 tau = v3(0); vec3 Li = v3(0); float pr = 3.f / (16.f * PI) * (1 + mu * mu), pm = .85f * hg(mu, .78f) + .15f * hg(mu, .2f); float span = te - t0;
        // grazing rays: concentrate samples near the perigee where the air is dense
        float tp = clampf(-dot(o, d), t0, te); float sa = (t0 - tp), sb = (te - tp); float w = 160.f; float ua = -logf(1 - sa / w), ub = logf(1 + sb / w); float prev = t0;
        for (int i = 0; i < N; i++) {
            float uu = lerp(ua, ub, (i + 1.f) / N), um = lerp(ua, ub, (i + xi) / N); auto inv = [&](float u) { return tp + (u < 0 ? -w * (expf(-u) - 1) : w * (expf(u) - 1)); }; float tn = i == N - 1 ? te : inv(uu), t = inv(um), ds = tn - prev; prev = tn; if (ds <= 0) continue;
            vec3 P = o + d * t; float r = length(P), h = fmaxf2(0.f, r - ER), dr = expf(-h / HR), dm = expf(-h / HM) + (E.region == 2 ? .030f * expf(-sqr((h - 15.5f) / 1.3f)) + .009f * expf(-sqr((h - 24.f) / 2.2f)) : 0.f), dz = fmaxf2(0.f, 1.f - fabsf(h - 25.f) / 15.f); vec3 ext = betaR() * dr + v3((BM + BMA) * dm) + betaO() * dz; vec3 tm = tau + ext * (ds * .5f); tau += ext * ds; float ms = dot(P, S) / r; vec3 sT = sunTrans(h, ms);
            vec3 sc = betaR() * v3(.97f, 1.10f, .94f) * (dr * pr) + v3(BM * dm * pm); vec3 multi = (betaR() * dr + v3(BM * dm)) * ((E.region == 0 ? .0175f : .024f) * saturate(ms * 2.5f + .35f)); Li += vexp(-tm) * (sc * sT + multi * v3(.78f, 1.00f, .98f) * saturate(ms * 3.f + .5f)) * ds;
            if (E.night > 0) { float ag = expf(-sqr((h - 92.f) / 13.f)); Li += v3(.30f, .62f, .22f) * (ag * ds * 2.6e-6f * E.night / fmaxf2(1e-3f, lum(EL))); }
        }
        L = back * vexp(tau * -.70f) + Li * EL; T = opaque ? v3(0) : vexp(-tau) * (1 - cloudA);
    }
    if (E.aurora > 0 && !low) L += aurora(E, o, ro, d, ground ? g0 : 1e9f, xi) * (cloudA > .9f && !ground ? .0f : 1.f);
    if (E.stars > 0 && !ground && !low) L += stars(dS, E.stars) * T;
    return L;
}
HD vec3 studioSky(const EarthP& E, vec3 d) { float u = d.z * .5f + .5f; vec3 c = lerp(v3(.10f, .10f, .105f), v3(.42f, .44f, .47f), smoothstep(.2f, .95f, u)); c += v3(1.6f) * smoothstep(.80f, .86f, d.z) * (fabsf(d.x) < .45f ? 1.f : 0.f); return c * E.sunL; }
// lat-long directions around E.up for the low-resolution bounce-light map
HD vec3 envDir(float u, float v, const EarthP& E) { float th = v * PI, ph = u * TAU; vec3 l = v3(sinf(th) * cosf(ph), sinf(th) * sinf(ph), cosf(th)); return E.east * l.x + E.north * l.y + E.up * l.z; }
HD vec3 skyLow(const EarthP& E, vec3 d) {
    if (!E.on) return v3(0); if (E.on == 2) return studioSky(E, d); if (E.on == 3) return v3(0);
    if (!E.envLo) return skyEarth(E, d, .5f, true);
    vec3 l = toLocal(E, d); float th = acosf(clampf(l.z, -1.f, 1.f)), ph = atan2f(l.y, l.x); if (ph < 0) ph += TAU; float x = ph / TAU * E.envW - .5f, y = clampf(th / PI * E.envH - .5f, 0.f, E.envH - 1.001f); int i = (int)floorf(x), j = (int)y; float fx = x - i, fy = y - j; int i0 = (i + E.envW) % E.envW, i1 = (i + 1) % E.envW; const vec4* e = E.envLo; vec4 r = (e[j * E.envW + i0] * (1 - fx) + e[j * E.envW + i1] * fx) * (1 - fy) + (e[(j + 1) * E.envW + i0] * (1 - fx) + e[(j + 1) * E.envW + i1] * fx) * fy; return v3(r.x, r.y, r.z);
}
HD vec3 skyFull(const EarthP& E, vec3 o, vec3 d, float xi, bool low) { if (!E.on || E.on == 3) return v3(0); if (E.on == 2) return studioSky(E, d); return skyEarth(E, d, xi, low); }
