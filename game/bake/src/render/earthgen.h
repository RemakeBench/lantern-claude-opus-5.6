// Synthesis of the regional Earth maps (clouds and ground), evaluated once per texel.
#pragma once
#include "shared.h"
// fbm with a rotation between octaves, so no lattice direction shows through at any scale
HD float efbm(vec3 p, int oct, float gain = .5f) { float s = 0, a = 1, n = 0; for (int i = 0; i < oct; i++) { s += a * gnoise(p); n += a; a *= gain; p = v3(.80f * p.y + .60f * p.z, -.80f * p.x + .36f * p.y - .48f * p.z, -.60f * p.x - .48f * p.y + .64f * p.z) * 2.03f + v3(17.3f, -5.1f, 9.7f); } return s / n; }
HD float efbm(vec2 p, int oct, float seed = 0.f, float gain = .5f) { return efbm(v3(.921f * p.x - .390f * p.y, .390f * p.x + .921f * p.y, seed + .37f), oct, gain); }
// Map coordinates: w in [-1,1] -> km, finer near the centre (cubic), covering +-EARTH_H km.
constexpr float EARTH_H = 2700.f;
HD float mapKm(float w) { return EARTH_H * w * (.32f + .68f * w * w); }
HD float mapInv(float x) { const float p = .32f / .68f; float q = x / (.68f * EARTH_H); float s = sqrtf(p / 3.f), a = q / (2.f * s * s * s); float as = logf(fabsf(a) + sqrtf(a * a + 1.f)); return clampf(2.f * s * sinhf(as / 3.f) * signf(a), -1.f, 1.f); }
HD vec2 rot2(vec2 p, float a) { float c = cosf(a), s = sinf(a); return {c * p.x - s * p.y, s * p.x + c * p.y}; }
HD vec2 warp2(vec2 p, float scale, float amp, int oct, float seed) { vec2 q = p * (1.f / scale); return p + v2(efbm(q, oct, seed), efbm(q + v2(37.1f, -11.7f), oct, seed + 5.f)) * amp; }
constexpr float CYC_X = 330.f, CYC_Y = 420.f;   // cyclone eye in region 0, km

