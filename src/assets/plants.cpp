// Plants: shared sheet generator, materials, leafy greens (lettuce, red lettuce, chard) and the plantMesh entry point.
// Other species: plants_herbs.cpp (basil, herbs), plants_fruit.cpp (strawberry, pepper, tomato), plants_vine.cpp.
#include "plants_kit.h"
namespace plants {

// ------------------------------------------------------------------------------------------------ outlines
static std::vector<vec2> evenly(const std::vector<vec2>& a, int n) {
    std::vector<float> s(a.size(), 0); for (size_t i = 1; i < a.size(); i++) s[i] = s[i - 1] + length(a[i] - a[i - 1]);
    std::vector<vec2> r; size_t k = 1;
    for (int i = 0; i < n; i++) { float t = s.back() * i / (n - 1); while (k + 1 < a.size() && s[k] < t) k++; float d = s[k] - s[k - 1]; r.push_back(lerp(a[k - 1], a[k], d > 0 ? saturate((t - s[k - 1]) / d) : 0)); }
    return r;
}
Outline outline(const std::vector<vec2>& c) {
    Path ctrl; for (auto p : c) ctrl.push_back({p.x, p.y, 0});
    vec2 g = c[c.size() - 2]; ctrl.push_back({-g.x, g.y, 0});                     // mirrored ghost: smooth tip
    Path s = spline(ctrl, 14); std::vector<vec2> q; for (auto p : s) { if (p.x <= 0 && q.size() > 4) break; q.push_back({fmaxf2(p.x, 0), p.y}); }
    q.push_back(c.back()); Outline o; o.q = evenly(q, 161); return o;
}
Outline outlinePolar(const std::function<float(float)>& R, float phiMax) {
    Outline o; o.polar = true; for (int i = 0; i <= 240; i++) { float ph = phiMax * (1 - i / 240.f), r = R(ph); o.q.push_back({r * sinf(ph * DEG), r * cosf(ph * DEG)}); } return o;
}

Outline outlineLobes(const std::vector<vec3>& c, float phiMax, const std::function<float(float)>& web) {
    return outlinePolar([&](float ph) { float r = web(ph); for (auto& q : c) for (int s = -1; s <= 1; s += 2) { float d = (ph - s * q.y) * DEG, sn = q.x * sinf(d); if (cosf(d) > 0 && fabsf(sn) < q.z) r = fmaxf2(r, q.x * cosf(d) + sqrtf(q.z * q.z - sn * sn)); } return r; }, phiMax);
}

// ------------------------------------------------------------------------------------------------ frames
Xf Frames::at(float t) const {
    float x = (t - t0) / (t1 - t0) * (f.size() - 1); int i = (int)clampf(floorf(x), 0, (float)f.size() - 2); float k = x - i;
    const Xf &a = f[i], &b = f[i + 1]; float kr = saturate(k); Xf r = a;
    r = xf_cols(lerp(a.col(0), b.col(0), kr), lerp(a.col(1), b.col(1), kr), lerp(a.col(2), b.col(2), kr), v3(0));
    vec3 p = k < 0 ? a.pos() + (b.pos() - a.pos()) * k : (k > 1 ? b.pos() + (b.pos() - a.pos()) * (k - 1) : lerp(a.pos(), b.pos(), k));
    return xf_cols(r.col(0), r.col(1), r.col(2), p);
}
Frames leafFrames(const Leaf& l) {
    Frames F; float T0 = -l.pet / l.L; const int N = 56; F.t0 = T0; F.t1 = 1.06f; Xf R{}; vec3 p = v3(0); float dt = (F.t1 - F.t0) / N;
    for (int i = 0; i <= N; i++) {
        F.f.push_back(T(p) * R); float t = F.t0 + dt * (i + .5f), da, ds = 0, dw = 0;
        if (t < 0) da = l.petBend * dt / -T0; else { da = (l.b1 + 2 * l.b2 * t * (1 - .60f * smoothstep(.62f, 1.f, t))) * dt; ds = l.sway * dt; dw = l.twist * dt; }
        R = R * Rx(da) * Rz(ds) * Ry(dw); p += R.col(1) * (dt * l.L);
    }
    return F;
}

// ------------------------------------------------------------------------------------------------ the sheet
std::vector<Leaf>* g_capture = nullptr;
Frames leaf(const Pen& g, const Leaf& l0) {
    if (g_capture) g_capture->push_back(l0);
    Leaf ld = l0; if (ld.detail > 1) { ld.fill = ld.fill * ld.detail + ld.detail - 1; ld.nw *= ld.detail; ld.band *= ld.detail; ld.ribN += 6; } const Leaf& l = ld;
    Frames F = leafFrames(l); const Outline& O = *l.o; const float L = l.L, sd = (l.seed % 997) * 1.37f, uid = 4.f * (l.seed % 251), sh64 = 64.f * floorf(saturate(l.shade) * 15.f + .5f); const int nw = l.nw;
    struct Row { float p, off, vein; bool main = true; }; std::vector<Row> rows; std::vector<float> vp = O.veins;
    if (vp.empty()) for (int k = 0; k < l.nv; k++) vp.push_back(lerp(l.v0, l.v1, (k + .5f) / l.nv));
    int NV = (int)vp.size(); if (!O.polar && O.veins.empty()) for (int k = 0; k < NV; k++) vp[k] += (l.tooth > 0 ? 1.f : .72f) * (hashf(k * 7u + 3u, l.seed) - .5f) * .42f * (l.v1 - l.v0) / l.nv;     // no two teeth alike
    // rows between veins are spaced by outline length plus turning, so rounded lobes and tips get the vertices
    std::vector<float> cum(O.q.size(), 0); { float pa = 0; for (size_t i = 1; i < O.q.size(); i++) { vec2 d = O.q[i] - O.q[i - 1]; float a = atan2f(d.y, d.x), t = i > 1 ? fabsf(a - pa) : 0; if (t > PI) t = TAU - t; pa = a; cum[i] = cum[i - 1] + length(d) + .16f * fminf2(t, 1.f) + 1e-6f; } }
    auto between = [&](float a, float b, float t) { if (l.tooth > 0 && !O.polar) return lerp(a, b, t); float n = (float)cum.size() - 1; auto C = [&](float p) { float f = saturate(p) * n; int i = std::min((int)f, (int)n - 1); return lerp(cum[i], cum[i + 1], f - i); }; float g = lerp(C(a), C(b), t); size_t i = std::upper_bound(cum.begin(), cum.end(), g) - cum.begin(); i = std::clamp(i, (size_t)1, cum.size() - 1); float p = (i - 1 + (g - cum[i - 1]) / (cum[i] - cum[i - 1])) / n; return clampf(p, lerp(a, b, t * .3f), lerp(b, a, (1 - t) * .3f)); };
    auto fillRows = [&](float a, float b, int n) { for (int i = 1; i <= n; i++) rows.push_back({between(a, b, (float)i / (n + 1)), 0, 0}); };
    rows.push_back({0, 0, 0}); float prev = 0;
    for (int k = 0; k < NV; k++) { fillRows(prev, vp[k] - (k < (int)O.vs.size() && O.vs[k] <= 0 ? 0 : l.vw), k ? l.fill : std::max(1, l.fill / 2)); float vs = k < (int)O.vs.size() ? O.vs[k] : 1.f; if (vs > 0) rows.push_back({vp[k], -l.vw, 0}); rows.push_back({vp[k], 0, vs}); if (vs > 0) rows.push_back({vp[k], l.vw, 0}); prev = vp[k] + (vs > 0 ? l.vw : 0); }
    if (prev < .995f) { fillRows(prev, 1, std::max(1, l.fill * 2 / 3)); if (O.polar) rows.push_back({1, -l.vw, 0}); }
    rows.push_back({1, 0, O.polar ? 1.f : 0.f});
    if (l.fine > 0) { std::vector<Row> q; for (size_t i = 0; i < rows.size(); i++) { if (i) { float a = rows[i - 1].p + rows[i - 1].off, b = rows[i].p + rows[i].off; if (b - a > l.vw * 1.2f) for (int k = 1; k <= l.fine; k++) q.push_back({between(a, b, (float)k / (l.fine + 1)), 0, 0, false}); } q.push_back(rows[i]); } rows = q; }
    std::vector<float> Tw(nw + 1, 0); for (int i = 1; i <= nw; i++) { float s = fmaxf2(0.f, 1.f - (i - 1.f) / (nw - 1)); Tw[i] = i == nw ? 1.f : 1 - powf(s, l.rA > .02f ? 1.45f : 1.15f); }
    auto ribA = [&](float y) { return l.rib ? lerp(l.r0 * sqrtf(l.flat), l.r1 * 1.5f, powf(saturate(y), .75f)) * (1 - .93f * smoothstep(.62f, .98f, y)) : L * .010f; };                       // half width of the midrib along the leaf
    // phase of the side veins: k at the k-th strong vein, so the shader can draw smooth tapering veins between mesh rows
    std::vector<vec2> ph{{0, 0}}; { int k = 0; for (int i = 0; i < NV; i++) if (i >= (int)O.vs.size() || O.vs[i] > 0) ph.push_back({vp[i], (float)++k}); ph.push_back({1.0001f, k + (O.polar ? 1.f : .49f)}); }
    auto phaseOf = [&](float p) { size_t i = 1; while (i + 1 < ph.size() && p > ph[i].x) i++; float d = ph[i].x - ph[i - 1].x; return lerp(ph[i - 1].y, ph[i].y, d > 1e-5f ? saturate((p - ph[i - 1].x) / d) : 1.f); };
    std::vector<float> S(65); { float m = 0; for (int i = 0; i <= 64; i++) { vec2 q = O.at(i / 64.f); m = fmaxf2(m, O.polar ? 0.f : q.y * (1 - l.gap) - l.lift * q.x * l.W); S[i] = m; } }
    auto ribS = [&](float p) { float f = saturate(p) * 64; int i = std::min(63, (int)f); return lerp(S[i], S[i + 1], f - i); };
    auto lobeP = [&](float s) { return l.rN * 1.05f * (s + .16f * gnoise(v2(s * 2.7f, sd), 21) + .05f * gnoise(v2(s * 7.3f, sd), 22)); };           // running lobe count along the margin: the pitch wanders
    auto phase = [&](float p, float& fr) { fr = .5f; float best = 9; for (int k = 0; k < NV; k++) { float d = p - vp[k], sp = d >= 0 ? (k + 1 < NV ? vp[k + 1] - vp[k] : 1.f - vp[k] + .02f) : (k ? vp[k] - vp[k - 1] : vp[0] + .02f); if (fabsf(d) < best) { best = fabsf(d); fr = d / sp; } } };
    const int nc = 2 * nw + 1, nr = (int)rows.size(); std::vector<vec3> P(nc * nr), N(P.size(), v3(0)); std::vector<vec2> A(P.size()), Uv(P.size()); std::vector<char> in(P.size(), 0);
    auto id = [&](int i, int j) { return j * nc + i; };
    for (int j = 0; j < nr; j++) {
        const Row& r = rows[j];
        for (int i = 0; i < nc; i++) {
            int side = i < nw ? -1 : 1, ia = abs(i - nw); float w = O.polar ? (ia ? l.ribw + (1 - l.ribw) * Tw[ia] : 0.f) : Tw[ia], p = saturate(r.p + r.off * (1 - .84f * w)), fr;
            if (l.rA > .03f && !l.frill) { float q = side * (1 - p), e = TAU * (l.rN * q + .62f * gnoise(v2(q * 2.3f, sd), 1)) + sd; p = saturate(p - side * .30f * sinf(2 * e) / (TAU * l.rN) * w * w * smoothstep(0, .05f, 1 - p) * smoothstep(0, .05f, p)); }      // crests of the ruffle get the most rows
            float asym = 1 + .085f * side * sinf(sd); vec2 M = O.at(p); M.x *= l.W * asym; float s = ribS(p) + (O.polar ? 0 : (.012f + .022f * fabsf(sinf(sd * 2.3f))) * side * sinf(p * PI) * (sinf(sd * 5.1f) < 0 ? -1.f : 1.f));      /* side veins leave the midrib alternately */ float irr = l.irr * gnoise(v2(side * (1 - p) * 3.7f, sd), 11) * smoothstep(0, .2f, p); M = M * (1 + irr); if (l.lobe > 0) { float s0 = side * (1 - p), a0 = .7f + .7f * gnoise(v2(s0 * 3.1f, sd), 23); M = M * (1 + smoothstep(.02f, .22f, p) * (l.lobe * a0 * (powf(sqr(sinf(PI * lobeP(s0))) + .06f, .36f) - .60f) + .22f * l.lobe * sinf(TAU * (1.9f * lobeP(s0) + .3f)))); }
            float w1 = O.polar ? 0 : (ia ? clampf(ribA(s) / (1.2f * M.x * L + 1e-6f), .0012f, .80f) : 0); if (!O.polar && ia) { w = w1 + (1 - w1) * Tw[ia]; } phase(p, fr); Uv[id(i, j)] = {uid + side * (O.polar ? w : ia == 0 ? 0.f : .1f + .9f * Tw[ia]), phaseOf(p) + sh64};
            vec2 B = {0, s}, D = normalize(M - B + v2(1e-5f, 0));
            if (l.tooth > 0) { float h = (1 - 2 * fabsf(fr)); h = h > 0 ? powf(h, .85f) : 0; h = lerp(h, sqrtf(fmaxf2(0.f, 1 - 4 * fr * fr)), l.round); float k = l.tooth * h * (.45f + 1.05f * hashf((uint32_t)(p * NV * 1.2f) * 2u + (side > 0), l.seed)) * smoothstep(0, .16f, p) ; k *= (O.polar ? 1.f : 1.f - .5f * smoothstep(.9f, 1, p)); M = M + D * k * .8f + v2(0, k * l.toothFwd * (O.polar ? 0 : 1)); }
            if (l.tooth > 0 && j == nr - 1) M.y += l.tooth * (O.polar ? .55f : 1.15f) * (1 - .9f * l.round);                                             // terminal tooth
            if (l.dent > 0 && (j & 1) && j + 1 < nr) M = M + D * (l.dent * smoothstep(0, .1f, p));
            vec2 Q = lerp(B, M, .5f) + v2(M.x * .10f, -l.arc * M.x), q = B * ((1 - w) * (1 - w)) + Q * (2 * w * (1 - w)) + M * (w * w);
            float dryH = 0;
            for (size_t h = 0; h < l.holes.size(); h++) {                              // chewed holes: pull the inside vertices onto the rim
                vec2 c = {l.holes[h].x, l.holes[h].y}, d = v2(q.x * side, q.y) - c; float a = atan2f(d.y, d.x), R = l.holes[h].z * (1 + .22f * sinf(3 * a + sd + h) + .12f * sinf(5 * a + 2 * sd)), dl = length(d);
                if (dl < R) { in[id(i, j)] = 1; vec2 n = dl > 1e-5f ? d * (R / dl) : v2(R, 0); q = c + n; q.x *= side; dl = R; } dryH = fmaxf2(dryH, 1 - smoothstep(R, R + .020f, dl));
            }
            float x = q.x * L, y = q.y, sg = side * (1 - p), nx = side * q.x; const float tipF = O.polar ? 1.f : smoothstep(0, .16f, 1 - p);       // rim roll and ruffles die out at the tip, or they close it into a dark little cup
            // ruffles: growth in excess at the margin, frequency rises and wavelength shrinks towards the edge
            float base = smoothstep(.03f, .30f, p), z = 0, root = O.polar ? smoothstep(0, .22f, w) : smoothstep(0, .16f, fabsf(y) + fabsf(nx) * .5f), dT = 0, dO = 0;
            if (l.frill) {      // growth in excess at the margin: broad lazy folds inside, tighter ones further out, a fine curl on the rim; pitch and height wander
                auto N1 = [&](float f, float sd2) { return 1.25f * gnoise(v3(sg * f, sd + sd2, .5f)) + .55f * gnoise(v3(sg * f * 1.73f + 9.f, sd2 - sd, 1.5f)); };
                float a = l.rA * L * base * lerp(.16f, 1.f, tipF) * (.80f + .55f * gnoise(v3(sg * 2.1f, sd, 7.3f))), w1 = powf(w, l.rP), w2 = powf(w, l.rP * 2.6f), w3 = powf(w, l.rP * 6.f), f = l.rN * 1.15f;
                if (l.lobe > 0) { float lp = lobeP(sg); z += a * (.90f * w1 * sinf(PI * lp) * (.75f + .6f * gnoise(v2(sg * 4.3f, sd), 24)) + .75f * powf(w, l.rP * .7f) * N1(f * .45f, 0) + .27f * w2 * sinf(PI * (2.6f * lp + .4f)) * (.6f + .8f * gnoise(v2(sg * 6.f, sd), 25) + .3f) + .05f * w3 * sinf(PI * (4.6f * lp + 1.2f * gnoise(v2(sg * 5.f, sd), 26)))); dT += side * fminf2(a, 1.25f * L / l.rN / (4 * PI)) * .30f * w2 * sinf(TAU * lp); }
                else { z += a * (1.35f * w1 * N1(f, 0) + 1.05f * w2 * N1(f * 2.3f, 3) + .30f * w3 * N1(f * 5.1f, 6)); } if (l.lobe <= 0) dO += a * (.55f * w2 * N1(f * 2.1f, 11) + .38f * w3 * N1(f * 4.7f, 14)); if (l.lobe <= 0) dT += side * a * (.45f * w2 * N1(f * 2.2f, 17));
            } else if (l.rA > 0) {
                float a = l.rA * L * base * lerp(.16f, 1.f, tipF) * clampf(.74f + 1.05f * gnoise(v2(sg * 2.6f, sd), 4) + .45f * gnoise(v2(sg * 7.f, sd), 5), .22f, 1.0f); float w1 = powf(w, l.rP), w2 = powf(w, l.rP * 2.2f), w3 = powf(w, l.rP * 4.5f);
                float ph = TAU * (l.rN * sg + .62f * gnoise(v2(sg * 2.3f, sd), 1)) + sd, ph2 = TAU * (l.rN * 2.13f * sg + .6f * gnoise(v2(sg * 5, sd), 2)) + sd * 2, ph3 = TAU * (l.rN * 3.7f * sg + .5f * gnoise(v2(sg * 9, sd), 3)) + sd * 3;
                z += a * (w1 * sinf(ph) + l.r2 * w2 * sinf(ph2) + (l.rN > 5 ? 0.f : l.r3 * .6f) * w3 * sinf(ph3)); { float cap = 1.08f * 1.25f * L / l.rN / (4 * PI), t1 = fminf2(a * l.rT, cap); dT += side * t1 * (w1 * sinf(2 * ph) + .25f * l.r2 * w2 * cosf(ph2)); }   // folds may just touch, not tile over each other
            }
            if (l.lace > 0) { float q = TAU * (l.laceN * sg + 2.3f * gnoise(v2(sg * 4.3f, sd), 31) + .8f * gnoise(v2(sg * 11.f, sd), 33)), am = l.lace * L * base * lerp(.35f, 1.f, tipF) * clampf(.80f + 1.7f * gnoise(v2(sg * 5.3f, sd), 32), .12f, 1.9f), e = powf(w, l.laceP); z += am * (e * sinf(q) + 1.15f * powf(w, l.laceP * .55f) * sinf(q * .37f + sd) + .42f * powf(w, l.laceP * 1.8f) * sinf(q * 2.3f + 2 * sd)) * .80f; dO += am * .28f * e * cosf(q * .5f + sd); }      // lollo edge: far more margin than blade, so it gathers
            float mid = sinf(PI * fminf2(1, .06f + w * .97f)) * (O.polar ? 1.f : smoothstep(w1, w1 + .22f, w));
            if (l.puff > 0) { float c = fmaxf2(0.f, 1 - sqr(2 * fabsf(fabsf(fr) - .5f))); c = sinf(PI * fabsf(fr) * .999f); z += l.puff * L * powf(fmaxf2(c, 0), 1.25f) * powf(fmaxf2(mid, 0), 1.1f) * (.15f + 1.35f * u01(hash2((uint32_t)(p * NV), l.seed + side))) * smoothstep(0, .20f, 1 - p); }
            if (l.bump > 0) { const vec2 bq = v2(nx, y) * l.bumpN; Worley2 wo = worley2(bq * (1 + .16f * gnoise(v2(nx * 3.1f + sd, y * 3.1f), 41)) + v2(gnoise(bq * .7f + v2(sd, 3), 42), gnoise(bq * .7f + v2(7, sd), 43)) * .55f + v2(sd, 0), 3u, 1.f); const float fl = O.polar ? w : fabsf(nx) * 2.2f; z += l.bump * L * (.8f - 1.25f * wo.f1 * wo.f1 - .25f * wo.f1) * (.30f + 1.25f * u01(hash1(wo.id))) * smoothstep(w1 + .02f, w1 + .42f, fmaxf2(w * .8f, fl)) * (1 - .4f * w); }
            if (l.und > 0) z += root * l.und * L * (gnoise(v3(nx * l.undN, y * l.undN, sd)) + .4f * gnoise(v3(nx * l.undN * 2.6f, y * l.undN * 2.6f, sd + 9)));
            float vm = r.vein * (1 - .5f * w) * (1 - smoothstep(.82f, 1, w)); z -= l.groove * L * (vm * smoothstep(-.01f, .16f, w) + (i == nw ? 1.4f * (1 - .7f * y) * smoothstep(.06f, .22f, y) : 0));
            z -= tipF * .0045f * L * smoothstep(.90f, 1.f, w) * smoothstep(.90f, 1.f, w);                                        // the rim rolls under a little: a visible edge
            if (l.roll != 0) z += tipF * l.roll * L * w * w * w * w;
            vec2 tg = O.at(fminf2(p + .01f, 1)) - O.at(fmaxf2(p - .01f, 0)); tg = normalize(tg); x += dT * tg.x + dO * D.x; float yy = y + (dT * tg.y + dO * D.y) / L;
            if (O.polar || p < .999f) x = fmaxf2(x, 0.f); else x = fmaxf2(0.f, x) * 0;
            // cross-section: keel V plus an arc of constant curvature, z measured along its normal
            float ar = lerp(l.arch0, l.arch1, saturate(yy)) * (1 - .55f * smoothstep(.80f, 1.f, yy)) * DEG / (.5f * L), th = ar * x, X, Z; if (fabsf(ar) > 1e-3f) { X = sinf(th) / ar; Z = (1 - cosf(th)) / ar; } else { X = x; Z = 0; }
            float ke = l.keel * DEG * (1 - .6f * saturate(yy)), ck = cosf(ke), sk = sinf(ke); vec2 e = {X * ck - Z * sk - z * sinf(th + ke), X * sk + Z * ck + z * cosf(th + ke)};
            Xf f = F.at(yy); P[id(i, j)] = f.pos() + f.col(0) * (e.x * side) + f.col(2) * e.y;
            float pl = l.pale * (1 - smoothstep(l.paleT * .25f, l.paleT * 1.3f, y + .16f * gnoise(v3(nx * 5, y * 5, sd)) + .10f * w)); 
            float dr = l.dry * smoothstep(.72f, 1, w + .22f * gnoise(v2(sg * 6, sd), 7)) * saturate(.55f + 1.3f * gnoise(v2(sg * 3.4f, sd), 8));
            A[id(i, j)] = {saturate(fmaxf2(dr, dryH * .55f)), saturate(pl)};
        }
    }
    for (int i = 0; i < nw; i++) { int a = id(i, nr - 1), b = id(nc - 1 - i, nr - 1); P[a] = P[b] = (P[a] + P[b]) * .5f; }      // the two halves share their last row: no slit at the tip
    auto isIn = [&](int a, int b, int c, int d) { return in[a] && in[b] && in[c] && in[d]; };
    for (int j = 0; j + 1 < nr; j++) for (int i = 0; i + 1 < nc; i++) {
        int a = id(i, j), b = id(i + 1, j), c = id(i + 1, j + 1), d = id(i, j + 1); if (isIn(a, b, c, d)) continue;
        vec3 n1 = cross(P[c] - P[a], P[d] - P[b]); N[a] += n1; N[b] += n1; N[c] += n1; N[d] += n1;
    }
    for (int i = 0; i < nw; i++) { int a = id(i, nr - 1), b = id(nc - 1 - i, nr - 1); vec3 s = N[a] + N[b]; N[a] = N[b] = s; }
    if (O.polar) { vec3 s = v3(0); for (int j = 0; j < nr; j++) s += N[id(nw, j)]; for (int j = 0; j < nr; j++) N[id(nw, j)] = s; }
    Pen q = g.mt(l.mat); uint32_t base = (uint32_t)g.m->P.size();
    for (int j = 0; j < nr; j++) for (int i = 0; i < nc; i++) q.v(P[id(i, j)], length2(N[id(i, j)]) > 1e-24f ? normalize(N[id(i, j)]) : v3(0, 0, 1), Uv[id(i, j)], A[id(i, j)]);
    auto tri = [&](int a, int b, int c) { if (in[a] && in[b] && in[c]) return; if (length2(cross(P[b] - P[a], P[c] - P[a])) > 1e-22f) q.t(base + a, base + b, base + c); };
    auto quad = [&](int a, int b, int c, int d) { if (isIn(a, b, c, d)) return; if (length2(P[a] - P[c]) <= length2(P[b] - P[d])) { tri(a, b, c); tri(a, c, d); } else { tri(a, b, d); tri(b, c, d); } };
    std::vector<int> mr; for (int j = 0; j < nr; j++) if (rows[j].main) mr.push_back(j);
    for (size_t k = 0; k + 1 < mr.size(); k++) for (int i = 0; i + 1 < nc; i++) {
        int j0 = mr[k], j1 = mr[k + 1], ci = i < nw ? nw - 1 - i : i - nw, inner = nw - l.band;
        if (j1 == j0 + 1 || ci < inner - 1) { quad(id(i, j0), id(i + 1, j0), id(i + 1, j1), id(i, j1)); continue; }
        if (ci >= inner) { for (int j = j0; j < j1; j++) quad(id(i, j), id(i + 1, j), id(i + 1, j + 1), id(i, j + 1)); continue; }
        int jm = (j0 + j1) / 2; bool R = i >= nw; int a = id(R ? i : i + 1, j0), b = id(R ? i : i + 1, j1), o = R ? i + 1 : i;      // stitch coarse inside to fine outside
        for (int j = j0; j < j1; j++) { int e = j < jm ? a : b; if (R) tri(e, id(o, j), id(o, j + 1)); else tri(e, id(o, j + 1), id(o, j)); }
        if (R) tri(a, id(o, jm), b); else tri(a, b, id(o, jm));
    }
    if (l.rib) {
        Pen s = g.mt(l.ribMat); int nk = std::max(3, l.ribN / 2);
        // A ridge that hangs from the sheet's own deformed vertices: it follows every curl and ruffle and cannot come loose from the blade
        auto ridge = [&](const std::vector<int>& c, const std::vector<int>& e0, const std::vector<int>& e1, const std::vector<vec3>& abt) {     // centre and edge vertices; x half width (when there are no edge vertices), y depth, z distance 0..1
            uint32_t b0 = (uint32_t)g.m->P.size(); int n = (int)c.size(); if (n < 2) return;
            for (int k = 0; k < n; k++) {
                vec3 C = P[c[k]], nn = normalize(N[c[k]]), tg = normalize(P[c[std::min(k + 1, n - 1)]] - P[c[std::max(k - 1, 0)]]), sd2 = normalize(cross(tg, nn)), E1 = e1.empty() ? C + sd2 * abt[k].x : P[e1[k]], E0 = e0.empty() ? C - sd2 * abt[k].x : P[e0[k]]; float a = length(E1 - E0) * .5f + 1e-6f, b = abt[k].y; vec3 sx = normalize(E1 - E0);
                for (int i = 0; i <= nk; i++) { float th = PI * i / nk, la = cosf(th), sn = sinf(th); vec3 q0 = la >= 0 ? lerp(C, E1, la) : lerp(C, E0, -la); s.v(q0 - nn * (b * powf(fmaxf2(sn, 0.f), .85f) + .00003f), sx * (la * b + 1e-6f) - nn * (sn * a + 1e-6f), {uid + .5f * i / nk, abt[k].z * L + sh64}, {0, l.ribBlend ? saturate(fmaxf2(powf(fabsf(la), 4.f) * .9f, smoothstep(.10f, .85f, abt[k].z))) : .12f}); }
            }
            vec3 c0 = P[c[0]], t0 = P[c[1]] - c0; for (int k = 0; k + 1 < n; k++) for (int i = 0; i < nk; i++) { uint32_t a = b0 + k * (nk + 1) + i; s.q(a, a + 1, a + nk + 2, a + nk + 1); } (void)t0;
        };
        std::vector<int> c, e0, e1; std::vector<vec3> ab; const float asp = 1.f / l.flat;
        if (!O.polar) {      // stalk and midrib are ONE loft: rings follow the petiole, then hang from the blade's own vertices and thin out to nothing before the tip
            const int n = std::max(5, l.ribN); std::vector<std::vector<vec3>> G; std::vector<vec2> tm; std::vector<int> js; const float gapY = l.detail > 1 ? .016f : L > .10f ? .022f : L > .035f ? .070f : .15f; { float last = -1; for (int j : mr) { float y = ribS(rows[j].p + rows[j].off); if (y - last < gapY || y > .975f) continue; last = y; js.push_back(j); } }
            const float aj = js.empty() ? l.r0 : length(P[id(nw + 1, js[0])] - P[id(nw - 1, js[0])]) * .5f, Dj = ribA(0) * asp * 1.95f; const int np = l.pet > 0 ? (L > .10f ? 10 : L > .035f ? 6 : 3) : 0;
            auto ring = [&](vec3 C, vec3 E0, vec3 E1, vec3 up, float D, float h, float t, float mask) { std::vector<vec3> r; for (int i = 0; i < n; i++) { float th = TAU * i / n, la = cosf(th), sn = sinf(th); vec3 q = la >= 0 ? lerp(C, E1, la) : lerp(C, E0, -la); r.push_back(q + up * (sn < 0 ? -D * powf(-sn, .85f) : h * sn) - up * .00012f); } G.push_back(r); tm.push_back({t, mask}); };
            for (int k = 0; k < np; k++) { float t = F.t0 * (1 - (float)k / np), u = t / F.t0, far = smoothstep(0, .34f, u); Xf f = F.at(t); float r = lerp(l.r0, l.rp, powf(u, 1.5f)), a = lerp(aj, r * sqrtf(l.flat), far), bb = r / sqrtf(l.flat), D = lerp(Dj, 1.95f * bb, far), h = bb * far * (l.chan > 0 ? -.42f * l.chan : .30f); vec3 C = f.pos(); ring(C, C - f.col(0) * a, C + f.col(0) * a, f.col(2), D, h, t, .85f * smoothstep(.45f, 1.f, u)); }
            for (int j : js) { float y = ribS(rows[j].p + rows[j].off), D = ribA(y) * asp * lerp(1.95f, 1.15f, smoothstep(0, .30f, y)) * (1 - .9f * smoothstep(.45f, .97f, y)); vec3 nn = normalize(N[id(nw, j)]); vec3 dn = nn * (-(.16f * D + .80f * gapY * gapY * L) * smoothstep(0, .06f, y));      // deep enough that the straight pieces between rings stay under a bending blade
                 ring(P[id(nw, j)] + dn, P[id(nw - 1, j)] + dn, P[id(nw + 1, j)] + dn, nn, D, -.30f * D * smoothstep(0, .06f, y), y, -1.f); }
            int K = (int)G.size(); if (K > 1) {
                uint32_t b0 = (uint32_t)g.m->P.size(); for (int k = 0; k < K; k++) for (int i = 0; i <= n; i++) {
                    int i1 = (i + 1) % n, i0 = (i + n - 1) % n, ii = i % n; vec3 du = G[k][i1] - G[k][i0], dv = G[std::min(k + 1, K - 1)][ii] - G[std::max(k - 1, 0)][ii]; float la = cosf(TAU * i / n), y = tm[k].x, mk = tm[k].y >= 0 ? tm[k].y : l.ribBlend ? saturate(fmaxf2(powf(fabsf(la), 4.f) * .9f * smoothstep(0, .16f, y), smoothstep(.10f, .85f, y))) : 0.f;
                    s.v(G[k][ii], cross(dv, du), {uid + (float)i / n, y * L + sh64}, {0, mk}); }
                for (int k = 0; k + 1 < K; k++) for (int i = 0; i < n; i++) { uint32_t a = b0 + k * (n + 1) + i; s.q(a, a + n + 1, a + n + 2, a + 1); }
                if (np) { vec3 c = v3(0); for (auto& q : G[0]) c += q / (float)n; vec3 t0 = normalize(G[1][0] - G[0][0]); uint32_t e = (uint32_t)g.m->P.size(); s.v(c, -t0, {uid, F.t0 * L + sh64}, {0, .85f}); for (int i = 0; i <= n; i++) s.v(G[0][i % n], -t0, {uid + (float)i / n, F.t0 * L + sh64}, {0, .85f}); for (int i = 0; i < n; i++) s.t(e, e + 1 + i, e + 2 + i); }      // closed cut end
            }
        }
        else for (int j = 0; j < nr; j++) if (j == nr - 1 || (rows[j].vein > .5f && l.nw > 4)) for (int sg = j == nr - 1 ? 1 : -1; sg <= 1; sg += 2) { c.clear(); ab.clear(); for (int i = 0; i <= nw; i++) { float w = i ? l.ribw + (1 - l.ribw) * Tw[i] : 0; if (w > .90f || (i == 1 && nw > 3)) continue; float r = lerp(l.r0, l.r1, powf(w, .6f)) * (j == nr - 1 ? 1.f : .72f); c.push_back(id(nw + sg * i, j)); ab.push_back({r, r * 1.1f * (1 - smoothstep(.45f, .90f, w)), w}); } ridge(c, {}, {}, ab); }
        if (l.pet > 0 && O.polar) {                                                     // petiole of palmate leaves: tapering channelled stalk that dives under the blade and merges with the ridge
            int n = l.ribN, np = L > .10f ? 10 : L > .035f ? 6 : 3, ns = np + 2; uint32_t b0 = (uint32_t)g.m->P.size();
            for (int k = 0; k <= ns; k++) {
                float t = k <= np ? F.t0 * (1 - (float)k / np) : (k - np) * .045f; Xf f = F.at(t); float r = t <= 0 ? lerp(l.r0, l.rp, powf(t / F.t0, 1.5f)) : l.r0 * (k == ns ? .12f : .62f), a = r * sqrtf(l.flat), b = r / sqrtf(l.flat), off = b * smoothstep(F.t0 * .45f, 0, t) * (t > .001f ? 2.4f : 1.75f), ch = l.chan * (1 - smoothstep(F.t0 * .30f, F.t0 * .02f, t));
                for (int i = 0; i <= n; i++) { float th = TAU * i / n, cc = cosf(th), sn = sinf(th), z = b * sn - (sn > 0 ? ch * b * 1.5f * sn * sn : 0); vec3 nn = f.col(0) * (cc * b) + f.col(2) * (sn * a * (sn > 0 ? 1 - ch * .9f : 1)); s.v(f.pos() + f.col(0) * (a * cc) + f.col(2) * (z - off), length2(nn) > 0 ? nn : f.col(2), {uid + (float)i / n, t * L + sh64}, {0, t < 0 ? .85f * smoothstep(.45f, 1.f, t / F.t0) : 0.f}); }
            }
            for (int k = 0; k < ns; k++) for (int i = 0; i < n; i++) { uint32_t a = b0 + k * (n + 1) + i; s.q(a + n + 1, a + n + 2, a + 1, a); }
        }
    }
    return F;
}

// ------------------------------------------------------------------------------------------------ placement and stalks
Xf leafAt(vec3 pos, vec3 dir, vec3 up) {
    vec3 y = normalize(dir), z = up - y * dot(up, y); if (length2(z) < 1e-4f) { z = v3(1, 0, 0) - y * y.x; if (length2(z) < 1e-3f) z = v3(0, 1, 0) - y * y.y; } z = normalize(z); return xf_cols(cross(y, z), y, z, pos);
}
Xf nodeAt(vec3 pos, vec3 axis, float az, float el) { vec3 t, b; axis = normalize(axis); onb(axis, t, b); vec3 out = t * cosf(az * DEG) + b * sinf(az * DEG); return leafAt(pos, out * cosf(el * DEG) + axis * sinf(el * DEG), axis - out * .01f); }
void stem(const Pen& g, const Path& p, float r0, float r1, int n, float sq, const std::vector<float>& nodes, float swell) {
    Prof pr; for (int i = 0; i <= n; i++) { float a = TAU * i / n; float k = 1 + sq * (.5f - .5f * cosf(4 * a)) * .35f - sq * .1f; vec2 d = {cosf(a), sinf(a)}; float dk = sq * .35f * 2 * sinf(4 * a); vec2 tn = {-d.y, d.x}; pr.push_back({d * k, normalize(d * k - tn * dk), 0, false}); }
    g.sweep(p, pr, false, {0, 0, 0}, true, [&](float t) { float r = lerp(r0, r1, powf(t, .9f)); float s = 0; for (float q : nodes) s += expf(-sqr((t - q) / .018f)); return r * (1 + swell * fminf2(s, 1.2f)); });
}
void stalkStem(const Pen& g, const Path& p, float r0, float r1, int n, uint32_t seed, float wob, const std::function<float(float)>& mask, const std::vector<float>& nodes, float swell) {
    Prof pr; for (int i = 0; i <= n; i++) { float a = TAU * i / n; vec2 d = {cosf(a), sinf(a)}; pr.push_back({d, d, 0, false}); } const float sd = (seed % 991) * .37f, uid = 4.f * (seed % 251); float L = 0; for (size_t i = 1; i < p.size(); i++) L += length(p[i] - p[i - 1]);
    size_t b0 = g.m->P.size(); g.sweep(p, pr, false, {0, 0, 0}, true, [&](float t) { float s = 0; for (float q : nodes) s += expf(-sqr((t - q) / .020f)); return lerp(r0, r1, powf(t, .85f)) * (1 + wob * (gnoise(v2(t * L * 55.f, sd)) + .5f * gnoise(v2(t * L * 160.f, sd + 4)))) * (1 + swell * fminf2(s, 1.2f)); });
    for (size_t i = b0; i < g.m->P.size(); i++) { vec2 u = g.m->UV[i]; g.m->UV[i] = {uid + saturate(u.y / TAU), u.x}; g.m->A[i] = {0, saturate(mask(saturate(u.x / fmaxf2(L, 1e-5f))))}; }
}
Path arcPath(vec3 a, vec3 da, vec3 b, vec3 db, int seg) { Path p; for (int i = 0; i <= seg; i++) { float t = (float)i / seg, t2 = t * t, t3 = t2 * t; p.push_back(a * (2 * t3 - 3 * t2 + 1) + da * (t3 - 2 * t2 + t) + b * (-2 * t3 + 3 * t2) + db * (t3 - t2)); } return p; }
void hermite(const Pen& g, vec3 a, vec3 da, vec3 b, vec3 db, float r0, float r1, int n, int seg) {
    stem(g, arcPath(a, da, b, db, seg), r0, r1, n);
}
Path wander(vec3 a, vec3 dir, float len, int n, float wob, vec3 pull, float k, Rng& r) {
    Path p{a}; dir = normalize(dir); vec3 w = v3(0); for (int i = 0; i < n; i++) { w = w * .6f + r.sph() * wob; dir = normalize(dir + w + pull * k); a += dir * (len / n); p.push_back(a); } return p;
}
vec3 pathAt(const Path& p, float t, vec3* tan) {
    float L = 0; for (size_t i = 1; i < p.size(); i++) L += length(p[i] - p[i - 1]); float s = saturate(t) * L;
    for (size_t i = 1; i < p.size(); i++) { float d = length(p[i] - p[i - 1]); if (s <= d || i + 1 == p.size()) { if (tan) *tan = normalize(p[i] - p[i - 1]); return lerp(p[i - 1], p[i], d > 0 ? fminf2(1, s / d) : 0); } s -= d; }
    return p.back();
}
void hairs(const Pen& g, const Path& p, float r0, float r1, int n, float len, uint32_t seed) {
    Rng r(seed); for (int i = 0; i < n; i++) { float t = r.f(); vec3 d, c = pathAt(p, t, &d), a, b; onb(d, a, b); float th = r.r(0, TAU), R = lerp(r0, r1, t) * .97f; vec3 o = a * cosf(th) + b * sinf(th), s = cross(d, o) * (len * .045f); vec3 q = c + o * R; g.triangle(q - s, q + s, q + (o + d * r.r(-.3f, .5f)) * (len * r.r(.5f, 1.f))); }
}
void petals5(const Pen& g, int mat, float R, float cup, int n, uint32_t seed, const Outline& o, float jitter) {
    Rng r(seed); for (int i = 0; i < n; i++) { Leaf p; p.o = &o; p.L = R * r.r(1 - .08f * jitter, 1 + .06f * jitter); p.mat = mat; bool tiny = R < .007f; bool mid = R < .021f; p.nv = tiny ? 1 : mid ? 2 : 3; p.fill = tiny || mid ? 2 : 1; p.nw = tiny ? 2 : mid ? 3 : 4; p.rib = false; p.veinM = .25f; p.seed = seed * 7 + i; p.lift = .5f; p.gap = .15f; p.b1 = r.r(-18, 6) * jitter; p.arch0 = 34; p.arch1 = 14; p.und = .05f * jitter; p.undN = 2.4f; p.rA = .035f * jitter; p.rN = 2; p.rP = 2; p.groove = .008f;
        leaf(g.at(Rz(360.f * i / n + r.r(-5, 5) * jitter) * Rx(cup + r.r(-6, 6) * jitter) * T(0, R * .10f, 0) * Ry(8)), p); }
}

// ------------------------------------------------------------------------------------------------ materials
constexpr float PLANT_TAG = 731000.f;      // Mat::aux range that finds the plant materials again; avionics_boxes.cpp uses 9100.. for its red plastics
PM pm(Scene& sc) {
    PM r; int k = 0;
    auto var = [&](int src, vec3 c, vec3 c2, float trans = -1, float rough = -1, float coat = -1) {
        float tag = PLANT_TAG + k++; for (size_t i = M_COUNT; i < sc.mats.size(); i++) if (sc.mats[i].aux == tag) return (int)i;
        Mat m = sc.mats[src]; m.color = c; m.color2 = c2; if (trans >= 0) m.trans = trans; if (rough >= 0) m.rough = rough; if (coat >= 0) m.coat = coat; m.aux = tag; return sc.mat(m); };
    const int ST = M_STEM_GREEN; struct Vn { float f, b, vw, net, rel, palm = 0, con = 1, lad = 8; };     // fine cells per metre, blister height, side-vein half width (phase), network contrast, relief of veins and coarse blisters, palmate
    auto lf = [&](vec3 c, vec3 c2, float trans, float rough, Vn v, const std::function<void(Mat&)>& mod = nullptr) {
        float tag = PLANT_TAG + k++; for (size_t i = M_COUNT; i < sc.mats.size(); i++) if (sc.mats[i].aux == tag) return (int)i;
        Mat m = sc.mats[M_LEAF_LETTUCE]; m.color = c; m.color2 = c2; m.trans = trans; m.rough = rough; m.bumpScale = v.f; m.bump = v.b; m.wear = v.net; m.scratch = v.rel; m.pattern = PT_RIBS; m.pat = {0, 0, v.palm, v.vw}; m.metalRough = v.con; m.ior = v.lad; m.grime = v.palm < 2 ? .8f : 0; m.streak = .07f; m.metal = c2; m.aux = tag; if (mod) mod(m); return sc.mat(m); };
    auto stalk = [&](vec3 c, vec3 pale, float trans, float rough, float coat = 0) { return lf(c, pale, trans, rough, {100, 0, .05f, 0, 0, 2}, [&](Mat& m) { m.coat = coat; }); };
    auto fruit = [&](vec3 tip, vec3 shoulder, float at = .35f, float rough = .20f, float coat = .7f, float bump = .00016f, float bf = 260) { return lf(tip, shoulder, .06f, rough, {bf, bump, .05f, 0, 0, 3}, [&](Mat& m) { m.coat = coat; m.streak = .010f; m.pat.x = at; m.tint = .3f; }); };
    auto soft = [&](int id) { Mat& m = sc.mats[id]; m.rough = .46f; m.coat = .24f; m.streak = .15f; m.bump = 0; return id; };       // pepper skin: one broad, calm highlight
    using Mod = std::function<void(Mat&)>; auto old = [](vec3 green, float amt) -> Mod { return [=](Mat& m) { m.dust = amt; m.metal = green; m.coat = 0; }; }; auto wax = [](float coat, float hair = 0) -> Mod { return [=](Mat& m) { m.coat = coat; m.sheen = hair; }; };
    auto satin = [](float coat, float a) -> Mod { return [=](Mat& m) { m.coat = coat; m.streak = a; }; };
    const Vn LE{150, .00034f, .100f, .50f, .72f, 0, 1.15f, 6}, LR{165, .00034f, .078f, .52f, .74f, 0, 1.0f, 7}, CH{170, .00072f, .040f, .44f, 1.0f, 0, 1, 9}, BA{300, .00011f, .023f, .28f, .42f, 0, .62f, 5}, SR{300, .00020f, .048f, .46f, .38f, 0, .42f, 11}, PE{280, .00009f, .040f, .42f, .42f, 0, .62f, 7}, TO{270, .00026f, .056f, .55f, .74f, 0, .72f, 5}, CU{180, .00044f, .044f, .50f, .95f, 1, .80f, 8}, BE{190, .00040f, .042f, .48f, .95f, 0, .74f, 9}, HB{420, .00012f, .060f, .22f, .4f, 0, .6f}, CO{340, .00016f, .040f, .44f, .6f, 1, .9f, 4}, PT{300, .00010f, .034f, .24f, .35f};
    // --- lettuce: pale yellow-green, thin
    r.lettuce = lf({.158f, .262f, .066f}, {.265f, .350f, .160f}, .46f, .50f, LE, satin(.16f, .06f)); r.letMid = lf({.205f, .305f, .084f}, {.325f, .390f, .180f}, .48f, .50f, LE, satin(.16f, .06f)); r.letIn = lf({.290f, .378f, .122f}, {.40f, .45f, .22f}, .50f, .50f, LE, satin(.16f, .06f));
    r.letYel = lf({.40f, .33f, .085f}, {.45f, .39f, .17f}, .44f, .56f, LE, old({.17f, .25f, .06f}, 1.f)); r.letOld = lf({.33f, .32f, .085f}, {.40f, .38f, .17f}, .44f, .52f, LE, old({.17f, .245f, .06f}, 1.25f));
    auto red = [](vec3 p, float a) -> Mod { return [=](Mat& m) { m.metal = p; m.pat.y = a; m.coat = .12f; m.streak = .16f; m.grime = .35f; }; };
    r.redLf = lf({.150f, .215f, .055f}, {.245f, .285f, .120f}, .36f, .54f, LR, red({.066f, .0125f, .0175f}, 1.f)); r.redMid = lf({.200f, .265f, .072f}, {.29f, .33f, .14f}, .40f, .54f, LR, red({.080f, .0155f, .0205f}, .96f)); r.redIn = lf({.270f, .335f, .100f}, {.36f, .40f, .18f}, .44f, .54f, LR, red({.094f, .0200f, .0260f}, .86f)); r.redOld = lf({.36f, .30f, .085f}, {.41f, .35f, .16f}, .42f, .54f, LR, red({.22f, .055f, .040f}, .8f));
    const vec3 lu = {.300f, .350f, .160f}; r.ribPale = stalk({.50f, .55f, .34f}, lu, .30f, .40f, .15f); r.ribRose = stalk({.46f, .31f, .22f}, {.27f, .27f, .12f}, .26f, .40f, .15f); r.ribGreen = stalk({.165f, .235f, .080f}, {.27f, .32f, .17f}, .20f, .46f);
    // --- chard: dark olive blades, dull streaked stalks
    r.chardR = stalk({.330f, .018f, .042f}, {.62f, .25f, .24f}, .20f, .36f, .25f); r.chardY = stalk({.60f, .335f, .040f}, {.66f, .47f, .14f}, .22f, .36f, .25f); r.chardP = stalk({.52f, .120f, .190f}, {.72f, .46f, .46f}, .22f, .36f, .25f); r.chardW = stalk({.58f, .61f, .45f}, {.72f, .72f, .60f}, .26f, .38f, .20f);
    auto vc = [](vec3 v, float coat = 0) -> Mod { return [=](Mat& m) { m.metal = v; m.pat.x = 1; m.coat = coat * .22f; m.streak = .05f; }; }; const vec3 ct = {.033f, .082f, .027f}, cu = {.085f, .150f, .070f};
    r.chardLf = lf(ct, cu, .36f, .54f, CH, wax(.25f)); r.chardLR = lf(ct * v3(1.15f, .88f, 1), cu, .34f, .54f, CH, vc({.330f, .018f, .042f}, .28f)); r.chardLY = lf(ct * v3(1.15f, 1.15f, 1), cu, .38f, .54f, CH, vc({.60f, .335f, .040f}, .28f)); r.chardLP = lf(ct, cu, .36f, .54f, CH, vc({.52f, .120f, .190f}, .28f)); r.chardLW = lf(ct * 1.15f, cu, .38f, .54f, CH, vc({.58f, .61f, .45f}, .28f));
    r.chardOld = lf({.38f, .29f, .065f}, {.42f, .34f, .14f}, .32f, .54f, CH, old({.085f, .140f, .030f}, 1.1f));
    // --- basil: fresh warm green, glossy; pepper: near-black glossy green; tomato: dark olive, matte
    r.basilLf = lf({.078f, .176f, .028f}, {.165f, .255f, .094f}, .36f, .40f, BA, satin(.42f, .15f)); r.basilNew = lf({.120f, .235f, .042f}, {.215f, .310f, .115f}, .40f, .40f, BA, satin(.40f, .15f)); r.basilLt = lf({.112f, .200f, .034f}, {.200f, .285f, .100f}, .40f, .42f, BA, satin(.34f, .15f)); r.basilDk = lf({.046f, .128f, .030f}, {.130f, .215f, .092f}, .30f, .40f, BA, satin(.42f, .15f)); r.basilYel = lf({.36f, .30f, .060f}, {.40f, .35f, .15f}, .40f, .5f, BA, old({.095f, .165f, .035f}, 1.1f));
    r.pepLf = lf({.028f, .070f, .020f}, {.090f, .150f, .062f}, .24f, .44f, PE, satin(.24f, .11f)); r.pepNew = lf({.075f, .155f, .036f}, {.155f, .230f, .095f}, .34f, .44f, PE, satin(.24f, .11f)); r.tomLf = lf({.050f, .118f, .056f}, {.140f, .210f, .135f}, .32f, .56f, TO, wax(0, .30f)); r.tomNew = lf({.092f, .172f, .056f}, {.180f, .250f, .125f}, .34f, .54f, TO, wax(0, .30f)); r.tomYel = lf({.34f, .275f, .060f}, {.37f, .32f, .15f}, .36f, .6f, TO, old({.090f, .135f, .038f}, 1.1f));
    // --- strawberry: blue-green, silvery underneath
    r.strawLf = lf({.026f, .084f, .026f}, {.150f, .225f, .130f}, .26f, .44f, SR, satin(.12f, .20f)); r.strawNew = lf({.090f, .185f, .052f}, {.200f, .285f, .150f}, .36f, .42f, SR, wax(.25f, .25f)); r.strYel = lf({.33f, .20f, .055f}, {.36f, .28f, .15f}, .32f, .6f, SR, old({.075f, .125f, .042f}, 1.f)); r.seed = var(M_FRUIT_ORANGE, {.60f, .37f, .075f}, {}, 0, .36f, .1f); r.seedDark = var(M_FRUIT_ORANGE, {.30f, .20f, .055f}, {}, 0, .4f, .1f);
    r.berryRed = fruit({.46f, .012f, .010f}, {.56f, .035f, .018f}, .20f, .16f, .75f, 0); r.berryPink = fruit({.50f, .030f, .022f}, {.70f, .34f, .22f}, .38f, .18f, .7f, 0); r.berryBlush = fruit({.66f, .17f, .115f}, {.60f, .62f, .38f}, .62f, .22f, .6f, 0); r.berryPale = fruit({.56f, .60f, .36f}, {.34f, .44f, .16f}, .30f, .26f, .5f, 0);
    // --- vines: cucumber blue-green, bean mid green, gourd yellow-olive
    r.vineLf = lf({.060f, .152f, .040f}, {.140f, .245f, .100f}, .54f, .42f, CU, satin(.32f, .15f)); r.vineNew = lf({.140f, .245f, .064f}, {.215f, .280f, .130f}, .42f, .46f, CU, wax(.10f, .25f)); r.vineYel = lf({.39f, .31f, .070f}, {.41f, .34f, .16f}, .38f, .56f, CU, old({.090f, .160f, .045f}, 1.f)); r.gourdLf = lf({.108f, .185f, .040f}, {.185f, .265f, .100f}, .50f, .42f, CU, satin(.32f, .15f));
    r.beanLf = lf({.070f, .172f, .038f}, {.155f, .270f, .095f}, .56f, .40f, BE, satin(.36f, .14f)); r.beanNew = lf({.135f, .275f, .055f}, {.205f, .300f, .110f}, .56f, .40f, BE, satin(.36f, .14f)); r.beanDk = lf({.040f, .128f, .032f}, {.115f, .205f, .090f}, .40f, .42f, BE, satin(.34f, .14f)); r.beanLt = lf({.118f, .222f, .040f}, {.190f, .285f, .098f}, .54f, .42f, BE, satin(.30f, .15f)); r.vineDk = lf({.036f, .112f, .036f}, {.105f, .190f, .086f}, .38f, .44f, CU, satin(.30f, .15f)); r.vineLt = lf({.106f, .200f, .040f}, {.180f, .265f, .098f}, .52f, .44f, CU, satin(.28f, .15f)); r.beanYel = lf({.40f, .32f, .070f}, {.42f, .35f, .16f}, .40f, .56f, BE, old({.100f, .165f, .042f}, 1.f));
    r.dryLf = lf({.30f, .205f, .090f}, {.33f, .25f, .13f}, .30f, .7f, HB); r.petalW = lf({.64f, .64f, .58f}, {.48f, .50f, .42f}, .34f, .55f, PT); r.petalC = lf({.56f, .53f, .31f}, {.40f, .44f, .21f}, .36f, .55f, PT); r.strawPet = stalk({.185f, .290f, .080f}, {.355f, .105f, .060f}, .18f, .50f); r.pepStem = stalk({.150f, .215f, .072f}, {.150f, .100f, .058f}, .06f, .70f); r.tomStem = stalk({.130f, .205f, .070f}, {.160f, .078f, .082f}, .10f, .62f); r.petalY = lf({.72f, .46f, .040f}, {.56f, .38f, .055f}, .36f, .55f, PT, vc({.60f, .32f, .020f}));
    // --- herbs: grey-green thyme and oregano, glaucous dill and chives, yellow-green fennel
    r.dill = var(ST, {.130f, .245f, .105f}, {}, .60f, .6f, 0); r.fennel = var(ST, {.205f, .325f, .100f}, {}, .60f, .6f, 0); r.fenSheath = stalk({.34f, .45f, .20f}, {.62f, .66f, .48f}, .22f, .60f, 0); r.chive = var(ST, {.062f, .118f, .060f}, {}, .14f, .40f, .15f);
    r.chiveFl = lf({.42f, .28f, .50f}, {.44f, .32f, .50f}, .36f, .55f, PT); r.chivePale = lf({.56f, .46f, .60f}, {.52f, .44f, .54f}, .36f, .55f, PT); r.thyme = lf({.066f, .102f, .052f}, {.120f, .152f, .092f}, .20f, .62f, HB, wax(0, .15f)); r.coriander = lf({.088f, .158f, .038f}, {.180f, .245f, .110f}, .38f, .40f, CO, wax(.30f)); r.oregano = lf({.125f, .160f, .080f}, {.215f, .245f, .155f}, .30f, .54f, HB, wax(0, .18f));
    r.sepal = lf({.092f, .155f, .045f}, {.170f, .230f, .105f}, .28f, .48f, {300, .00012f, .06f, .2f, .4f});
    r.tomRed = fruit({.46f, .018f, .010f}, {.50f, .060f, .016f}, .20f, .26f, .42f); r.tomRedB = fruit({.48f, .030f, .012f}, {.52f, .20f, .034f}, .30f, .24f, .48f); r.tomTurn = fruit({.54f, .115f, .018f}, {.46f, .34f, .070f}, .40f, .15f, .85f); r.tomBreak = fruit({.52f, .30f, .085f}, {.26f, .34f, .090f}, .55f, .16f, .8f); r.tomGreen = fruit({.30f, .39f, .135f}, {.105f, .195f, .040f}, .34f, .17f, .8f);
    r.pepRed = fruit({.42f, .010f, .008f}, {.40f, .040f, .012f}, .10f, .13f, 1.f); r.pepTurn = fruit({.43f, .035f, .012f}, {.075f, .115f, .026f}, .34f, .13f, 1.f); r.pepOrange = fruit({.66f, .19f, .012f}, {.62f, .30f, .030f}, .20f, .14f, 1.f); r.pepGreen = fruit({.070f, .135f, .024f}, {.040f, .090f, .018f}, .30f, .14f, 1.f); r.pepStreak = fruit({.42f, .022f, .010f}, {.105f, .135f, .028f}, .42f, .14f, 1.f); r.pepStreakG = fruit({.30f, .115f, .020f}, {.055f, .110f, .022f}, .62f, .14f, 1.f); r.pepOrTurn = fruit({.52f, .115f, .012f}, {.44f, .25f, .030f}, .34f, .14f, 1.f); for (int id : {r.pepStreak, r.pepStreakG, r.pepOrTurn}) sc.mats[id].wear = .55f;
    for (int id : {r.pepRed, r.pepTurn, r.pepOrange, r.pepGreen, r.pepStreak, r.pepStreakG, r.pepOrTurn}) soft(id); r.cukeF = fruit({.105f, .175f, .050f}, {.030f, .075f, .020f}, .45f, .30f, .45f, .0002f, 700); r.gourdF = fruit({.66f, .29f, .030f}, {.36f, .36f, .070f}, .35f, .30f, .5f, .0002f, 500); r.gourdG = fruit({.22f, .31f, .085f}, {.095f, .175f, .040f}, .4f, .32f, .4f, .0002f, 500); r.podF = fruit({.165f, .250f, .070f}, {.115f, .195f, .050f}, .4f, .36f, .3f, .0001f, 500);
    { Mat m = sc.mats[M_CABLE_WHITE]; m.color = {.34f, .32f, .24f}; m.rough = .86f; m.scratch = 0; m.grime = .5f; m.pattern = PT_KNURL; m.pat = {.0021f, 0, 0, 0}; m.bump = .0002f; float tag = PLANT_TAG + k++; r.cord = -1; for (size_t i = M_COUNT; i < sc.mats.size(); i++) if (sc.mats[i].aux == tag) r.cord = (int)i; if (r.cord < 0) { m.aux = tag; r.cord = sc.mat(m); } }
    { float tag = PLANT_TAG + k++; r.felt = -1; for (size_t i = M_COUNT; i < sc.mats.size(); i++) if (sc.mats[i].aux == tag) r.felt = (int)i; if (r.felt < 0) { Mat m = sc.mats[M_CABLE_WHITE]; m.color = {.205f, .210f, .196f}; m.rough = .98f; m.scratch = 0; m.grime = .45f; m.bump = .00030f; m.bumpScale = 420; m.aux = tag; r.felt = sc.mat(m); } }
    { float tag = PLANT_TAG + k++; r.feltWet = -1; for (size_t i = M_COUNT; i < sc.mats.size(); i++) if (sc.mats[i].aux == tag) r.feltWet = (int)i; if (r.feltWet < 0) { Mat m = sc.mats[M_CABLE_WHITE]; m.color = {.062f, .056f, .042f}; m.rough = .55f; m.scratch = 0; m.grime = .8f; m.bump = .0006f; m.bumpScale = 420; m.aux = tag; r.feltWet = sc.mat(m); } }
    r.twine = r.cord;  r.fruitDark = var(M_FRUIT_RED, {.21f, .045f, .012f}, {}, .03f, .2f, .5f); r.pod = var(M_FRUIT_GREEN, {.17f, .36f, .06f}, {}, .18f, .36f, .15f); r.cuke = var(M_FRUIT_GREEN, {.055f, .17f, .022f}, {}, .06f, .34f, .3f);
    r.pollen = var(M_FRUIT_ORANGE, {.80f, .52f, .06f}, {}, .1f, .7f, 0); r.redRunner = var(ST, {.42f, .17f, .10f}, {}, .15f, .4f, 0); r.bronze = var(ST, {.17f, .15f, .06f}, {}, .25f, .5f, 0); r.basilStem = var(ST, {.20f, .34f, .09f}, {}, .2f, .42f, 0); r.bark = var(M_STEM_WOODY, {.150f, .098f, .056f}, {}, 0, .85f, 0); sc.mats[r.bark].bump = .0009f; sc.mats[r.bark].bumpScale = 330; r.bark1 = var(M_STEM_WOODY, {.158f, .130f, .064f}, {}, 0, .78f, 0); sc.mats[r.bark1].bump = .0006f; sc.mats[r.bark1].bumpScale = 330; r.bark2 = var(M_STEM_WOODY, {.168f, .172f, .072f}, {}, 0, .70f, 0);
    r.tomOrange = var(M_FRUIT_ORANGE, {.80f, .16f, .015f}, {}, .06f, .16f, .6f); r.petalLilac = lf({.56f, .44f, .64f}, {.46f, .36f, .54f}, .36f, .6f, PT); r.budGreen = var(ST, {.25f, .42f, .12f}, {}, .25f, .45f, 0); r.barkGreen = var(ST, {.18f, .22f, .08f}, {}, .02f, .6f, 0);
    return r;
}

// ------------------------------------------------------------------------------------------------ lettuce
// Rosette: old leaves first (outside, low), golden angle between successive leaves, young ones cupped over the growing tip.
struct Rosette { int n; float L0, L1, el0, el1, bendOut, bendIn, cupOut, cupIn, W, rA, rN, rP, rT, r2, r3, stemH; int fill, nw; };
static void butt(const Pen& g, float r, float h, int mat) { g.mt(mat).lathe({{0, -.012f}, {r * .72f, -.012f}, {r, .002f}, {r * .92f, h * .5f}, {r * .45f, h}, {0, h + .003f}}, .002f, 20); }
void lettuce(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(9001 + v * 77);
    static const Outline bh = outline({{.040f, 0}, {.095f, .055f}, {.25f, .18f}, {.43f, .36f}, {.535f, .59f}, {.50f, .81f}, {.31f, .97f}, {0, 1.f}});
    static const Outline heart = outline({{.045f, 0}, {.15f, .045f}, {.34f, .16f}, {.475f, .36f}, {.505f, .58f}, {.43f, .81f}, {.25f, .965f}, {0, 1.f}});
    static const Outline loose = outline({{.038f, 0}, {.075f, .13f}, {.15f, .30f}, {.31f, .48f}, {.45f, .68f}, {.43f, .87f}, {.24f, .985f}, {0, 1.f}});
    static const Outline oak = outline({{.06f, 0}, {.065f, .14f}, {.17f, .25f}, {.20f, .31f}, {.12f, .37f}, {.27f, .50f}, {.35f, .57f}, {.20f, .63f}, {.34f, .77f}, {.35f, .87f}, {.17f, .88f}, {.13f, .96f}, {0, 1.f}});
    static const Rosette S[6] = {
        {34, .122f, .036f, 16, 80, -44, 84, 16, 78, 1.06f, .075f, 3.0f, 2.3f, .45f, .42f, .08f, .030f, 1, 8},      // butterhead, open
        {34, .132f, .058f, 50, 88, -20, 46, 40, 84, .80f, .050f, 2.7f, 2.3f, .40f, .42f, .08f, .026f, 1, 8},     // cos: tight, tall, upright
        {25, .135f, .050f, 20, 80, -34, 34, 14, 64, .98f, .070f, 6.6f, 1.8f, .85f, .40f, .10f, .036f, 2, 8},         // loose leaf, frilled
        {27, .125f, .042f, 18, 78, -42, 22, 8, 50, 1.02f, .045f, 3.4f, 2.4f, .4f, .5f, .15f, .034f, 0, 8},          // green oakleaf
        {13, .080f, .026f, 26, 78, -26, 46, 20, 70, .92f, .065f, 3.f, 2.2f, .45f, .42f, .08f, .016f, 2, 8},         // young plant
        {32, .134f, .036f, 8, 80, -58, 78, 12, 76, 1.05f, .080f, 3.3f, 2.2f, .50f, .42f, .08f, .040f, 1, 8}};     // old head, flopped and yellowing
    const Rosette& s = S[v]; bool isOak = v == 3; butt(g, .011f, s.stemH, m.ribPale);
    float az = r.r(0, 360);
    for (int i = 0; i < s.n; i++) {
        float f = i / (s.n - 1.f), j = r.r(-1, 1); az += 137.5f + r.r(-9, 9); Leaf l; l.o = isOak ? &oak : (v == 2 ? &loose : &bh); l.seed = r.u();
        l.L = lerp(s.L0, s.L1, powf(f, .95f)) * r.r(.88f, 1.08f) * (f < .10f ? .76f : f < .2f ? .90f : 1.f); l.W = s.W * r.r(.92f, 1.08f) * (1 + .12f * (1 - f)); l.nv = isOak ? 8 : 6; bool head = !isOak && s.rN < 3.9f; l.fill = isOak ? 1 : head ? (f < .75f ? 3 : 2) : s.fill; l.fine = isOak ? 2 : head ? 3 : (f < .6f ? 6 : 4); l.band = head ? 2 : 3; l.nw = head ? (f < .75f ? 10 : 8) : s.nw;
        float el = lerp(s.el0, s.el1, powf(f, .72f)) + r.r(-2.5f, 2.5f), in = smoothstep(.35f, .95f, f);
        l.b1 = lerp(-8.f, 10.f, in) + 4 * j; l.b2 = lerp(s.bendOut, s.bendIn, in) + r.r(-6, 6); l.arch0 = lerp(38.f, 70.f, in); l.arch1 = lerp(s.cupOut, s.cupIn, in) + r.r(-10, 10); l.keel = lerp(10, 4, f);
        l.sway = r.r(-10, 10); l.twist = r.r(-9, 9); l.und = .050f; l.undN = 2.7f;
        float hrt = smoothstep(.55f, .74f, f); l.rA = s.rA * lerp(1.15f, .8f, f) * lerp(1.f, .34f, hrt); l.rN = s.rN * r.r(.85f, 1.2f); l.frill = !isOak && s.rN > 3.9f; l.lobe = l.frill ? .040f : 0; l.rP = s.rP; l.rT = s.rT; l.r2 = s.r2; l.r3 = s.r3; if (f < .12f) l.b2 = fmaxf2(l.b2, -34.f) + 8; l.irr = .045f;
        l.puff = lerp(.042f, .010f, hrt); l.shade = .55f * powf(1 - f, 1.4f) * r.r(.5f, 1.2f); l.groove = .004f; l.bump = (isOak ? .030f : .064f) * lerp(1.f, .30f, hrt); l.bumpN = isOak ? 8.f : 6.6f; if (hrt > .5f && !isOak) { l.o = &heart; l.W = r.r(.98f, 1.12f) * (v == 1 ? .80f : 1.f); l.und = .020f; l.irr = .02f; l.keel = 2; l.arch0 = 46; l.arch1 = r.r(44, 66); l.twist *= .5f; l.sway *= .5f; l.b1 = r.r(4, 18); l.b2 = r.r(34, 62); l.nw = 9; l.fill = 3; l.fine = 1; if (v != 1) { l.arch0 = r.r(56, 66); l.arch1 = r.r(44, 58); l.b1 = r.r(14, 28); l.b2 = r.r(90, 116); l.W = r.r(1.10f, 1.24f); l.L *= 1.10f; l.rA *= .6f; l.bump *= 1.5f; el = lerp(38.f, 68.f, smoothstep(.62f, 1.f, f)) + r.r(-5, 5); } }
        if ((v == 0 || v == 5) && f < .62f) { l.fill = 5; l.fine = 2; l.band = 3; l.nw = 14; l.lace = .012f; l.laceN = r.r(12.f, 17.f); l.laceP = 5.f; l.bump = .105f; l.bumpN = 9.f; l.puff = .060f; l.und = .034f; } if (v == 2) { l.lace = f < .75f ? .034f : .016f; l.laceN = r.r(10.f, 13.f); l.laceP = 4.4f; l.band = 4; l.rA *= .80f; l.W *= 1.08f; } l.vw = .008f; l.lift = .95f; l.gap = .10f; l.arc = .10f; l.ribw = .045f; l.veinM = .85f;
        l.pale = .95f; l.paleT = lerp(.26f, .52f, f); l.mat = f + r.r(-.05f, .05f) > .80f ? m.letIn : (f + r.r(-.05f, .05f) > .56f ? m.letMid : m.lettuce); l.ribMat = m.ribPale; l.r0 = lerp(.0078f, .0028f, f) * s.L0 / .125f; l.r1 = .0006f; l.flat = 2.2f; l.ribN = 7;
        if ((v == 5 && f < .09f) || (v == 2 && i == 0) || (v == 0 && i == 1)) { l.mat = i == 0 && v == 5 ? m.letYel : m.letOld; l.dry = v == 5 ? .95f : .55f; l.b2 -= 14; } else if (f < .3f && r.p(.12f)) l.dry = .32f;
        if ((v == 0 && i == 6) || (v == 5 && (i == 4 || i == 7)) || (v == 2 && i == 5)) { l.holes = {{.22f, .62f, .055f}, {.30f, .74f, .030f}}; if (i != 6) l.holes.push_back({-.48f, .72f, .13f}); }
        leaf(g.at(Rz(az) * T(0, lerp(.0085f, .002f, f), s.stemH * (.10f + .85f * f)) * Rx(el)), l);
    }
}
void redLettuce(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(5203 + v * 131);
    static const Outline heart = outline({{.045f, 0}, {.15f, .045f}, {.34f, .16f}, {.475f, .36f}, {.505f, .58f}, {.43f, .81f}, {.25f, .965f}, {0, 1.f}});
    static const Outline lollo = outline({{.036f, 0}, {.075f, .11f}, {.185f, .26f}, {.375f, .44f}, {.500f, .64f}, {.490f, .82f}, {.345f, .955f}, {.15f, 1.0f}, {0, 1.f}});
    static const Outline oak = outline({{.045f, 0}, {.065f, .14f}, {.150f, .22f}, {.215f, .30f}, {.215f, .37f}, {.170f, .415f}, {.215f, .475f}, {.315f, .54f}, {.350f, .62f}, {.310f, .69f}, {.265f, .725f}, {.320f, .785f}, {.350f, .86f}, {.290f, .94f}, {.150f, .99f}, {0, 1.f}});      // round, shallow lobes
    static const Rosette S[6] = {
        {34, .097f, .038f, 22, 80, -30, 26, 14, 60, .98f, .074f, 7.4f, 1.7f, .95f, .38f, .20f, .032f, 2, 8},       // lollo rossa
        {35, .090f, .034f, 28, 82, -24, 46, 20, 70, 1.00f, .080f, 8.0f, 1.6f, .95f, .38f, .20f, .028f, 2, 8},       // tight frilly dome
        {33, .106f, .040f, 16, 78, -44, 20, 8, 44, 1.02f, .058f, 6.0f, 2.0f, .7f, .45f, .10f, .034f, 0, 8},          // red oakleaf
        {34, .102f, .040f, 18, 80, -38, 56, 16, 74, 1.02f, .074f, 6.6f, 1.8f, .85f, .40f, .12f, .034f, 2, 8},       // red leaf, softer waves
        {12, .078f, .026f, 30, 78, -22, 30, 16, 60, .95f, .072f, 6.2f, 1.7f, .85f, .50f, .22f, .015f, 2, 8},        // young
        {34, .104f, .036f, 8, 80, -52, 30, 10, 60, 1.05f, .078f, 7.6f, 1.7f, .95f, .38f, .20f, .038f, 2, 8}};      // old
    Rosette s = S[v]; s.stemH *= .42f; s.el0 *= .45f; s.bendOut *= .75f; bool isOak = v == 2; butt(g, .010f, s.stemH, m.ribPale); float az = r.r(0, 360);
    for (int i = 0; i < s.n; i++) {
        float f = i / (s.n - 1.f); az += 137.5f + r.r(-9, 9); Leaf l; l.o = isOak ? &oak : &lollo; l.seed = r.u();
        l.L = lerp(s.L0, s.L1, powf(f, 1.15f)) * r.r(.90f, 1.05f) * lerp(.77f, 1.f, smoothstep(.25f, .60f, f)); l.W = s.W * r.r(.92f, 1.08f); l.nv = isOak ? 8 : 6; l.fill = isOak ? 1 : s.fill; l.fine = isOak ? 4 : f < .6f ? 6 : 4; l.band = 3; l.nw = 7;
        float el = lerp(s.el0, s.el1, powf(f, .75f)) + r.r(-7, 7), in = smoothstep(.4f, .95f, f);
        l.b1 = r.r(-10, 10); l.b2 = lerp(s.bendOut, s.bendIn, in) + r.r(-12, 12); l.arch0 = lerp(42, 70, in); l.arch1 = lerp(s.cupOut, s.cupIn, in) + r.r(-10, 10); l.keel = 8; l.sway = r.r(-18, 18); l.twist = r.r(-24, 24) * (1 - .6f * f); l.und = .05f; l.undN = 2.8f;
        l.rA = s.rA * lerp(1.1f, .75f, f) * r.r(.95f, 1.4f); l.rN = s.rN * r.r(.90f, 1.22f); l.rP = s.rP; l.rT = s.rT; l.r2 = isOak ? s.r2 : r.r(.35f, .60f); l.r3 = s.r3; l.irr = .030f; l.frill = true; l.lobe = isOak ? .012f : .030f; l.rA *= isOak ? .62f : .74f; l.rN *= .72f; l.lace = isOak ? .012f : r.r(.017f, .023f); l.laceN = isOak ? 9.f : r.r(10.5f, 13.5f); if (!isOak && f > .20f) { l.lace *= 1.15f; l.laceP = 3.9f; l.band = 3; l.rP = 1.25f; } l.puff = .016f; l.groove = .004f; l.bump = isOak ? .040f : .062f; l.bumpN = 8.5f; const float hrt = smoothstep(.60f, .80f, f); if (hrt > .5f && !isOak) { l.o = &heart; l.rA *= .34f; l.lace *= .22f; l.laceP = 7; l.und = .024f; l.keel = 0; l.arch0 = 58; l.arch1 = r.r(60, 84); l.b1 = r.r(8, 20); l.b2 = r.r(30, 62); l.twist *= .3f; l.sway *= .5f; l.bump *= .5f; el = lerp(el, 74.f, .5f); } l.vw = .008f; l.lift = .95f; l.gap = .10f; l.ribw = .045f; l.veinM = .7f;
        l.shade = .12f * (1 - f) * r.r(0, 1.2f); if (f < .20f) { l.L *= r.r(.52f, .72f); l.W *= r.r(.70f, .92f); el += r.r(4, 16); l.b1 = r.r(-6, 18); l.b2 = r.r(-58, -14); l.arch0 = r.r(20, 60); l.arch1 = r.r(-64, 58); l.twist = r.r(-40, 40); l.und = .13f; l.bump = .066f; if (r.p(.45f)) l.holes = {{r.r(.30f, .46f) * (r.p(.5f) ? 1 : -1), r.r(.62f, .84f), r.r(.09f, .15f)}}; }                                    // the oldest leaves are shorter, limp and wavy
        l.pale = 1.f; l.paleT = lerp(.36f, .55f, f) + (v == 3 ? .08f : 0) + r.r(-.06f, .06f); l.mat = f > .78f ? m.redIn : f > .5f ? m.redMid : m.redLf; l.ribMat = r.p(.5f) ? m.ribPale : m.ribRose; l.r0 = lerp(.0046f, .0024f, f) * s.L0 / .12f; l.r1 = .0005f; l.flat = 2.5f; l.ribN = 7;
        if (f < .12f && v == 5) { l.mat = i ? m.redOld : m.letOld; l.dry = .9f; } else if (r.p(.2f)) l.dry = .3f;
        if ((v == 0 && i == 5) || (v == 5 && (i == 3 || i == 6))) l.holes = {{-.20f, .60f, .05f}, {.44f, .74f, .12f}};
        leaf(g.at(Rz(az) * T(0, lerp(.008f, .002f, f), s.stemH * (.30f + .65f * f)) * Rx(el)), l);
    }
    const float hl = s.L1 * (v == 4 ? 1.0f : 1.12f); for (int i = 0; i < 13; i++) {      // the heart: soft young leaves rolled over one another until nothing is hollow
        const float f = i / 12.f; az += 137.5f + r.r(-12, 12); Leaf l; l.o = &heart; l.seed = r.u(); l.L = hl * lerp(1.f, .46f, f) * r.r(.90f, 1.10f); l.W = r.r(1.02f, 1.20f); l.nv = 5; l.fill = 2; l.nw = 6;
        l.b1 = r.r(10, 22); l.b2 = lerp(34, 62, f) + r.r(-8, 8); l.arch0 = lerp(58, 78, f); l.arch1 = lerp(66, 92, f) + r.r(-8, 8); l.sway = r.r(-10, 10); l.twist = r.r(-10, 10); l.und = .022f; l.undN = 1.7f; l.frill = true; l.rA = .012f; l.rN = 2.6f; l.rP = 2.2f; l.irr = .018f; l.puff = .010f; l.bump = .034f; l.bumpN = 7;
        l.vw = .008f; l.lift = .95f; l.gap = .10f; l.ribw = .045f; l.pale = 1; l.paleT = lerp(.50f, .82f, f) + r.r(-.05f, .05f); l.mat = f > .55f ? m.redIn : m.redMid; l.ribMat = m.ribPale; l.r0 = .0020f; l.r1 = .0004f; l.flat = 2.2f; l.ribN = 6;
        leaf(g.at(Rz(az) * T(0, lerp(.0052f, .0010f, f), s.stemH * .92f + lerp(.000f, .006f, f)) * Rx(lerp(66, 86, f) + r.r(-5, 5))), l); }
}
// ------------------------------------------------------------------------------------------------ chard
void chard(Scene& sc, Pen g, int v) {
    PM m = pm(sc); Rng r(3307 + v * 53); const float lean = r.r(4.f, 24.f), leanAz = r.r(0, 360);
    static const Outline bl = outline({{.040f, 0}, {.050f, .018f}, {.135f, .060f}, {.262f, .15f}, {.33f, .32f}, {.32f, .52f}, {.27f, .72f}, {.17f, .90f}, {0, 1.f}});
    struct C { int n; float L, pet; int rib, vein; } S[6] = {{11, .162f, .118f, m.chardR, m.chardLR}, {10, .168f, .104f, m.chardY, m.chardLY}, {12, .142f, .100f, m.chardP, m.chardLP}, {8, .180f, .135f, m.chardW, m.chardLW}, {7, .110f, .075f, m.chardR, m.chardLR}, {10, .165f, .115f, m.chardY, m.chardLY}};
    C c = S[v]; butt(g, .013f, .016f, m.ribPale); float az = r.r(0, 360);
    for (int i = 0; i < c.n; i++) {
        float f = i / (c.n - 1.f); az += 137.5f + r.r(-12, 12); Leaf l; l.o = &bl; l.seed = r.u(); float yng = powf(f, 1.6f);
        l.L = c.L * lerp(1.02f, .42f, yng) * r.r(.92f, 1.06f); l.pet = c.pet * lerp(1.f, .40f, yng) * r.r(.85f, 1.12f); l.W = r.r(1.0f, 1.18f) * lerp(1.f, .8f, yng);
        float el = lerp(52, 84, powf(f, .7f)) + r.r(-15, 11) + lean * cosf((az - leanAz) * DEG); l.petBend = lerp(12, 3, f) + r.r(-16, 14); l.b1 = lerp(-34, 4, f) + r.r(-12, 8); l.b2 = lerp(-48, 8, f) + r.r(-14, 14); l.arch0 = 34; l.arch1 = lerp(-8, 50, f); l.keel = lerp(9, 22, f); l.sway = r.r(-16, 16); l.twist = r.r(-26, 26);
        l.shade = .34f * (1 - f) * r.r(.2f, 1.2f); l.nv = 8; l.fill = 4; l.fine = 1; l.band = 4; l.nw = 15; l.vw = .0060f; l.lift = .72f; l.gap = .02f; l.arc = .22f; l.ribw = .05f; l.puff = .017f; l.groove = .011f; l.bump = .040f; l.bumpN = r.r(9.5f, 17.f); l.und = .035f; l.undN = 3; l.rA = .042f; l.rN = 4.4f; l.rP = 3; l.rT = .4f; l.r2 = .45f; l.r3 = .1f; l.veinM = .4f;
        l.mat = c.vein; l.ribMat = c.rib; l.ribBlend = false; l.rp = lerp(.0080f, .0042f, f) * c.L / .165f; l.r0 = l.rp * .66f; l.r1 = .0004f; l.flat = 1.75f; l.chan = .85f; l.ribN = 12;
        if (v == 5 && i == 0) { l.mat = m.chardOld; l.dry = .9f; } else if (i < 3 && r.p(.5f)) l.dry = .4f;
        if ((v == 5 && (i == 1 || i == 3)) || (v == 0 && i == 2)) l.holes = {{.16f, .45f, .036f}, {-.14f, .62f, .045f}, {.10f, .70f, .022f}, {-.33f, .38f, .07f}};
        { const float cut = v == 0 && i == 1 ? .60f : (v == 0 && i == 2) || (v == 4 && i < 2) ? .74f : 1.f; if (cut < 1) { l.L *= cut; l.pet *= lerp(1.f, cut, .6f); el += 44 * (1 - cut); l.b1 *= .4f; l.b2 *= .4f; l.petBend = fminf2(l.petBend, 0.f) * .4f; } }      // young, upright replacements: at full length these ran through the rack uprights
        leaf(g.at(Rz(az) * T(0, lerp(.0095f, .0015f, f), lerp(-.004f, .008f, f)) * Rx(el)), l);
    }
}

// ------------------------------------------------------------------------------------------------ demos
static void clayPebble(const Pen& g, Rng& r, float s) { vec3 k = v3(s * r.r(.8f, 1.1f), s * r.r(.8f, 1.1f), s * r.r(.7f, 1.f)); float q = r.r(0, 50); g.patch(12, 8, [&](float u, float w) { float a = u * TAU, b = (w - .5f) * PI; vec3 d = {cosf(b) * cosf(a), cosf(b) * sinf(a), sinf(b)}; return d * k * (1 + .10f * gnoise(d * 1.8f + v3(q))); }, {1, 1}, true); }
static int cup(Scene& sc, int seed) {   // hydroponic net cup, top of the medium at z = 0
    int id = sc.mesh("net_cup"); Pen g = sc.pen(id, M_PLASTIC_BLACK); const float R = .030f, r1 = .021f, H = .052f; Rng r(seed);
    g.at(0, 0, .004f).lathe({{R - .002f, -.003f}, {R + .001f, -.003f}, {R + .008f, -.0005f}, {R + .008f, .0015f}, {R, .0015f}, {R - .002f, 0}, {R - .002f, -.003f}}, .0006f, 48);
    for (int i = 0; i < 20; i++) { Pen q = g.at(Rz(i * 18.f)); q.bar({R - .001f, 0, .002f}, {r1, 0, -H}, .0026f, .0018f, .0004f, {1, 0, 0}); }
    for (int k = 0; k < 3; k++) { float z = -.014f - k * .017f, q = lerp(R, r1, -z / H); g.at(0, 0, z).ring(q + .0003f, q - .0017f, .0026f, .0005f, 48); } g.at(0, 0, -H).ring(r1 + .001f, .006f, .002f, .0005f, 40);
    g.mt(M_ROCKWOOL).at(0, 0, -.019f).box(.026f, .026f, .040f, .003f, 2);
    for (int i = 0; i < 46; i++) { float a = i * 137.5f * DEG, q = .015f + .0125f * sqrtf(hashf(i, seed)); clayPebble(g.mt(M_CABLE_ORANGE).mt(M_SOIL).at(q * cosf(a), q * sinf(a), -.004f - r.r(0, .008f)), r, .0052f); }
    return id;
}
static void rowOf(Scene& sc, int type, float dx) { int c = cup(sc, 1 + type); for (int v = 0; v < PLANT_VARIANTS; v++) { Xf x = T((v % 3 - 1) * dx, (v / 3 - .5f) * -dx, 0); sc.add(c, x * Rz(v * 40.f), v); sc.add(plantMesh(sc, type, v), x, v * 1.7f); } }
#define PLANT_DEMO(nm, ty, dx) static void demo_##nm(Scene& sc) { rowOf(sc, ty, dx); } REGISTER_ASSET("plants/" #nm, demo_##nm)
PLANT_DEMO(lettuce, PL_LETTUCE, .30f)
PLANT_DEMO(red_lettuce, PL_RED_LETTUCE, .29f)
PLANT_DEMO(chard, PL_CHARD, .32f)
PLANT_DEMO(basil, PL_BASIL, .24f)
PLANT_DEMO(herb, PL_HERB, .24f)
PLANT_DEMO(strawberry, PL_STRAWBERRY, .32f)
PLANT_DEMO(pepper, PL_PEPPER, .32f)
PLANT_DEMO(tomato, PL_TOMATO, .40f)
static void demoAll(Scene& sc) {   // tall species at the back, a climbing panel behind them
    static const int row[4][5] = {{PL_LETTUCE, PL_STRAWBERRY, PL_RED_LETTUCE, PL_HERB, PL_LETTUCE}, {PL_HERB, PL_RED_LETTUCE, PL_BASIL, PL_LETTUCE, PL_STRAWBERRY}, {PL_CHARD, PL_BASIL, PL_CHARD, PL_HERB, PL_PEPPER}, {PL_TOMATO, PL_PEPPER, PL_TOMATO, PL_CHARD, PL_TOMATO}}; int c = cup(sc, 1);
    for (int j = 0; j < 4; j++) for (int i = 0; i < 5; i++) { int v = (j * 2 + i * 3 + j / 2) % 6; Xf x = T((i - 2) * .245f + (j & 1 ? .06f : -.06f), (j - 1.5f) * .235f, j * .035f); sc.add(c, x, i + j * 5); sc.add(plantMesh(sc, row[j][i], v), x * Rz(i * 77.f + j * 31), i * .7f + j); }
    sc.add(vineMesh(sc, 1.2f, .75f, 0), T(0, .66f, .06f) * Rz(180), 3);
}
REGISTER_ASSET("plants/all", demoAll)
static const char* typeName[] = {"lettuce", "red_lettuce", "chard", "basil", "herb", "strawberry", "pepper", "tomato"};
static const bool singles = [] { for (int t = 0; t < PL_COUNT; t++) for (int v = 0; v < PLANT_VARIANTS; v++) assetRegistry().push_back({std::string("plants/one/") + typeName[t] + "_" + std::to_string(v), [t, v](Scene& sc) { sc.add(cup(sc, t + 1), Xf{}, v); sc.add(plantMesh(sc, t, v), Xf{}, v * 1.7f); }}); return true; }();   // each plant alone, for inspection
}

int plantMesh(Scene& sc, int type, int variant) {
    using namespace plants; variant = ((variant % PLANT_VARIANTS) + PLANT_VARIANTS) % PLANT_VARIANTS; type = std::clamp(type, 0, PL_COUNT - 1);
    std::string name = std::string("plant_") + typeName[type] + "_" + std::to_string(variant);
    for (size_t i = 0; i < sc.meshes.size(); i++) if (sc.meshes[i].name == name) return (int)i;
    int id = sc.mesh(name); Pen g = sc.pen(id, M_LEAF_LETTUCE);
    using Fn = void (*)(Scene&, Pen, int); static const Fn F[] = {lettuce, redLettuce, chard, basil, herb, strawberry, pepper, tomato}; F[type](sc, g, variant); return id;
}
