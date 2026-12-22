// Procedural surface evaluation: every texture in the film is computed here from object-space position, uv and wear attributes.
#pragma once
#include "bsdf.h"

struct Ctx {
    vec3 pl, nl;       // object-space position (scaled to metres) and normal
    vec2 uv; float edge, mask;
    vec3 n;            // world shading normal facing the viewer
    float seed, tint, emit, occ;   // occ: 0..1 local occlusion from one short ray (camera hits only)
    float foot;        // pixel footprint in metres
    bool cam, front;
    vec3 tl, bl, tw, bw;   // tangent frame (local, world); along u,v for uv patterns
};
HD bool uvPattern(int p) { return p == PT_KNURL || p == PT_RIBS || p == PT_TREAD || p == PT_WEAVE || p == PT_QUILT || p == PT_PANELS || p == PT_BRUSHED; }
HD vec2 rot2m(vec2 p, float a) { float c = cosf(a), s = sinf(a); return {c * p.x - s * p.y, s * p.x + c * p.y}; }
HD vec2 planar(vec3 p, vec3 n) { vec3 a = vabs(n); return a.z >= a.x && a.z >= a.y ? v2(p.x, p.y) : (a.y >= a.x ? v2(p.z, p.x) : v2(p.y, p.z)); }

// random straight hairline scratches; returns coverage 0..1
HD float scratches(vec2 p, float cell, float width, uint32_t seed, float density) {
    vec2 q = p * (1.f / cell); float r = 0;
    int ix = (int)floorf(q.x), iy = (int)floorf(q.y);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        uint32_t h = hash3(ix + i, iy + j, (int)seed);
        if (u01(h) > density) continue;
        uint32_t h2 = hash1(h);
        vec2 c = v2(ix + i + (h2 & 255) / 255.f, iy + j + ((h2 >> 8) & 255) / 255.f);
        float a = ((h2 >> 16) & 255) / 255.f * PI, len = .15f + .8f * ((h2 >> 24) / 255.f);
        vec2 d = v2(cosf(a), sinf(a)), e = q - c;
        float along = dot(e, d), bend = .06f * sinf(along * 5.f + a * 7), off = fabsf(cross(d, e) + bend);
        float t = 1.f - fabsf(along) / len; if (t <= 0) continue;
        float w = width / cell * (.4f + .6f * t);
        r = fmaxf2(r, saturate(1.5f - off / w) * saturate(t * 4));
    }
    return saturate(r);
}

