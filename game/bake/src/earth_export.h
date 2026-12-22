// Turns the film's procedural Earth (earthgen.h, earth.h) into the maps the game samples. One call = one sub-sample of one output texel.
// The caller averages K x K sub-samples and then encodes. mapA/mapB read the same 16384/8192 maps the film renderer reads.
#pragma once
#include "render/earth.h"

struct EarthOut { vec3 cloud, cloudn, surface, ground, lights; };   // linear values, before encoding
struct EarthStats { float tau, top, cir, light, ld, h; };
constexpr float ENC_TAU = 6.f, ENC_TOP = 13.f, ENC_H = 1.6f, ENC_LD = 8.f, ENC_LIGHT = 24.f, OCEAN_GAIN = 4.f;

HD EarthOut earthSample(const EarthP& E, vec3 sunLocal, float u, float v) {
    EarthOut o; vec2 km = v2(mapKm(2 * u - 1), mapKm(2 * v - 1)); vec4 m = mapA(E, u, v), b = mapB(E, u, v);
    o.cloud = v3(m.x, m.y, m.z);
    {   // cloud-top normal: the film's three-scale slope at its nearest distance
        const float top = m.y, dx = 1.1f, dw = dx * 6.f, ds = .46f; auto H = [&](float x, float y) { vec2 q = mapUV(km + v2(x, y)); return mapA(E, q.x, q.y).y - top; };
        float hx = H(dx, 0), hy = H(0, dx), hX = H(dw, 0), hY = H(0, dw); float crisp = .25f + 1.05f * smoothstep(-.15f, .40f, gnoise(v3(km.x / 41.f, km.y / 41.f, 9.f)) + .5f * gnoise(v3(km.x / 13.f, km.y / 13.f, 3.f))), hs = crisp * dx / ds; float h3 = H(ds, 0) * hs, h4 = H(0, ds) * hs;
        vec3 nn = normalize(v3(-(h3 + hx * .95f + hX * .55f) / dx, -(h4 + hy * .95f + hY * .55f) / dx, 1.f));
        // sun visibility of the cloud top for the film's daylight direction
        float th = length(km) / ER, st = sinf(th); vec2 kd = normalize(km); vec3 up = v3(kd.x * st, kd.y * st, cosf(th)); float mus = dot(up, sunLocal), occ = 0, alt = top * .85f; vec3 hv = sunLocal - up * mus; float hl = length(hv); vec2 sd = v2(hv.x, hv.y) * (1.f / fmaxf2(hl, 1e-3f)); float tn = fmaxf2(mus, .02f) / fmaxf2(hl, .05f);
        for (int k = 0; k < 5; k++) { float s = k == 0 ? .7f : k == 1 ? 1.8f : k == 2 ? 4.5f : k == 3 ? 11.f : 26.f; float hz = alt + s * tn; if (hz > 16) break; vec2 q = mapUV(km + sd * s); vec4 mm = mapA(E, q.x, q.y); occ += smoothstep(-.4f, 1.6f, mm.y - hz) * saturate(mm.x * .10f) * (k == 0 ? .5f : .75f); }
        o.cloudn = v3(nn.x, nn.y, expf(-occ * 1.9f));
    }
    const bool land = b.x > 0; vec3 alb;
    if (land) {
        float hh = b.x, ar = b.y, det = fbm(v3(km.x * .11f, km.y * .11f, 2.f), 5); vec3 veg = lerp(v3(.014f, .036f, .010f), v3(.045f, .070f, .020f), saturate(ar * 1.3f + det)), dry = lerp(v3(.15f, .115f, .060f), v3(.26f, .21f, .13f), saturate(.5f + det));
        alb = lerp(veg, dry, smoothstep(.42f, .72f, ar + .35f * det)); alb = lerp(alb, v3(.17f, .15f, .125f), smoothstep(.45f, .8f, hh)); alb = lerp(alb, v3(.75f, .77f, .8f), smoothstep(.86f, 1.05f, hh + .2f * det));
    } else {
        vec3 deep = v3(.0014f, .0068f, .0235f), sha = v3(.03f, .13f, .14f); float cur = fbm(v3(km.x * .012f, km.y * .012f, 7.f), 5), cur2 = fbm(warp2(km, 90.f, 40.f, 3, 17.f) * (1.f / 260.f), 5, 18.f);
        alb = deep * (1.f + .9f * cur) + v3(.0004f, .0030f, .0034f) * sqr(saturate(cur2 * 1.8f + .15f)); alb = lerp(alb, sha, b.w * .55f) * (1.15f * OCEAN_GAIN);
    }
    o.surface = vmin(alb, v3(1));
    float ld = land ? .22f + 1.5f * sqr(saturate(.42f + .9f * fbm(v3(km.x * .012f, km.y * .012f, 5.f), 6))) + 1.2f * saturate(b.x * 1.4f - .25f) : .16f;
    if (land) { vec2 u3 = mapUV(km + v2(4.f, 3.f)), u4 = mapUV(km + v2(14.f, 9.f)); ld *= clampf(1.f + (b.x - mapB(E, u3.x, u3.y).x) * 16.f + (b.x - mapB(E, u4.x, u4.y).x) * 7.f, .22f, 2.6f); }
    o.ground = v3(land ? 1.f : 0.f, fmaxf2(b.x, 0.f), ld);
    float tw = .75f + .5f * gnoise(km * 2.3f), c = b.z * tw, hue = saturate(.45f + .9f * gnoise(km * .031f, 3.f) + .5f * gnoise(km * .4f, 8.f) + c * .10f);
    o.lights = lerp(v3(1.f, .46f, .13f), lerp(v3(1.f, .74f, .42f), v3(.80f, .92f, 1.f), saturate(hue * 2.f - 1.f)), saturate(hue * 2.f)) * fmaxf2(c, 0.f);
    return o;
}
HD EarthOut operator+(const EarthOut& a, const EarthOut& b) { return {a.cloud + b.cloud, a.cloudn + b.cloudn, a.surface + b.surface, a.ground + b.ground, a.lights + b.lights}; }
HD float srgbEnc(float x) { x = saturate(x); return x <= .0031308f ? 12.92f * x : 1.055f * powf(x, 1.f / 2.4f) - .055f; }
HD uint8_t q8(float x) { return (uint8_t)(saturate(x) * 255.f + .5f); }
// 5 maps x RGB8. The decode formulas are written to the JSON by tools/earth_json.mjs; keep both in step.
HD void earthEncode(EarthOut o, float inv, uint8_t* p) {
    vec3 c = o.cloud * inv, n = o.cloudn * inv, s = o.surface * inv, g = o.ground * inv, l = o.lights * inv;
    p[0] = q8(1.f - expf(-c.x / ENC_TAU)); p[1] = q8(c.y / ENC_TOP); p[2] = q8(1.f - expf(-c.z));
    p[3] = q8(n.x * .5f + .5f); p[4] = q8(n.y * .5f + .5f); p[5] = q8(n.z);
    p[6] = q8(srgbEnc(s.x)); p[7] = q8(srgbEnc(s.y)); p[8] = q8(srgbEnc(s.z));
    p[9] = q8(g.x); p[10] = q8(sqrtf(g.y / ENC_H)); p[11] = q8(sqrtf(g.z / ENC_LD));
    for (int k = 0; k < 3; k++) p[12 + k] = q8(powf(saturate(l[k] / ENC_LIGHT), 1.f / 2.2f));
}
constexpr int EARTH_MAPS = 5; inline const char* earthMapName(int i) { static const char* n[] = {"cloud", "cloudn", "surface", "ground", "lights"}; return n[i]; }
// Film daylight in the local Earth frame (x east, y north, z up): mean of beats 1 and 2.
HD vec3 filmDaySun() { return normalize(v3(-.82f, 0.f, .57f)); }
