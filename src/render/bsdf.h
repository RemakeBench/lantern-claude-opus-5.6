#pragma once
#include "shared.h"

struct Surf {
    vec3 n;                 // shading normal (world)
    vec3 alb; vec3 f0; float a;       // diffuse albedo, specular F0, GGX alpha
    float coat, coatA;
    vec3 trans;             // diffuse transmission colour
    vec3 sheen;
    vec3 emit;
    float opacity;          // <1 : let the ray continue (decal chips)
    vec3 aov;               // denoiser albedo
};
HD vec3 schlick(vec3 f0, float c) { float k = 1.f - c; k = k * k * k * k * k; return f0 + (v3(1) - f0) * k; }
HD float schlick1(float f0, float c) { float k = 1.f - c; k = k * k * k * k * k; return f0 + (1.f - f0) * k; }
HD float ggxD(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.f) + 1.f; return a2 / fmaxf2(PI * d * d, 1e-12f); }
HD float ggxG1(float nv, float a) { float a2 = a * a; return 2.f * nv / (nv + sqrtf(a2 + (1.f - a2) * nv * nv)); }
HD float ggxVis(float nl, float nv, float a) { float a2 = a * a; return .5f / fmaxf2(nl * sqrtf(nv * nv * (1 - a2) + a2) + nv * sqrtf(nl * nl * (1 - a2) + a2), 1e-7f); }
HD vec3 sampleVndf(vec3 v, float a, vec2 u) {  // Heitz 2018, isotropic, local frame z=n
    vec3 vh = normalize(v3(a * v.x, a * v.y, v.z));
    float l2 = vh.x * vh.x + vh.y * vh.y;
    vec3 t1 = l2 > 0 ? v3(-vh.y, vh.x, 0) * (1.f / sqrtf(l2)) : v3(1, 0, 0), t2 = cross(vh, t1);
    float r = sqrtf(u.x), ph = TAU * u.y, p1 = r * cosf(ph), p2 = r * sinf(ph), s = .5f * (1.f + vh.z);
    p2 = (1.f - s) * sqrtf(fmaxf2(0.f, 1.f - p1 * p1)) + s * p2;
    vec3 nh = t1 * p1 + t2 * p2 + vh * sqrtf(fmaxf2(0.f, 1.f - p1 * p1 - p2 * p2));
    return normalize(v3(a * nh.x, a * nh.y, fmaxf2(1e-6f, nh.z)));
}
HD vec3 cosHemi(vec3 n, vec2 u) { float r = sqrtf(u.x), p = TAU * u.y; vec3 t, b; onb(n, t, b); return normalize(t * (r * cosf(p)) + b * (r * sinf(p)) + n * sqrtf(fmaxf2(0.f, 1.f - u.x))); }

struct Lobes { float d, s, c, t; };   // selection probabilities
HD Lobes lobes(const Surf& s, float nv) {
    float fc = s.coat * schlick1(.04f, nv), fs = lum(schlick(s.f0, nv)), fd = lum(s.alb) + lum(s.sheen) * .3f, ft = lum(s.trans);
    fd *= 1 - fs; ft *= 1 - fs;
    float sum = fc + fs + fd + ft; if (sum < 1e-6f) return {1, 0, 0, 0};
    // never starve the specular lobe on glossy things, it carries the highlights
    return {fd / sum, fs / sum, fc / sum, ft / sum};
}
HD vec3 bsdfEval(const Surf& s, vec3 wo, vec3 wi, float& pdf) {   // returns f*|cos|
    float nv = fmaxf2(dot(s.n, wo), 1e-4f), nl = dot(s.n, wi);
    Lobes L = lobes(s, nv);
    if (nl <= 0) { pdf = L.t * -nl / PI; return s.trans * ((1.f - lum(schlick(s.f0, nv))) * -nl / PI); }
    vec3 h = normalize(wo + wi); float nh = saturate(dot(s.n, h)), vh = saturate(dot(wo, h));
    vec3 F = schlick(s.f0, vh); float D = ggxD(nh, s.a);
    vec3 f = F * (D * ggxVis(nl, nv, s.a));
    float ps = D * ggxG1(nv, s.a) / (4.f * nv);
    float k = 1.f - maxc(schlick(s.f0, nv)) ;
    f += s.alb * (k / PI);
    if (s.sheen.x + s.sheen.y + s.sheen.z > 0) f += s.sheen * (powf(1.f - vh, 5.f) * .32f + .06f * powf(1.f - nl, 3.f));
    float pc = 0;
    if (s.coat > 0) {
        float Dc = ggxD(nh, s.coatA), Fc = s.coat * schlick1(.04f, vh);
        f = f * ((1 - s.coat * schlick1(.04f, nl)) * (1 - s.coat * schlick1(.04f, nv))) + v3(Fc * Dc * ggxVis(nl, nv, s.coatA));
        pc = Dc * ggxG1(nv, s.coatA) / (4.f * nv);
    }
    pdf = L.d * nl / PI + L.s * ps + L.c * pc;
    return f * nl;
}
HD bool bsdfSample(const Surf& s, vec3 wo, vec2 u, float ul, vec3& wi, vec3& w, float& pdf, bool& spec) {
    float nv = fmaxf2(dot(s.n, wo), 1e-4f);
    Lobes L = lobes(s, nv);
    spec = false;
    if (ul < L.d) wi = cosHemi(s.n, u);
    else if (ul < L.d + L.t) wi = cosHemi(-s.n, u);
    else {
        float a = ul < L.d + L.t + L.s ? s.a : s.coatA;
        vec3 t, b; onb(s.n, t, b);
        vec3 h = sampleVndf(v3(dot(wo, t), dot(wo, b), nv), a, u);
        vec3 hw = t * h.x + b * h.y + s.n * h.z;
        wi = reflect(-wo, hw);
        spec = a < .09f;
        if (dot(wi, s.n) <= 0) return false;
    }
    vec3 f = bsdfEval(s, wo, wi, pdf);
    if (!(pdf > 1e-9f)) return false;
    w = f / pdf;
    return true;
}
HD float fresnelDiel(float c, float eta) {   // eta = n_i/n_t
    float s2 = eta * eta * (1 - c * c); if (s2 >= 1) return 1;
    float ct = sqrtf(1 - s2), rs = (eta * c - ct) / (eta * c + ct), rp = (c - eta * ct) / (c + eta * ct);
    return .5f * (rs * rs + rp * rp);
}
HD float hg(float c, float g) { float d = 1 + g * g - 2 * g * c; return (1 - g * g) / (4 * PI * d * sqrtf(fmaxf2(d, 1e-6f))); }