HD float landHeight(int reg, vec2 p) {   // >0 land, km-ish
    float s = reg == 0 ? 3.f : reg == 1 ? 21.f : 43.f; vec2 q = warp2(p, 700.f, 210.f, 4, s); q = warp2(q, 120.f, 26.f, 4, s + 2);
    float h = efbm(q * (1.f / 1150.f), 7, s, .54f) * 1.25f;
    if (reg == 0) { h -= .40f + .5f * expf(-sqr(length(p - v2(330.f, 420.f)) / 1250.f)); 
        // an island arc
        float a = p.y + 520.f + 260.f * sinf(p.x / 620.f) + .00022f * p.x * p.x; float isl = expf(-sqr(a / 46.f)) * (efbm(q * (1.f / 62.f), 5, s + 4) * 1.6f + .10f); h = fmaxf2(h, isl);
        h = fmaxf2(h, .85f * (1.f - length(p - v2(1600.f, 980.f)) / 560.f) + .62f * efbm(q * (1.f / 260.f), 6, s + 16)); }   // a green archipelago in the open sea, a coast on the horizon
    if (reg == 1) { h += .26f - .75f * smoothstep(-260.f, 420.f, p.y * .55f - p.x * .25f - 380.f + 260.f * efbm(q * (1.f / 500.f), 4, s + 6)); }
    if (reg == 2) h -= .30f;
    return h;
}
HD vec4 earthGroundTexel(int reg, float u, float v) {   // x: land height, y: aridity, z: city light, w: shallow water
    vec2 p = v2(mapKm(2 * u - 1), mapKm(2 * v - 1)); float h = landHeight(reg, p); vec2 q = warp2(p, 300.f, 60.f, 4, 8.f);
    float arid = saturate((reg == 0 ? .30f : .5f) + 1.1f * efbm(q * (1.f / 900.f), 4, 13.f) + .25f * efbm(q * (1.f / 60.f), 4, 14.f));
    float relief = h > 0 ? h + .22f * ridged(v3(q.x / 120.f, q.y / 120.f, 3.f), 6) * saturate(h * 5.f) : h;
    float city = 0; vec2 cT[2][3][3]; bool okT[2][3][3] = {};
    if (h > 0.f) {
        // rivers: thin zero-crossings of a warped noise, towns gather along them and along the coast
        float rv = fabsf(efbm(warp2(p, 160.f, 55.f, 4, 31.f) * (1.f / 420.f), 4, 32.f)); float river = expf(-sqr(rv / .02f)); float coast = expf(-sqr((h - .01f) / .05f)); float attract = saturate(.10f + .8f * coast + .7f * river - .5f * arid * arid);
        float dens = saturate(.30f + 1.5f * efbm(warp2(p, 240.f, 60.f, 3, 51.f) * (1.f / 420.f), 4, 52.f)); attract = saturate(attract * (.35f + 1.1f * dens) + .30f * dens); float grit = .55f + .9f * fmaxf2(0.f, efbm(p * (1.f / 1.7f), 4, 5.f)) + .6f * fmaxf2(0.f, gnoise(p * 1.4f, 9.f));
        for (int k = 0; k < 5; k++) {   // metropolises, cities, towns, villages, hamlets
            float cell = k == 0 ? 330.f : k == 1 ? 118.f : k == 2 ? 41.f : k == 3 ? 15.f : 6.5f, rad = k == 0 ? 34.f : k == 1 ? 13.f : k == 2 ? 4.6f : k == 3 ? 1.7f : .75f; vec2 qq = p * (1.f / cell); int ix = (int)floorf(qq.x), iy = (int)floorf(qq.y);
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { uint32_t id = hash3(ix + i, iy + j, 101 + k + reg * 10); vec2 c = v2(ix + i + u01(id), iy + j + hashf(id, 1u)) * cell; float hc = landHeight(reg, c); if (hc < 0.004f) continue; float cc = expf(-sqr((hc - .01f) / .06f)), rr = expf(-sqr(fabsf(efbm(warp2(c, 160.f, 55.f, 4, 31.f) * (1.f / 420.f), 4, 32.f)) / .035f)); float pop = hashf(id, 2u); float ap0 = saturate(.12f + .75f * cc + .65f * rr); if (k == 1) ap0 = fmaxf2(ap0, .42f); if (k == 1 || k == 2) { cT[k - 1][j + 1][i + 1] = c; okT[k - 1][j + 1][i + 1] = pop < (k == 1 ? ap0 : ap0 * .55f); } float ap = ap0 * (k < 2 ? 1.f : .25f + 1.0f * dens); if (pop > ap * (k < 2 ? 1.f : .85f)) continue;
                vec2 d = p - c; float an = atan2f(d.y, d.x), R = rad * (.28f + 1.75f * hashf(id, 3u) * hashf(id, 13u)) * (1.f + .35f * gnoise(v3(cosf(an) * 1.4f, sinf(an) * 1.4f, u01(id) * 50.f)) + .22f * gnoise(d * (2.2f / rad), 3.f)); float r = length(d) / R; if (r > 5) continue; const float cut = 1.f - smoothstep(.50f * cell, .97f * cell, length(d)); if (cut <= 0) continue;
                float arms = powf(fabsf(cosf(an * (2.f + (id & 1)) + u01(id) * 6.f + .5f * gnoise(d * .3f, 2.f))), 9.f); float grid = 1.f; if (k < 3) { vec2 g1 = rot2(d + v2(gnoise(d * .11f, 31.f), gnoise(d * .11f, 32.f)) * 1.6f, hashf(id, 17u) * 1.57f); float sp = k == 0 ? 3.1f : k == 1 ? 2.3f : 1.6f; auto ln = [](float x, float w) { float f = fabsf(x - floorf(x + .5f)); return expf(-sqr(f / w)); }; float major = fmaxf2(ln(g1.x / sp, .085f), ln(g1.y / (sp * 1.25f), .075f)), minor = fmaxf2(ln(g1.x / sp * 3.f, .20f), ln(g1.y / sp * 3.f, .20f)); grid = .55f + .95f * major * (.4f + 1.2f * saturate(.5f + gnoise(d * .23f, 41.f))) + .16f * minor + 1.8f * expf(-sqr(r / .28f)); }
                city += cut * grid * (expf(-r * r * 1.6f) * 1.5f + .32f * expf(-r * 1.4f) + (hashf(id, 15u) < .38f ? .11f : .015f) * arms * expf(-r * .9f)) * (k == 0 ? 2.6f : k == 1 ? 1.9f : k == 2 ? 1.5f : 1.1f); }
        }
        {   // streets and arteries: bright ridges of warped noise at three scales, dark parks and water between them
            vec2 w1 = warp2(p, 5.f, 1.6f, 3, 71.f); float r1 = 1.f - fabsf(gnoise(w1 * (1.f / 2.6f), 72.f)) * 3.2f, r2 = 1.f - fabsf(gnoise(w1 * (1.f / 1.1f), 73.f)) * 2.8f, r3 = 1.f - fabsf(gnoise(warp2(p, 22.f, 7.f, 3, 74.f) * (1.f / 10.f), 75.f)) * 5.5f;
            float web = .16f + 1.0f * sqr(saturate(r1)) + .55f * sqr(saturate(r2)) + 1.1f * sqr(saturate(r3)); float block = saturate(.55f + 1.4f * efbm(p * (1.f / 4.5f), 4, 41.f)); city *= grit * web * block * 1.25f; }
        city *= smoothstep(0.f, .012f, h);
        // lit roads run from town to town: brightest near their ends, broken into beads, a little crooked
        for (int g = 0; g < 2; g++) for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) for (int n = 0; n < 4; n++) {
            int i2 = i + (n == 0 || n == 2 ? 1 : n == 3 ? -1 : 0), j2 = j + (n > 0 ? 1 : 0); if (i2 > 2 || i2 < 0 || j2 > 2 || !okT[g][j][i] || !okT[g][j2][i2]) continue;
            vec2 A = cT[g][j][i], D = cT[g][j2][i2] - A; float len = length(D); uint32_t hs = hash3((int)floorf(A.x), (int)floorf(A.y), 7 + n); if (len < 4.f || u01(hs) > (n < 2 ? .85f : .45f)) continue;
            float t = dot(p - A, D) / (len * len); if (t < 0 || t > 1) continue; vec2 nn = v2(-D.y, D.x) * (1.f / len); float bend = (gnoise(v3(t * len / 34.f, u01(hs) * 90.f, 1.f)) * 9.f + gnoise(v3(t * len / 9.f, u01(hs) * 90.f, 2.f)) * 2.2f) * 4.f * t * (1 - t);
            float dd = fabsf(dot(p - A, nn) - bend), wd = (g ? .50f : .80f) * (.6f + .8f * hashf(hs, 4u)); if (dd > wd * 3) continue;
            city += expf(-sqr(dd / wd)) * (g ? .22f : .30f) * (.25f + 1.4f * u01(hs ^ 91u)) * (.05f + .9f * expf(-fminf2(t, 1 - t) * len / (g ? 7.f : 20.f))) * (.05f + 2.4f * sqr(fmaxf2(0.f, gnoise(p * (1.f / 1.9f), 23.f))) * 1.6f + 1.5f * fmaxf2(0.f, gnoise(p * (1.f / 9.f), 24.f))); }
        city *= smoothstep(0.f, .012f, h); city += .05f * attract * saturate(efbm(p * (1.f / 7.f), 4, 77.f) * 2.f) * grit;
    }
    float sh = h < 0 ? expf(h * 26.f) : 0.f;
    return v4(relief, arid, city, sh);
}
HD vec4 earthCloudTexel(int reg, float u, float v) {    // x: optical thickness, y: top height km, z: cirrus, w: unused
    vec2 p = v2(mapKm(2 * u - 1), mapKm(2 * v - 1)); float sd = reg * 17.f + 1.f;
    vec2 q = warp2(p, 520.f, 150.f, 5, sd), qs = warp2(q, 95.f, 24.f, 4, sd + 3); 
    float r = 1e6f, mass = 0, top = 0; vec2 e = p - v2(CYC_X, CYC_Y);
    float cyBlend = 0;
    if (reg == 0) {
        // whole neighbourhood is dragged round the storm: rotate sample points along log-spirals, coarse structure most
        float r0 = length(e), an = atan2f(e.y, e.x); vec2 ew = e + v2(efbm(e * (1.f / 150.f), 4, 60.f), efbm(e * (1.f / 150.f), 4, 61.f)) * (26.f * smoothstep(20.f, 260.f, r0)) + v2(efbm(e * (1.f / 47.f), 4, 67.f), efbm(e * (1.f / 47.f), 4, 68.f)) * (13.f * smoothstep(26.f, 90.f, r0)); r = length(ew);
        float lr = logf(fmaxf2(r, 7.f) / 1000.f), k = 3.3f, fade = 1.f - smoothstep(650.f, 1300.f, r); 
        float lrc = logf(fmaxf2(r, 78.f) / 1000.f); float lr1 = logf(fmaxf2(r, 58.f) / 1000.f); vec2 e1 = rot2(ew, k * lr1 * fade), e2 = rot2(ew, k * .30f * lrc * fade), e3 = rot2(ew, k * .05f * lrc * fade);   // small features are sheared far less than the bands that carry them
        float b1 = efbm(e1 * (1.f / 210.f), 6, 62.f, .55f), b2 = efbm(e2 * (1.f / 58.f), 6, 63.f, .55f), b3 = efbm(e3 * (1.f / 15.f), 5, 64.f, .55f), rid = ridged(v3(e2.x / 34.f, e2.y / 34.f, 9.f), 4);
        float th = an + k * logf(fmaxf2(r, 26.f) / 100.f); float b4 = efbm(ew * (1.f / 8.5f), 5, 66.f, .6f), arm = .5f + .5f * cosf(2.f * th + 2.1f * b1 + .7f * b2), arm3 = .5f + .5f * cosf(5.f * th + 4.5f * b1 + 1.2f * b2);
        float core = expf(-powf(r / 215.f, 3.f)), shield = expf(-sqr(r / 430.f)), outer = expf(-sqr(r / 820.f));
        // convective towers riding the bands: rounded heads at three sizes, tight on the inner side of an arm
        vec2 ej = e3 + v2(efbm(e3 * (1.f / 19.f), 3, 81.f), efbm(e3 * (1.f / 19.f), 3, 82.f)) * 7.f; float c1 = worley2(ej * (1.f / 27.f), 12u).f1, c2 = worley2(ej * (1.f / 11.f), 13u).f1, c3 = worley2(ej * (1.f / 4.6f), 14u).f1; float head = sqrtf(fmaxf2(0.f, 1.f - sqr(c1 / .85f))), head2 = sqrtf(fmaxf2(0.f, 1.f - sqr(c2 / .85f))), head3 = sqrtf(fmaxf2(0.f, 1.f - sqr(c3 / .85f))); float tx = smoothstep(110.f, 390.f, r + 90.f * b1); float gran = (.62f * (head - .55f) + .46f * (head2 - .55f) * lerp(.75f, 1.f, tx) + .13f * (head3 - .55f) * lerp(.4f, 1.f, tx)) * lerp(.72f, 1.f, tx); b4 *= lerp(.60f, 1.f, tx);   /* silky inner canopy, cells only in the outer bands */
        mass = 1.05f * core + shield * (.34f + .62f * (arm - .5f) * (.55f + 1.1f * saturate(.5f + 1.2f * efbm(e2 * (1.f / 130.f), 4, 69.f))) * smoothstep(60.f, 330.f, r) + .34f * (arm3 - .5f) + .30f * b1) + outer * (.95f * (arm - .60f) + 1.05f * b1) + (.62f * b2 + .30f * b3 + .52f * gran + .16f * b4) * (.30f + .70f * outer) * (1.f - .15f * core) + .30f * (rid - .5f) * outer - .17f;
        float eye = smoothstep(12.f, 23.f, r + 3.2f * gnoise(v3(cosf(an) * 1.5f, sinf(an) * 1.5f, 4.f)) + 1.6f * b3); float moat = expf(-sqr((r - 74.f - 14.f * cosf(th)) / 17.f)); mass -= .20f * moat * (.60f + 2.2f * b2 + 1.2f * b3); float fil = efbm(v3((ew.x * cosf(th) + ew.y * sinf(th)) / 52.f, th * 5.5f + r / 60.f, r / 9.5f), 5, .62f), fine = efbm(ew * (1.f / 4.4f), 5, 88.f, .62f), fine2 = efbm(rot2(ew, k * .12f * lrc) * (1.f / 10.5f), 4, 89.f);   /* fibrous outflow and fine turbulence over the whole disc */
        mass = lerp(.10f + .95f * b3 + .35f * fine, mass, eye);
        float hx = .62f * core + .42f * shield + .24f * outer * arm + .28f * b2 + .16f * b3 + .28f * gran * (1.f - .55f * core) + .06f * b4 + .08f * (rid - .5f) + .02f * core * sinf(6.f * th + 3.f * b2) + (.17f * fine * lerp(.62f, 1.f, tx) + .15f * fine2 * lerp(.75f, 1.f, tx) + lerp(.05f, .075f, tx) * fil * (1.f - .8f * moat)) * (.35f + .65f * shield);
        top = lerp(1.0f, 2.0f + 12.5f * (1.f - expf(-1.05f * fmaxf2(0.f, hx))) - .55f * moat, eye) + (1.1f + 1.5f * fine + 1.1f * b4) * expf(-sqr((r - 33.f - 6.f * b2) / 16.f));
        cyBlend = saturate(outer * 1.35f - .12f); qs = lerp(qs, v2(CYC_X, CYC_Y) + e3, fade * .8f); q = lerp(q, v2(CYC_X, CYC_Y) + e2, fade * .6f);
    }
    // open weather: synoptic patches, cumulus fields, broken streets
    float syn = efbm(q * (1.f / 780.f), 4, sd + 7), mes = efbm(qs * (1.f / 150.f), 6, sd + 9, .56f), cu = efbm(qs * (1.f / 24.f), 6, sd + 11, .58f), rg = ridged(v3(qs.x / 55.f, qs.y / 55.f, sd), 5);
    Worley2 cell = worley2(warp2(p, 60.f, 16.f, 3, sd + 15) * (1.f / 27.f), 5u + reg); float cells = smoothstep(.10f, .55f, cell.f1) * .5f; 
    float cover = saturate(.42f + 1.25f * syn); float D = 1.25f * syn + .95f * mes + .62f * cu + .30f * (rg - .5f) + .22f * (cells - .25f) - (reg == 1 ? -.06f : .13f);
    float topo = .7f + 3.2f * saturate(D * 1.2f) + 5.5f * smoothstep(.55f, 1.2f, D + .25f * cu) + .5f * cu; 
    float dens = lerp(D, fmaxf2(mass, D * .55f), cyBlend); top = reg == 0 ? lerp(topo, top, cyBlend) : topo; top = .7f + (top - .7f) * .60f * powf(saturate(dens * .95f), .8f);
    float wisp = efbm(p * (1.f / 9.f), 5, sd + 31, .6f); float dn = dens + .16f * wisp; float tau = dn > 0 ? 15.f * powf(dn, 2.15f) : 0.f; if (reg == 0) tau += .75f * sqr(smoothstep(-.30f, .35f, dn + .22f * efbm(warp2(p, 40.f, 12.f, 3, sd + 71) * (1.f / 17.f), 5, sd + 72, .6f)));   /* thin half-transparent decks between the thick ones */ if (reg == 1) tau *= .8f; if (reg == 2) { float tw = smoothstep(.20f, .62f, efbm(warp2(p, 90.f, 38.f, 5, 91.f) * (1.f / 95.f), 6, 92.f, .6f) + .22f * efbm(p * (1.f / 9.f), 5, 94.f, .6f)); top = fmaxf2(.7f + (top - .7f) * .6f, .8f + 12.f * tw * saturate(.62f + .9f * efbm(p * (1.f / 13.f), 4, 93.f))); tau = tau * .45f + 9.f * tw;   /* storm towers that break the line of the limb */ }
    float clus = saturate(.15f + 2.0f * efbm(warp2(p, 70.f, 24.f, 3, sd + 27) * (1.f / 88.f), 4, sd + 28)); float speck = smoothstep(.16f, .72f, efbm(p * (1.f / 6.5f), 6, sd + 20, .66f) + .75f * mes + .40f * cu + .35f * clus) * smoothstep(-.55f, -.05f, D) * clus * 5.5f; if (reg == 1) speck = 0; if (dens < .12f) { tau = fmaxf2(tau, speck * saturate(1 - dens * 8)); }
    float ci = efbm(v3((q.x * .86f + q.y * .5f) / 360.f, (q.y * .86f - q.x * .5f) / 52.f, sd), 6, .58f); float cir = saturate(ci * 1.5f + .35f * syn - .10f) * .8f; if (reg == 0) cir = fmaxf2(cir * (1 - .5f * cyBlend), .55f * cyBlend * saturate(.3f + 1.6f * efbm(rot2(e, 2.f * logf(fmaxf2(length(e), 9.f) / 1000.f)) * (1.f / 95.f), 5, 70.f)) * smoothstep(120.f, 330.f, r));
    if (reg == 0 && r < 1100.f) {
        float an = atan2f(e.y, e.x), a2 = an + .95f * logf(fmaxf2(r, 20.f) / 300.f); vec3 qd = v3(cosf(a2), sinf(a2), 0);
        float pat = efbm(p * (1.f / 95.f), 4, sd + 44); float st = efbm(v3(qd.x * 13.f, qd.y * 13.f, r / 105.f + 3.f + pat), 5, .60f), st2 = pat, edge = efbm(v3(qd.x * 3.2f, qd.y * 3.2f, 7.f), 3);
        float reach = 410.f + 190.f * edge + 90.f * st; float canopy = (1.f - smoothstep(reach * .45f, reach * 1.25f, r)) * smoothstep(26.f, 70.f, r);
        cir += canopy * fmaxf2(0.f, .30f + 1.15f * st + .9f * st2) * 3.0f * (.45f + 1.3f * saturate(.45f + .9f * efbm(warp2(p, 60.f, 20.f, 3, sd + 51) * (1.f / 21.f), 5, sd + 52, .6f)));
    }
    if (reg == 0) cir *= .28f + 1.5f * saturate(.38f + 1.0f * efbm(warp2(p, 30.f, 9.f, 3, sd + 61) * (1.f / 9.5f), 5, sd + 62, .62f));   // no smooth veil: cirrus is always torn
    if (reg == 2) cir *= .15f;
    return v4(tau, fmaxf2(.4f, top), cir, cover);
}