struct TexFetch { const Tex* t; };
#if !defined(__CUDA_ARCH__)
inline vec4 texSample(const Tex& t, float u, float v) {
    if (!t.px || t.w < 2) return {0, 0, 0, 0};
    float x = clampf(u, 0, .99999f) * t.w - .5f, y = clampf(v, 0, .99999f) * t.h - .5f;
    int x0 = (int)floorf(x), y0 = (int)floorf(y); float fx = x - x0, fy = y - y0;
    auto g = [&](int a, int b) { a = a < 0 ? 0 : (a >= t.w ? t.w - 1 : a); b = b < 0 ? 0 : (b >= t.h ? t.h - 1 : b); const uint8_t* q = t.px + 4 * ((size_t)b * t.w + a); return vec4{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f, q[3] / 255.f}; };
    return (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy;
}
#else
__device__ __forceinline__ vec4 texSample(const Tex& t, float u, float v) {
    if (!t.obj) return {0, 0, 0, 0};
    float4 r = tex2D<float4>((cudaTextureObject_t)t.obj, u, v); return {r.x, r.y, r.z, r.w};
}
#endif

// fine height field for bump mapping, metres
HD float bumpHeight(const Mat& m, const Ctx& c, vec3 p, vec2 uv, float fine) {
    float h = 0;
    if (m.bump > 0 && m.kind != MK_FOIL && m.kind != MK_LEAF) h += m.bump * fine * (gnoise(p * m.bumpScale) + .5f * gnoise(p * (m.bumpScale * 2.7f)));
    switch (m.pattern) {
        case PT_KNURL: { float k = TAU / m.pat.x; h += m.pat.x * .18f * fminf2(fabsf(sinf((uv.x + uv.y) * k * .5f)), fabsf(sinf((uv.x - uv.y) * k * .5f))); break; }
        case PT_RIBS: { float x = uv.x / m.pat.x; h += (m.pat.y > 0 ? m.pat.y : m.pat.x * .3f) * sqrtf(fmaxf2(0.f, 1.f - sqr(2.f * fractf(x) - 1.f))); break; }
        case PT_TREAD: { vec2 q = v2(fractf(uv.x / m.pat.x) - .5f, fractf(uv.y / m.pat.x) - .5f); h += m.pat.x * .12f * (1.f - smoothstep(.26f, .36f, length(q))); break; }
        case PT_WEAVE: {
            float k = PI / m.pat.x; float a = sinf(uv.x * k), b = sinf(uv.y * k); int ix = (int)floorf(uv.x / m.pat.x) + (int)floorf(uv.y / m.pat.x);
            h += fine * m.pat.x * .16f * ((ix & 1) ? fabsf(a) * (1 - .4f * fabsf(b)) : fabsf(b) * (1 - .4f * fabsf(a)));
            h += .0006f * gnoise(p * 55.f) + .00025f * gnoise(p * 170.f); break; }
        case PT_QUILT: {
            float s = .7071f / m.pat.x; vec2 q = v2((uv.x + uv.y) * s, (uv.x - uv.y) * s);
            float dx = .5f - fabsf(fractf(q.x) - .5f), dy = .5f - fabsf(fractf(q.y) - .5f);
            float puff = (1.f - expf(-dx * 9.f)) * (1.f - expf(-dy * 9.f));
            float wr = gnoise(p * (2.4f / m.pat.x)) * .5f + gnoise(p * (6.f / m.pat.x)) * .22f;
            h += m.pat.y * puff * (1.f + .35f * wr) + m.pat.y * .12f * wr;
            float d = fminf2(dx, dy); if (d < .02f) { float al = dx < dy ? q.y : q.x; h += m.pat.y * .10f * fine * (fractf(al * 14.f) < .6f ? 1.f : 0.f); }
            break; }
        case PT_PANELS: {
            float sx = fabsf(fractf(uv.x / m.pat.x + .5f) - .5f) * m.pat.x, sy = fabsf(fractf(uv.y / m.pat.y + .5f) - .5f) * m.pat.y;
            float d = fminf2(sx, sy); h -= m.pat.z * .7f * (1.f - smoothstep(m.pat.z * .4f, m.pat.z, d));
            uint32_t id = hash3((int)floorf(uv.x / m.pat.x + .5f), (int)floorf(uv.y / m.pat.y + .5f), 5);
            h += (sx * (u01(id) - .5f) + sy * (hashf(id) - .5f)) * .004f + .0012f * gnoise(v3(uv.x * 1.3f, uv.y * 1.3f, u01(id) * 40.f)); break; }
        case PT_BRUSHED: h += fine * .000012f * gnoise(v3(uv.x * 30.f, uv.y * 2600.f, 0)); break;
        default: break;
    }
    return h;
}

HD Surf evalMaterial(const Mat& m, const Ctx& c, const Tex* texs, bool clay) {
    Surf s; s.n = c.n; s.coat = 0; s.coatA = .0064f; s.trans = v3(0); s.sheen = v3(0); s.emit = v3(0); s.opacity = 1; s.f0 = v3(.04f); s.a = .25f;
    float so = c.seed * 3.17f; vec3 p = c.pl + v3(so, so * 1.7f, -so * .6f);
    if (clay && !(m.flags & MF_CLAYKEEP) && m.kind != MK_GLASS && m.kind != MK_LIQUID) {
        s.alb = v3(.45f); s.f0 = v3(.03f); s.a = .36f; s.aov = s.alb;
        if (m.kind == MK_DECAL) s.alb = s.aov = v3(.30f);
        if (m.kind == MK_SCREEN && m.tex >= 0) { vec4 t = texSample(texs[m.tex], c.uv.x, 1.f - c.uv.y); s.emit = v3(t.x, t.y, t.z) * m.emit * c.emit; }
        return s;
    }
    vec3 col = m.color; float rough = m.rough, metallic = m.metallic, coat = m.coat;
    float tintv = 1.f + m.tint * c.tint;
    float q = m.noise;
    float nlow = c.cam ? fbm(p * (3.1f * q), 3) : 0.f;                         // broad blotches
    vec2 pp = planar(c.pl, c.nl);
    float fineFade = saturate(1.5f - c.foot * 900.f);                        // sub-millimetre detail dies out with distance
    vec3 f0m = v3(.04f);

    switch (m.kind) {
        case MK_PAINT: {
            if (m.pattern == PT_HAZARD) { float k = fractf((pp.x + pp.y) * .7071f / m.pat.x * .5f + 1000.f); if (k > .5f) col = m.color2; }
            col = col * tintv;
            float seam = 0;
            if (m.pattern == PT_PANELS) {
                int ix = (int)floorf(c.uv.x / m.pat.x + .5f), iy = (int)floorf(c.uv.y / m.pat.y + .5f);
                uint32_t id = hash3(ix, iy, 11 + (int)(c.seed * 7)); float r = u01(id) - .5f, r2 = hashf(id) - .5f;
                col = col * (1.f + m.pat.w * r * 2.f) * v3(1.f + .04f * r2, 1.f, 1.f - .10f * m.pat.w * 3.f * fmaxf2(r2, 0));
                float sx = fabsf(fractf(c.uv.x / m.pat.x + .5f) - .5f) * m.pat.x, sy = fabsf(fractf(c.uv.y / m.pat.y + .5f) - .5f) * m.pat.y;
                float d = fminf2(sx, sy); seam = 1.f - smoothstep(m.pat.z * .5f, m.pat.z * 1.1f + c.foot * .7f, d);
                float gr = 1.f - smoothstep(0.f, .10f, d); col = col * (1.f - .28f * m.grime * gr * (.6f + nlow));
                col = col * (1.f - .82f * seam);
                rough = rough + .25f * r2;
            }
            if (!c.cam) { // cheap average for bounces
                col = col * (1.f - .15f * m.grime); rough = fminf2(1.f, rough + .05f); break;
            }
            float n1 = fbm(p * (46.f * q), 5, .56f), n2 = gnoise(p * (11.f * q)), nm = gnoise(p * (4.6f * q) + v3(3.f, 7.f, 1.f));
            // where hands, boots and tools actually go: a few worked patches, long calm stretches in between
            float use = smoothstep(-.30f, .50f, gnoise(p * (1.9f * q)) * 1.25f + nm * .55f + .10f), lw = m.wear * (.35f + 1.75f * use);
            float chip = c.edge * (.56f + .85f * lw) + n1 * .62f + n2 * .32f + nm * .30f - (1.17f - .34f * lw);
            // knocks on open faces: rare, of very different size, torn along one direction
            Worley2 wo = worley2(pp * (11.f * q) + v2(so, -so), 3u); float pick = u01(hash1(wo.id));
            if (pick < lw * .30f) { float hs = hashf(wo.id, 9u), an = u01(wo.id ^ 77u) * TAU; vec2 e = rot2m(wo.d, an); float rr = length(v2(e.x * (1.2f + 3.2f * hashf(wo.id, 4u)), e.y)); chip = fmaxf2(chip, .015f + .23f * m.wear * hs * hs * hs - rr + n1 * .30f + nm * .05f - .05f); }
            // crumbs of lost paint around a bigger loss, and fine pinholes in the worked patches
            { Worley2 w3 = worley2(pp * (105.f * q) + v2(so, so), 8u); float near = smoothstep(-.24f, -.02f, chip), pr = u01(hash1(w3.id)); if (chip < 0 && pr < near * .55f + .10f * m.wear * use * use) chip = fmaxf2(chip, (.05f + .20f * hashf(w3.id, 2u) * hashf(w3.id, 5u)) - w3.f1 + n1 * .16f); }
            // edges rubbed thin: the primer grins through as a broken line before anything chips
            float rub = smoothstep(.62f, 1.02f, c.edge + n1 * .30f + nm * .18f) * saturate(.15f + lw * 1.9f);
            // scuffs: short bundles of strokes in the direction of the pass, burnished or left behind by rubber
            float scuff = 0, rubber = 0; { float cs = q * (2.6f + 2.2f * u01(hash1((uint32_t)(c.seed * 31.f) + 5u))); vec2 cq = pp * cs; int ix = (int)floorf(cq.x), iy = (int)floorf(cq.y); uint32_t id = hash3(ix, iy, 57 + (int)(c.seed * 9.f)); if (u01(id) < lw * .55f * use) { float an = hashf(id, 1u) * TAU, sx = 1.3f + 2.6f * hashf(id, 21u), sy = 3.6f + 6.f * hashf(id, 22u), fr = 40.f + 120.f * hashf(id, 23u), st0 = .25f + .75f * hashf(id, 24u); vec2 l = rot2m(v2(fractf(cq.x) - .5f, fractf(cq.y) - .5f), an); l.y += l.x * l.x * (hashf(id, 6u) - .5f) * 2.2f + .03f * gnoise(v3(l.x * 4.f, hashf(id, 25u) * 40.f, 1.f)); float win = saturate(1.f - length(v2(l.x * sx, l.y * sy)) * 1.02f); float st = gnoise(v3(l.x * 4.f, l.y * fr, hashf(id, 3u) * 50.f)) * .7f + nm * .35f + n1 * .35f; float v = win * smoothstep(-.05f, .55f, st) * st0 * saturate(1.7f - c.foot * 300.f * q); if (hashf(id, 8u) < .30f) rubber = v; else scuff = v; } }
            float scr = 0;
            if (m.scratch > 0) {
                float f1 = saturate(1.6f - c.foot * 1200.f * q);
                scr = fmaxf2(scratches(pp, .11f / q, .00022f / q, 11u + (uint32_t)(c.seed * 13), .75f * m.scratch) * .9f, scratches(pp, .035f / q, .00012f / q, 23u + (uint32_t)(c.seed * 5), .6f * m.scratch) * .6f) * lerp(.35f, 1.f, f1) * saturate(.45f + 1.1f * nlow + m.scratch * .4f);
            }
            // sun bleaching and stains
            col = col * (1.f + .10f * nlow); { float g = lum(col); col = lerp(col, v3(g), saturate(.14f * (nlow + .4f)) * (m.streak > .1f ? 1.f : .5f)); }
            if (m.streak > 0) {
                vec3 d = m.streakDir; float al = dot(p, d); vec3 perp = p - d * al;
                float sn = fbm(perp * (21.f * q) + d * (al * .7f * q), 4), sm = gnoise(p * (1.7f * q));
                float st = saturate((sn * 1.7f + sm * .8f) - .12f) * m.streak;
                col = lerp(col, col * v3(.50f, .40f, .29f), saturate(st * .85f));
                rough += .12f * st;
            }
            // dirt starts in corners and seams (occlusion ray), breaks up as it spreads, and is wiped thin where people touch
            float gd = c.occ * (1.05f + .55f * n1 + .45f * n2) + fmaxf2(0.f, nlow * .55f + n1 * .22f - .10f) * (1.f - .55f * use); float g = saturate(m.grime * (gd * 1.35f)), gx = saturate(m.grime * 1.15f * smoothstep(.40f, 1.15f, c.occ + .10f * n1 + .12f * nm));
            if (m.flags & MF_MASKDIRT) gx = saturate(gx + m.grime * 1.3f * c.mask * saturate(.55f + 1.1f * n1 + .5f * n2));
            col = lerp(col, col * v3(.34f, .285f, .215f), g); col = lerp(col, col * v3(.55f, .48f, .40f), gx * .7f); rough = lerp(rough, .8f, saturate(g + gx) * .6f);
            if (rub > 0 && chip <= 0) { col = lerp(col, m.color2 * 1.05f, rub * .62f); rough = lerp(rough, .42f, rub * .5f); }
            if (scuff > .01f) { col = lerp(col, vmin(col * 1.22f + v3(.035f), v3(.92f)), scuff * .60f); rough = lerp(rough, rough * .72f, scuff); }
            if (rubber > .01f) { col = lerp(col, v3(.035f, .033f, .031f), rubber * .62f); rough = lerp(rough, .72f, rubber); }
            rough = saturate(rough * (1.f + .32f * nlow + .14f * n1));
            if (scr > .02f) { col = lerp(col, lerp(col * 1.35f + v3(.05f), m.color2, m.wear * .6f), scr * .75f); rough = lerp(rough, .55f, scr * .5f); }
            if (chip > 0) {   // topcoat edge, primer of uneven width, then metal with its own scratches and a little oxide
                float w = .035f + .10f * saturate(.5f + 1.3f * nm + .5f * n2), inner = smoothstep(.0f, .022f, chip), deep = smoothstep(w, w + .022f, chip + n1 * .05f);
                vec3 prim = lerp(m.color2, col, .22f) * (1.f + .22f * n1), met = vmax(m.metal, v3(.40f, .395f, .385f)) * (.84f + .30f * n1 + .20f * nlow); float fs = scratches(pp, .016f / q, .00012f / q, 91u, .8f) * fineFade; met = lerp(met, vmin(met * 1.45f, v3(.95f)), fs); met = lerp(met, met * v3(.62f, .50f, .40f), saturate(.55f * smoothstep(.15f, .6f, n2 + .5f * nlow)) * saturate(m.grime + .3f));
                vec3 cc = lerp(prim, met, deep); float lip = smoothstep(.0f, .006f, chip) * (1.f - smoothstep(.010f, .030f, chip));
                col = lerp(col, cc, inner) * (1.f - .28f * lip); metallic = .45f * deep * inner;   /* bare metal in air is dull: half diffuse, so it never mirrors a dark room as black */ rough = lerp(rough, lerp(.66f, fmaxf2(.44f, m.metalRough) + .15f * n1 + .10f * fs, deep), inner);
            }
            break;
        }
        case MK_METAL: {
            col = col * tintv;
            if (!c.cam) break;
            float n1 = fbm(p * (40.f * q), 3);
            float scr = m.scratch > 0 ? fmaxf2(scratches(pp, .07f / q, .00015f / q, 31u + (uint32_t)(c.seed * 13), .8f * m.scratch), scratches(pp, .022f / q, .00009f / q, 37u, .7f * m.scratch) * .7f) * lerp(.3f, 1.f, fineFade) : 0.f;
            float g = saturate(m.grime * (c.occ * 1.3f + fmaxf2(0.f, nlow * .8f + n1 * .4f)));
            rough = saturate(rough * (1.f + .38f * nlow + .25f * n1) + .12f * scr);
            float polish = c.edge * saturate(.55f + n1); col = lerp(col, vmin(col * 1.55f + v3(.10f), v3(.93f)), polish * .7f); rough = lerp(rough, rough * .7f, polish);
            col = col * (1.f + .35f * scr); metallic = lerp(1.f, .35f, g * .8f); col = lerp(col, col * v3(.34f, .27f, .20f), g); rough = lerp(rough, .75f, g * .7f);
            break;
        }
        case MK_DIEL: case MK_DECAL: case MK_TEXTURED: {
            if (m.kind == MK_TEXTURED && m.tex >= 0) { vec4 t = texSample(texs[m.tex], c.uv.x, 1.f - c.uv.y); col = v3(t.x * t.x, t.y * t.y, t.z * t.z); }
            col = col * tintv;
            if (m.pattern == PT_CELLS) {
                float cs = m.pat.x; vec2 u = v2(c.uv.x / cs, c.uv.y / cs); int ix = (int)floorf(u.x), iy = (int)floorf(u.y); float fx = fractf(u.x), fy = fractf(u.y);
                uint32_t id = hash3(ix, iy, 3); col = col * (.75f + .7f * u01(id));
                float ex = fminf2(fx, 1 - fx), ey = fminf2(fy, 1 - fy); bool gap = ex < .03f || ey < .03f || ex + ey < .16f;
                bool bus = fabsf(fx - .33f) < .012f || fabsf(fx - .67f) < .012f; float fing = fabsf(fractf(fy * 28.f) - .5f) < .06f ? .25f : 0.f;
                if (gap) { col = v3(.20f, .19f, .17f); coat = .3f; } else if (bus) { col = m.color2; metallic = .8f; } else col = lerp(col, m.color2 * .6f, fing);
            }
            if (m.pattern == PT_PCB) {
                vec2 u = pp * (1.f / m.pat.x); vec2 f = v2(fractf(u.x), fractf(u.y)); uint32_t h = hash3((int)floorf(u.x), (int)floorf(u.y), 9);
                float tr = 1; if (h & 1) tr = fminf2(tr, fabsf(f.x - .5f)); if (h & 2) tr = fminf2(tr, fabsf(f.y - .5f)); if ((h & 12) == 12) tr = fminf2(tr, fabsf(f.x - f.y) * .7f);
                if (tr < .10f) col = col * 1.9f; if ((h & 48) == 48 && length(f - v2(.5f, .5f)) < .24f) { col = m.color2; metallic = .9f; rough = .3f; }
            }
            if (m.pattern == PT_PERF) { vec2 u = pp * (1.f / m.pat.x); vec2 f = v2(fractf(u.x) - .5f, fractf(u.y) - .5f); if (length(f) * m.pat.x < m.pat.y) { col = v3(.008f); rough = .9f; } }
            if (!c.cam) { if (m.trans > 0) s.trans = col * m.trans; break; }
            float n1 = fbm(p * (40.f * q), 3);
            if (m.kind == MK_DECAL && m.wear > 0) {
                float n2 = gnoise(p * (13.f * q)); float hole = n1 * .8f + n2 * .55f - (1.02f - .75f * m.wear);
                float scr = scratches(pp, .05f / q, .0003f / q, 71u, m.wear);
                if (hole > 0 || (scr > .85f && m.wear > .45f)) s.opacity = 0;
                col = col * (1.f + .15f * nlow);
            }
            if (m.scratch > 0) { float scr = scratches(pp, .05f / q, .00016f / q, 41u + (uint32_t)(c.seed * 9), .7f * m.scratch) * lerp(.3f, 1.f, fineFade); col = lerp(col, col * 1.7f + v3(.035f), scr * .6f); rough = lerp(rough, .6f, scr * .5f); }
            if (m.wear > 0 && m.kind == MK_DIEL && c.edge > 0) { float e = saturate(c.edge * (.6f + n1) - .3f) * m.wear * 2.f; col = lerp(col, col * 1.5f + v3(.02f), saturate(e)); rough = lerp(rough, rough * .75f, saturate(e)); }
            float g = saturate(m.grime * (c.occ * 1.2f + fmaxf2(0.f, nlow * .8f + n1 * .3f)));
            vec3 dust = v3(.23f, .20f, .16f); float cl = lum(col);
            col = cl > .1f ? lerp(col, col * v3(.36f, .29f, .22f), g) : lerp(col, dust * .35f, g * .55f);
            rough = saturate(lerp(rough * (1.f + .30f * nlow), .8f, g * .5f));
            if (m.trans > 0) s.trans = col * m.trans;
            break;
        }
        case MK_FABRIC: {
            col = col * tintv; s.sheen = v3(m.sheen) * (col * .5f + v3(.25f));
            if (m.pattern == PT_WEAVE) {
                float u = c.uv.x / m.pat.x, v = c.uv.y / m.pat.x; float th = ((int)floorf(u) + (int)floorf(v)) & 1 ? .93f : 1.07f;
                col = col * lerp(1.f, th, fineFade);
            }
            if (c.cam) {
                float n1 = fbm(p * 24.f, 3);
                if (m.pattern == PT_QUILT) { float sc = .7071f / m.pat.x; vec2 qv = v2((c.uv.x + c.uv.y) * sc, (c.uv.x - c.uv.y) * sc); float d = fminf2(.5f - fabsf(fractf(qv.x) - .5f), .5f - fabsf(fractf(qv.y) - .5f)); col = col * (1.f - .45f * m.grime * expf(-d * 22.f)); }
                float g = saturate(m.grime * (c.occ * 1.0f + fmaxf2(0.f, nlow * .9f + n1 * .45f - .05f) + c.edge * .5f));
                col = lerp(col, col * v3(.42f, .35f, .27f), g);
            }
            break;
        }
        case MK_LEAF: {
            // Living sheet. Plants from src/assets/plants*.cpp set pat.w > 0 and carry vein coordinates in uv:
            //   uv.x = 4 * leaf id + signed position across the half blade (|x| < .1 midrib, 1 margin);  uv.y = side-vein phase (integers lie on side veins)
            //   pat.x veins take the colour `metal`; pat.y pigment `metal` spreads from the margins; pat.z 1 = palmate, 2 = stalk (uv = around, metres along), 3 = fruit (uv = around, 0..1 from the stalk);
            //   pat.w half width of a side vein. bumpScale fine cells per metre, bump blister height, scratch relief of veins and coarse blisters (does not fade with distance), wear network contrast, metalRough vein contrast, ior number of ladder veins across the half blade, grime crown occlusion; uv.y also carries 64 * shade step (0..15: darker lower leaves),
            //   dust yellowing (veins keep `metal`), sheen hairs, coat waxy gloss, streak its roughness. pattern PT_RIBS only asks shade.h for a tangent frame along uv. edge = dry margin, mask = pale base.
            float pg = 0; bool top = c.front, gen = m.pat.w > 0; float id = gen ? floorf((c.uv.x + 2.f) * .25f) : 0.f, sx = c.uv.x - 4.f * id, w = fabsf(sx), shs = gen ? floorf((c.uv.y + 8.f) * (1.f / 64.f)) : 0.f, ph = c.uv.y - 64.f * shs, r1 = u01(hash1((uint32_t)(int)id * 7919u + 13u)), r2 = u01(hash1((uint32_t)(int)id * 104729u + 7u));
            float n1 = c.cam ? fbm(p * 30.f, 3) : 0.f; vec3 warm = v3(1.f + .5f * c.tint * m.tint, 1.f + .30f * c.tint * m.tint, 1.f - .2f * c.tint * m.tint);
            if (gen && m.pat.z > 2.5f) {   // fruit skin: colour runs from `color2` at the shoulder to `color` at the tip, faint streaks and freckles under a wax coat
                float st = c.cam ? gnoise(v3(cosf(sx * TAU) * 3.4f, sinf(sx * TAU) * 3.4f, ph * 1.3f + so)) : 0.f, lo = c.cam ? gnoise(p * 55.f) : 0.f, g = smoothstep(m.pat.x - .30f, m.pat.x + .34f, ph + (.20f + m.wear) * st + .16f * lo);
                vec3 cc = lerp(m.color2, m.color, g) * warm * (1.f + .13f * st + .09f * lo + .06f * n1); if (c.cam) { Worley a = worley(p * 620.f); cc = lerp(cc, cc * 1.5f + v3(.05f, .04f, .01f), (u01(hash1(a.id)) < .30f ? .22f : 0.f) * (1.f - smoothstep(.10f, .28f, a.f1)) * saturate(1.5f - c.foot * 2600.f)); }
                if (c.cam) { cc = cc * (1.f + .06f * gnoise(p * 130.f + v3(2.f))); Worley a2 = worley(p * 52.f + v3(9.f)); if (u01(hash1(a2.id)) < .02f) cc = lerp(cc, v3(.30f, .20f, .10f), .5f * (1.f - smoothstep(.03f, .075f, a2.f1 + .02f * n1))); }
                s.alb = cc; s.trans = cc * m.trans; s.f0 = v3(.045f); rough = saturate(m.rough * (1.f + .16f * lo + .12f * n1)); s.a = fmaxf2(rough * rough, .0009f); s.coat = m.coat; s.coatA = fmaxf2(m.streak, .0045f); s.aov = vmin(s.alb, v3(1.f));
                if (c.cam && m.bump > 0) { float e = fmaxf2(.0004f, c.foot), h0 = gnoise(p * m.bumpScale), hx = gnoise((p + c.tl * e) * m.bumpScale), hy = gnoise((p + c.bl * e) * m.bumpScale); s.n = normalize(c.n - c.tw * ((hx - h0) * m.bump / e) - c.bw * ((hy - h0) * m.bump / e)); }
                return s;
            }
            if (gen) warm = warm * v3(1.f + .34f * (r1 - .5f), 1.f + .10f * (r1 - .5f), 1.f - .30f * (r1 - .5f)) * (.74f + .52f * r2) * (1.f - .038f * shs) * (1.f - .42f * m.grime * c.occ);      // value steps from leaf to leaf, lower leaves darker, crowns dark inside
            float ribk = 0; if (gen && m.pat.z > 1.5f) {   // stalk or rib: long fibres, paler where the mask says so, fleshy
                float f = c.cam ? .6f * gnoise(v3(sx * 19.f, ph * 22.f, id)) + .4f * gnoise(v3(sx * 47.f, ph * 60.f, id + 5.f)) : 0.f, br = c.cam ? gnoise(v3(sx * 5.f, ph * 9.f, id + 9.f)) : 0.f; vec3 cc = lerp(m.color, m.color2, saturate(c.mask + (.42f * f + .30f * br) * (c.mask > .02f ? 1.f : .5f))) * warm * (1.f + .45f * f + .22f * n1);
                s.alb = cc; s.trans = cc * v3(1.15f, 1.f, .8f) * m.trans; s.f0 = v3(.035f); rough = saturate(m.rough * (1.f + .5f * f + .3f * n1)); s.a = fmaxf2(rough * rough, .0009f); s.coat = coat;
                if (c.cam) s.n = normalize(c.n - c.tw * (.22f * f * saturate(1.5f - c.foot * 900.f)));
                s.aov = vmin(s.alb + s.trans * .5f, v3(1.f)); return s;
            }
            float lad = 0, ladH = 0, quat = 0, side = 0, rib = 0, net = 0, netT = 0, halo = 0, hue = 0, slope = 0, slopeU = 0; vec3 nn = c.n;
            if (gen) {
                bool palm = m.pat.z > .5f; float wob = c.cam ? .05f * gnoise(p * 70.f) + .014f * gnoise(p * 190.f) + (m.pat.y > 0 ? .10f * gnoise(p * 46.f + v3(7.f)) : 0.f) : 0.f, k = floorf(ph + .5f), q0 = ph - k + wob * (.25f + w), aq = fabsf(q0), hw = m.pat.w * (m.pat.y > 0 ? 1.05f - .88f * sqrtf(w) : 1.f - .52f * w); if (palm) hw *= .46f / (w + .12f);
                float kr = u01(hash1((uint32_t)(int)(k + 64.f * id) * 31u + (sx > 0 ? 7u : 3u))), sg = q0 < 0 ? -1.f : 1.f, on = k > .5f ? 1.f : 0.f;
                auto line = [&](float d, float hh) { float x = d / hh; return expf(-1.25f * x * x) * (1.f - smoothstep(1.6f, 2.2f, x)); };      // soft-edged
                // each side vein forks on its way out, and the forks fork again near the margin
                float w0 = .30f + .22f * kr, f1 = (.24f + .10f * kr) * smoothstep(w0, 1.02f, w), d1 = fabsf(aq - f1), g1 = smoothstep(w0, w0 + .10f, w), f2 = .10f * smoothstep(.60f, 1.05f, w), d2 = fabsf(d1 - f2), g2 = g1 * smoothstep(.60f, .72f, w), fade = 1.f - smoothstep(.62f, .985f, w);
                side = on * fade * fmaxf2(line(aq, hw) * (1.f - .35f * g1), fmaxf2(.80f * g1 * line(d1, hw * .72f), .55f * g2 * line(d2, hw * .5f)));
                float di = fabsf(ph - floorf(ph) - (.38f + .24f * kr) + wob * 1.4f); side = fmaxf2(side, .6f * (1.f - smoothstep(hw * .25f, hw * .8f, di)) * (1.f - smoothstep(.25f + .5f * kr, .45f + .5f * kr, w)));      // intersecondary veins give out half way
                halo = on * expf(-aq / (hw * 3.5f)); if (!palm) { rib = 1.f - smoothstep(.070f, .120f, w); halo = fmaxf2(halo, 1.f - smoothstep(.08f, .24f, w)); }
                // relief across the veins (tangent frame follows uv): a groove along every vein and a pillow between neighbours
                float t0 = aq / (hw * 2.1f), t1 = (aq - f1) / (hw * 1.5f), b0 = palm ? smoothstep(.06f, .30f, w) : smoothstep(.08f, .20f, w); slope = b0 * fade * (on * sg * (t0 * expf(-t0 * t0) * 1.5f + g1 * .8f * t1 * expf(-t1 * t1)) + .55f * cosf(PI * (ph - floorf(ph))) * (ph > .5f ? 1.f : 0.f) * (1.f - smoothstep(.50f, .92f, w)));
                // third and fourth order veins: an irregular mesh laid out in vein coordinates, so it hangs between the side veins and follows the leaf; tissue bulges in every cell
                { float K = m.ior, on2 = smoothstep(.05f, .24f, w) * (1.f - smoothstep(.90f, 1.f, w)), vis = c.cam ? saturate(1.7f - c.foot * m.bumpScale * 2.2f) : 0.f;
                  if (on2 > 0) {
                      vec2 vq = v2(w * K * 1.05f + .37f * id + (sx > 0 ? 40.f : 0.f), ph * (palm ? 3.3f : 2.2f)); if (c.cam) vq = vq + v2(gnoise(p * (K * 6.f)), gnoise(p * (K * 6.f) + v3(13.f))) * .45f;
                      const float de = .10f; Worley2 a = worley2(vq, 77u), b = worley2(vq + v2(de, 0.f), 77u), d = worley2(vq + v2(0.f, de), 77u); float ea = a.f2 - a.f1, h0 = smoothstep(0.f, .60f, ea), amp = .10f * on2 * (.45f + .9f * u01(hash1(a.id)));
                      lad = on2 * (1.f - smoothstep(.02f, .14f, ea)); ladH = on2 * expf(-ea * 6.f); slopeU += (sx < 0 ? -1.f : 1.f) * amp * (smoothstep(0.f, .60f, b.f2 - b.f1) - h0) / de; slope += amp * (smoothstep(0.f, .60f, d.f2 - d.f1) - h0) / de;
                      if (vis > 0) { Worley2 f = worley2(vq * 2.7f + v2(5.3f, 1.7f), 78u); quat = on2 * vis * (1.f - smoothstep(.02f, .17f, f.f2 - f.f1)); }
                  } }
                if (!palm) { float tr = w / .13f; slopeU += (sx < 0 ? -1.f : 1.f) * tr * expf(-tr * tr) * .60f; }
            }
            if (c.cam && m.wear > 0) {   // coarse blisters (always), fine network and quaternary cells (while they are larger than a pixel); closed cells bulge between the veins
                float f1 = m.bumpScale, f0 = f1 * .37f, f2 = f1 * 3.7f, k1 = saturate(1.6f - c.foot * f1 * 2.2f), k2 = saturate(1.6f - c.foot * f2 * 2.2f);
                vec3 wv = v3(gnoise(p * (f0 * 1.3f)), gnoise(p * (f0 * 1.3f) + v3(11.f)), gnoise(p * (f0 * 1.3f) + v3(29.f))) * .5f; uint32_t cid = 0; float e0 = 1, e1 = 1, e2 = 1, bl0 = m.scratch * .0016f * (150.f / f1);
                auto hf = [&](vec3 x) { Worley z = worley(x * f0 + wv); e0 = z.f2 - z.f1; cid = z.id; float h = .80f * bl0 * smoothstep(0.f, .80f, e0) * (.6f + .8f * u01(z.id)); if (k1 > 0) { Worley a = worley(x * f1 + wv * 1.6f); e1 = a.f2 - a.f1; h += .35f * m.bump * k1 * smoothstep(0.f, .70f, e1); } if (k2 > 0) { Worley b = worley(x * f2 + wv * 2.f); e2 = b.f2 - b.f1; h += m.bump * k2 * .10f * smoothstep(0.f, .5f, e2); } return h; };
                float e = fmaxf2(.00016f, c.foot * .8f), hx = hf(p + c.tl * e), hy = hf(p + c.bl * e), h0 = hf(p), g = (top ? 1.f : -.85f) / e * (1.f - .7f * rib), sl = m.scratch * (top ? .42f : -.44f);
                if (gen) slopeU += (sx < 0 ? -1.f : 1.f) * -.9f * smoothstep(.93f, 1.f, w);                                    // rolled rim
                nn = normalize(c.n - c.tw * clampf((hx - h0) * g + sl * slopeU, -.40f, .40f) - c.bw * clampf((hy - h0) * g + sl * slope, -.40f, .40f));
                net = fmaxf2(lad * .52f, quat * .26f); netT = fmaxf2(.42f * lad, .24f * quat); hue = .35f * (u01(cid) - .5f);
            }
            vec3 cc = (top ? m.color : m.color2) * warm * (1.f + .26f * n1 + .20f * hue), pale = m.color2 * 1.45f; float dry = c.edge, blot = c.cam ? gnoise(p * 21.f + v3(3.f)) : 0.f; cc = cc * v3(1.f + .22f * blot, 1.f, 1.f - .10f * blot);
            if (m.dust > 0) {            // ageing: yellow spreads from the margins, tissue next to the veins stays green longest, then ragged brown patches
                float gr = saturate(m.dust * (.85f * halo + .9f * c.mask + .75f * blot + .35f - .75f * w)); cc = lerp(cc, m.metal * warm * (1.f + .2f * n1), gr);
                if (c.cam) { float rg = gnoise(p * 48.f + v3(17.f)) + .55f * gnoise(p * 130.f) - .40f - .48f * (1.f - w); dry = fmaxf2(dry, saturate(rg * 5.f) * .9f); }
            }
            cc = lerp(cc, pale, saturate(c.mask) * .60f);
            if (m.pat.y > 0) {           // anthocyanin: strong at the margin and on the blisters, bleeding out over the blade towards a green base; veins stay lighter
                pg = saturate(((1.f - c.mask) * (.22f + 1.05f * w * w + .25f * w) + .42f * blot + .16f * n1 + .30f * hue - .20f) * 1.55f) * m.pat.y * (top ? 1.f : .80f) * (1.f - .45f * fmaxf2(side, rib)) * (1.f - .20f * net);
                cc = lerp(cc * lerp(v3(1.f), v3(.72f, .26f, .55f), pg), m.metal * (1.f + .35f * n1 + .3f * hue), pg * pg * (1.6f - .6f * pg));   // the pigment filters the green before it covers it
            }
            cc = cc * (1.f - .40f * halo * (1.f - side) * (1.f - rib)) * (1.f - .15f * ladH * (1.f - lad));      // tissue is darker along the veins, which makes them read from far away
            float big = saturate(fmaxf2(rib, side) * 1.4f), vein = fmaxf2(rib * (1.f - .3f * w), fmaxf2(side * .92f, net * m.wear * (1.f - .45f * pg))); if (pg > 0) pale = pale * lerp(v3(1.f), v3(.56f, .20f, .30f), saturate(pg * 1.25f)); vec3 vc = lerp(lerp(cc, pale, (.30f + .62f * big) * lerp(m.metalRough, fminf2(1.f, m.metalRough * 1.15f + .05f), rib) * (1.f - .42f * pg * (1.f - rib))), m.metal, m.pat.x * big); cc = lerp(cc, vc, saturate(vein * (top ? .80f : .85f) * (1.f + .5f * m.pat.x * (1.f - .3f * w))));
            if (gen && m.pat.x > 0 && rib > 0) { ribk = rib * m.pat.x; float f = c.cam ? .6f * gnoise(v3(sx * 60.f, p.x * 22.f + p.z * 22.f, id)) + .4f * gnoise(v3(sx * 140.f, p.y * 50.f, id + 5.f)) : 0.f; cc = lerp(cc, m.metal * warm * (1.f + .30f * f + .22f * n1), ribk); }     // the midrib is the same tissue as the stalk
            if (!gen) cc = lerp(cc, pale, saturate(c.mask) * .2f);
            if (gen && c.cam) { float rg = gnoise(p * 27.f + v3(5.f + 3.f * r1)) + .45f * gnoise(p * 95.f) + .20f * gnoise(p * 260.f) - .74f - .12f * r2 - .30f * (1.f - w); cc = lerp(cc, v3(.24f, .19f, .085f) * (1.f + .5f * n1), saturate(rg * 9.f) * .85f); cc = cc * (1.f + .40f * smoothstep(.965f, .995f, w)); }       // rare ragged scars; the cut edge of the sheet catches light
            float db = 0; if (dry > 0) { float q0 = dry * 1.05f + .45f * n1 + .15f * hue; cc = lerp(cc, v3(.36f, .31f, .10f), saturate((q0 - .15f) * 3.f) * .85f); db = saturate((q0 - .48f) * 5.f); cc = lerp(cc, v3(.19f, .12f, .055f) * (1.f + .5f * n1), db); }
            // transmitted light is what passed the chlorophyll twice: yellower and more saturated than the reflected colour
            float mx = fmaxf2(maxc(cc), 1e-3f); vec3 tc = cc / mx; tc = v3(powf(tc.x, 1.15f) * .84f, tc.y * powf(tc.y, .3f), powf(tc.z, 1.2f) * .75f) * sqr(1.f - .34f * pg); tc = lerp(tc, v3(.185f, .038f, .046f), saturate(pg * 1.1f));      // the pigment swallows most of what the lamp sends through: brown wine, never scarlet
            float thin = (1.f - .80f * fmaxf2(rib, side)) * (1.f - .74f * netT) * (1.f + .34f * hue) * (1.f - .8f * db) * (.50f + .50f * saturate(mx * 5.f)) * (m.pat.y > 0 ? 1.f + .9f * smoothstep(.62f, 1.f, w) : 1.f);
            s.trans = vmin(tc * (m.trans * thin * (gen ? 1.f : .7f)), v3(.62f)); s.alb = cc * (1.f - .35f * m.trans * (1.f - ribk)); s.trans = s.trans * (1.f - .6f * ribk); s.n = nn; s.f0 = v3(top ? .038f : .022f); s.sheen = v3(m.sheen) * (cc * .5f + v3(.2f)) * (top ? 1.f : 1.8f);
            rough = saturate(m.rough * (top ? 1.f : 1.55f) * (1.f + .40f * n1 + .30f * blot) + .10f * net + .3f * db); s.a = fmaxf2(rough * rough, .0009f); { float far = 1.f - saturate(1.6f - c.foot * m.bumpScale * 8.f); rough = saturate(rough + .16f * far); s.a = fmaxf2(rough * rough, .0009f);                       // relief too fine to see widens the lobe instead of smearing it
              float gl = c.cam ? saturate(.55f + 1.5f * gnoise(p * 310.f) + .5f * n1) : .6f; s.coat = top ? m.coat * (1.f - db) * gl : 0.f; s.coatA = m.streak * (1.f + .8f * saturate(.5f + n1)) + .16f * far; } s.aov = vmin(s.alb + s.trans * .5f, v3(1.f)); return s;
        }
        case MK_FOIL: {
            // crumpled film: billowed noise has sharp creases with smooth facets between them; three crumple sizes plus soft sag
            col = col * v3(1.f, 1.f + .05f * c.tint, 1.f + .16f * c.tint);
            float f = m.bumpScale * q * .42f; vec3 w0 = p * f; vec3 wv = v3(gnoise(w0 * .5f), gnoise(w0 * .5f + v3(9.f)), gnoise(w0 * .5f + v3(23.f))) * .8f; bool fine = c.cam && c.foot * f * 6.f < 1.f;
            auto hf = [&](vec3 x) { vec3 y = x + wv; float h = fabsf(gnoise(y)) * .55f + fabsf(gnoise(v3(y.y * 2.1f + 3.f, y.z * 2.1f, y.x * 2.1f))) * .30f; if (fine) h += fabsf(gnoise(v3(y.z * 5.3f, y.x * 5.3f + 7.f, y.y * 5.3f))) * .13f + fabsf(gnoise(y * 11.7f)) * .045f; return h + .35f * gnoise(x * .33f); };
            float e = fmaxf2(.012f, c.foot * f), h0 = hf(w0); vec3 gr = v3(hf(w0 + v3(e, 0, 0)) - h0, hf(w0 + v3(0, e, 0)) - h0, hf(w0 + v3(0, 0, e)) - h0) * (1.f / e); vec3 gl = gr - c.nl * dot(gr, c.nl); float gm = length(gl); if (gm > 1.6f) gl = gl * (1.6f / gm);
            s.n = normalize(c.n - (c.tw * dot(gl, c.tl) + c.bw * dot(gl, c.bl)) * .66f);
            float cr = saturate(h0 * 2.2f); rough = m.rough * (1.f + .35f * (1 - cr)); col = col * lerp(.70f, 1.f, cr) * (1.f - .45f * m.grime * c.occ);
            break;
        }
        case MK_MIRROR: {
            // Polished mirror under a very thin film of dust. The reflection stays sharp (F0 = metal colour); haze is a separate diffuse cover in uneven
            // patches (c.mask = 1 at the tile's rim; dust collects along parts of it only), and a faint tight lobe (coat) glows round the sun's image.
            col = col * (1.f + m.tint * .30f * c.tint); float cover = .045f * m.grime;
            if (c.cam) {
                float n1 = fbm(p * .8f, 3), n2 = gnoise(p * .55f + v3(31.f)), patch = smoothstep(.12f, .66f, n1), rim = c.mask * c.mask * smoothstep(.0f, .55f, n2 + .25f * n1), wipe = saturate(gnoise(v3(pp.x * .7f + pp.y * .3f, (pp.y - pp.x * .3f) * 5.f, c.seed * 1.7f)) * 1.5f - .2f);
                float pits = 0; Worley2 w = worley2(pp * 5.3f, 5u + (uint32_t)(c.seed * 3)); float h2 = hashf(w.id, 2u); if (u01(hash1(w.id)) < .22f) { float r = .004f + .050f * h2 * h2 * h2 * h2; pits = saturate((r - w.f1) * (60.f / (1.f + c.foot * 320.f))) * saturate(r / (c.foot * 5.3f + 1e-5f)); }
                float scr = scratches(pp, .9f, .0009f, 3u + (uint32_t)(c.seed * 7), m.scratch) * saturate(1.4f - c.foot * 120.f);
                cover = saturate(m.grime * (.034f + .060f * rim + .060f * patch + .060f * wipe * wipe) + .16f * c.edge + .50f * pits + .22f * scr);     // dust, wipe streaks, worn edge, pits, hairlines rough = m.rough * (1.f + .5f * patch); coat = saturate(.10f * m.grime); s.coatA = .045f;
            }
            col = lerp(col, m.color2, saturate(cover * 1.6f)); metallic = 1.f - cover;     // color2 = what the film looks like: grey dust on silver, coppery lacquer on gold
            break;
        }
        case MK_EMIT: {
            float k = .45f + .55f * saturate(dot(c.nl, c.nl)); s.emit = m.emit * (c.emit * k); break;
        }
        case MK_SCREEN: {
            vec4 t = m.tex >= 0 ? texSample(texs[m.tex], c.uv.x, 1.f - c.uv.y) : v4(0, 0, 0, 0);
            s.emit = v3(t.x * t.x, t.y * t.y, t.z * t.z) * m.emit * c.emit; col = v3(.008f); rough = .10f;
            if (c.cam) { float sm = saturate(nlow * 1.6f - .1f) * m.grime; rough = lerp(.07f, .32f, sm); col = v3(.008f + .012f * sm); }
            break;
        }
        default: break;
    }
    // bump
    if (c.cam && m.kind != MK_FOIL && (m.bump > 0 || m.pattern != PT_NONE)) {
        float e = fmaxf2(.00012f, c.foot * .7f); if (m.pattern == PT_PANELS) e = fmaxf2(.002f, c.foot * .7f);
        if (m.pattern == PT_QUILT) e = fmaxf2(.0006f, c.foot);
        vec3 t = c.tl, b = c.bl;
        float h0 = bumpHeight(m, c, p, c.uv, fineFade), hx, hy;
        if (!uvPattern(m.pattern)) { hx = bumpHeight(m, c, p + t * e, c.uv, fineFade); hy = bumpHeight(m, c, p + b * e, c.uv, fineFade); }
        else { hx = bumpHeight(m, c, p + t * e, c.uv + v2(e, 0), fineFade); hy = bumpHeight(m, c, p + b * e, c.uv + v2(0, e), fineFade); }
        float gx = clampf((hx - h0) / e, -1.2f, 1.2f), gy = clampf((hy - h0) / e, -1.2f, 1.2f);
        s.n = normalize(c.n - c.tw * gx - c.bw * gy);
    }
    rough = clampf(rough, .02f, 1.f);
    s.a = fmaxf2(rough * rough, .0009f);
    s.f0 = lerp(f0m, vmin(col, v3(.98f)), metallic); s.alb = col * (1.f - metallic); s.coat = coat; 
    if (m.kind == MK_LEAF) s.f0 = v3(.035f);
    if (m.kind == MK_FABRIC) s.f0 = v3(.02f);
    s.aov = vmin(col + s.trans * .5f, v3(1.f));
    return s;
}
