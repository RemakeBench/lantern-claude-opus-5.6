// Small CPU path tracing backend (own BVH) for smoke tests on a machine without an NVIDIA GPU.
#include <algorithm>
#include <cstring>
#include "backend.h"
#include "post.h"
#include "shade.h"

struct Box { vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; void grow(vec3 p) { lo = vmin(lo, p); hi = vmax(hi, p); } void grow(const Box& b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); } float area() const { vec3 d = hi - lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; } };
struct Node { vec3 lo; uint32_t left; vec3 hi; uint32_t count; };   // count>0: leaf [left,left+count)
struct Bvh {
    std::vector<Node> n; std::vector<uint32_t> ix;
    void build(const std::vector<Box>& b) {
        ix.resize(b.size()); for (size_t i = 0; i < b.size(); i++) ix[i] = (uint32_t)i;
        std::vector<vec3> c(b.size()); for (size_t i = 0; i < b.size(); i++) c[i] = (b[i].lo + b[i].hi) * .5f;
        n.clear(); n.reserve(b.size() * 2 + 1); n.push_back({}); if (!b.empty()) rec(0, 0, (uint32_t)b.size(), b, c, 0);
    }
    void rec(uint32_t id, uint32_t s, uint32_t e, const std::vector<Box>& b, const std::vector<vec3>& c, int depth) {
        Box bb, cb; for (uint32_t i = s; i < e; i++) { bb.grow(b[ix[i]]); cb.grow(c[ix[i]]); }
        n[id].lo = bb.lo; n[id].hi = bb.hi; n[id].left = s; n[id].count = e - s; if (e - s <= 4 || depth > 60) return;
        int bestA = -1, bestB = 0; float best = 1e30f; const int NB = 12; vec3 ext = cb.hi - cb.lo;
        for (int a = 0; a < 3; a++) { if (ext[a] < 1e-9f) continue; Box bin[NB]; int cnt[NB] = {}; float k = NB / ext[a] * .9999f; for (uint32_t i = s; i < e; i++) { int q = (int)((c[ix[i]][a] - cb.lo[a]) * k); bin[q].grow(b[ix[i]]); cnt[q]++; }
            float ra[NB]; Box r; int rc = 0; int rn[NB]; for (int i = NB - 1; i > 0; i--) { r.grow(bin[i]); rc += cnt[i]; ra[i] = r.area(); rn[i] = rc; } Box l; int lc = 0; for (int i = 0; i < NB - 1; i++) { l.grow(bin[i]); lc += cnt[i]; if (!lc || !rn[i + 1]) continue; float cost = l.area() * lc + ra[i + 1] * rn[i + 1]; if (cost < best) { best = cost; bestA = a; bestB = i; } } }
        uint32_t m; if (bestA < 0) m = (s + e) / 2; else { float k = NB / ext[bestA] * .9999f; m = (uint32_t)(std::partition(ix.begin() + s, ix.begin() + e, [&](uint32_t i) { return (int)((c[i][bestA] - cb.lo[bestA]) * k) <= bestB; }) - ix.begin()); if (m == s || m == e) m = (s + e) / 2; }
        uint32_t l = (uint32_t)n.size(); n.push_back({}); n.push_back({}); n[id].left = l; n[id].count = 0; rec(l, s, m, b, c, depth + 1); rec(l + 1, m, e, b, c, depth + 1);
    }
};
static inline bool slab(const Node& n, vec3 o, vec3 inv, float tmax, float& t) {
    float a = (n.lo.x - o.x) * inv.x, b = (n.hi.x - o.x) * inv.x, t0 = fminf2(a, b), t1 = fmaxf2(a, b); a = (n.lo.y - o.y) * inv.y; b = (n.hi.y - o.y) * inv.y; t0 = fmaxf2(t0, fminf2(a, b)); t1 = fminf2(t1, fmaxf2(a, b)); a = (n.lo.z - o.z) * inv.z; b = (n.hi.z - o.z) * inv.z; t0 = fmaxf2(t0, fminf2(a, b)); t1 = fminf2(t1, fmaxf2(a, b)); t = t0; return t1 >= fmaxf2(t0, 0.f) && t0 < tmax;
}
static inline vec3 safeInv(vec3 d) { auto f = [](float x) { return 1.f / (fabsf(x) < 1e-20f ? (x < 0 ? -1e-20f : 1e-20f) : x); }; return {f(d.x), f(d.y), f(d.z)}; }

struct CpuBackend : Backend {
    std::vector<Bvh> blas; std::vector<std::vector<VAttr>> va; std::vector<MeshGPU> mg; std::vector<InstGPU> ig; std::vector<uint8_t> mask; Bvh tlas; std::vector<Tex> tex; std::vector<Light> lights;
    std::vector<vec3> acc, alb, nrm; RenderOpts op; int done = 0;
    const char* name() override { return "CPU preview"; }
    struct Tr {
        const CpuBackend& B;
        template <bool ANY> bool go(vec3 o, vec3 d, float tmax, int msk, Hit& h) const {
            uint32_t st[64]; int sp = 0; st[sp++] = 0; vec3 inv = safeInv(d); bool found = false; if (B.tlas.n.empty() || B.ig.empty()) return false;
            while (sp) { const Node& n = B.tlas.n[st[--sp]]; float t; if (!slab(n, o, inv, tmax, t)) continue; if (!n.count) { st[sp++] = n.left; st[sp++] = n.left + 1; continue; }
                for (uint32_t k = 0; k < n.count; k++) { uint32_t ii = B.tlas.ix[n.left + k]; if (!(B.mask[ii] & msk)) continue; const InstGPU& in = B.ig[ii]; vec3 lo = in.w2o.pt(o), ld = in.w2o.dir(d); if (hitMesh<ANY>(in.mesh, lo, ld, tmax, h)) { h.inst = ii; found = true; if (ANY) return true; } } }
            return found;
        }
        template <bool ANY> bool hitMesh(int mi, vec3 o, vec3 d, float& tmax, Hit& h) const {
            const Bvh& b = B.blas[mi]; const MeshGPU& m = B.mg[mi]; if (b.ix.empty()) return false; uint32_t st[96]; int sp = 0; st[sp++] = 0; vec3 inv = safeInv(d); bool f = false;
            while (sp) { const Node& n = b.n[st[--sp]]; float t; if (!slab(n, o, inv, tmax, t)) continue; if (!n.count) { float ta, tb; bool ha = slab(b.n[n.left], o, inv, tmax, ta), hb = slab(b.n[n.left + 1], o, inv, tmax, tb); if (ha && hb) { if (ta < tb) { st[sp++] = n.left + 1; st[sp++] = n.left; } else { st[sp++] = n.left; st[sp++] = n.left + 1; } } else if (ha) st[sp++] = n.left; else if (hb) st[sp++] = n.left + 1; continue; }
                for (uint32_t k = 0; k < n.count; k++) { uint32_t p = b.ix[n.left + k]; vec3 a = m.P[m.I[3 * p]], e1 = m.P[m.I[3 * p + 1]] - a, e2 = m.P[m.I[3 * p + 2]] - a, pv = cross(d, e2); float det = dot(e1, pv); if (fabsf(det) < 1e-24f) continue; float id = 1 / det; vec3 tv = o - a; float u = dot(tv, pv) * id; if (u < 0 || u > 1) continue; vec3 q = cross(tv, e1); float v = dot(d, q) * id; if (v < 0 || u + v > 1) continue; float tt = dot(e2, q) * id; if (tt <= 0 || tt >= tmax) continue; tmax = tt; h.t = tt; h.prim = p; h.b1 = u; h.b2 = v; f = true; if (ANY) return true; } }
            return f;
        }
        bool closest(vec3 o, vec3 d, float tmax, int msk, Hit& h) const { return go<false>(o, d, tmax, msk, h); }
        bool probe(vec3 o, vec3 d, float tmax, int msk, Hit& h) const { return go<false>(o, d, tmax, msk, h); }
        bool occluded(vec3 o, vec3 d, float tmax) const { Hit h; return go<true>(o, d, tmax, MASK_SOLID | MASK_SHADOWONLY, h); }
    };
    void begin(Scene& sc, const RenderOpts& o) override {
        op = o; done = 0; acc.assign((size_t)o.w * o.h, v3(0)); alb = acc; nrm = acc;
        auto one = [&](int i) { const Mesh& m = sc.meshes[i]; std::vector<Box> bx(m.tris()); for (size_t t = 0; t < bx.size(); t++) for (int k = 0; k < 3; k++) bx[t].grow(m.P[m.I[3 * t + k]]); blas[i] = {}; if (!bx.empty()) blas[i].build(bx); packMesh(m, va[i]); mg[i] = {m.P.data(), va[i].data(), m.I.data(), m.M.data()}; };
        if (sc.meshesDirty) {
            blas.assign(sc.meshes.size(), {}); va.assign(sc.meshes.size(), {}); mg.resize(sc.meshes.size());
            parallelFor((int)sc.meshes.size(), one); ver = sc.version;
            sc.meshesDirty = false;
        } else refresh(sc, one);
        tex.clear(); for (auto& im : sc.images) { Tex t; t.w = im.w; t.h = im.h; t.px = im.px.data(); tex.push_back(t); }
        if (tex.empty()) tex.push_back({});
    }
    std::vector<int> ver;
    template <class F> void refresh(Scene& sc, F one) { for (size_t i = 0; i < ver.size() && i < sc.version.size(); i++) if (ver[i] != sc.version[i]) { one((int)i); ver[i] = sc.version[i]; } }
    void slice(Scene& sc, const Camera& c0, const Camera& c1, int s0, int n) override {
        refresh(sc, [&](int i) { const Mesh& m = sc.meshes[i]; std::vector<Box> bx(m.tris()); for (size_t t = 0; t < bx.size(); t++) for (int k = 0; k < 3; k++) bx[t].grow(m.P[m.I[3 * t + k]]); blas[i] = {}; if (!bx.empty()) blas[i].build(bx); packMesh(m, va[i]); mg[i] = {m.P.data(), va[i].data(), m.I.data(), m.M.data()}; });
        for (size_t i = 0; i < sc.images.size() && i < tex.size(); i++) tex[i].px = sc.images[i].px.data();
        buildInstances(sc, ig); mask.resize(ig.size()); std::vector<Box> bx(ig.size());
        for (size_t i = 0; i < ig.size(); i++) { mask[i] = instHidden(sc, i) ? 0 : (uint8_t)sc.inst[i].mask; const Bvh& b = blas[ig[i].mesh]; if (b.ix.empty()) { mask[i] = 0; bx[i].grow(v3(0)); continue; } for (int k = 0; k < 8; k++) bx[i].grow(ig[i].o2w.pt({k & 1 ? b.n[0].lo.x : b.n[0].hi.x, k & 2 ? b.n[0].lo.y : b.n[0].hi.y, k & 4 ? b.n[0].lo.z : b.n[0].hi.z})); }
        tlas.build(bx); lights = sc.lights; for (auto& l : lights) l.power = lightPower(l);
        Params P; fillParams(P, sc, op); P.cam0 = c0; P.cam1 = c1; P.meshes = mg.data(); P.inst = ig.data(); P.mats = sc.mats.data(); P.lights = lights.data(); P.tex = tex.data();
        if (P.earth.on == 1) { static std::vector<vec4> A, B; static int reg = -1; const int N = 768; if (reg != P.earth.region) { reg = P.earth.region; A.resize(N * N); B.resize(N * N); parallelFor(N, [&](int y) { for (int x = 0; x < N; x++) { A[y * N + x] = earthCloudTexel(reg, (x + .5f) / N, (y + .5f) / N); B[y * N + x] = earthGroundTexel(reg, (x + .5f) / N, (y + .5f) / N); } }); } P.earth.cpuA = A.data(); P.earth.cpuB = B.data(); P.earth.mapN = N; }
        Tr tr{*this};
        parallelFor(op.h, [&](int y) { for (int x = 0; x < op.w; x++) for (int s = 0; s < n; s++) { SampleOut r = tracePath(P, tr, x, y, s0 + s); size_t k = (size_t)y * op.w + x; acc[k] += r.L; alb[k] += r.alb; nrm[k] += r.nrm; } });
        done += n;
    }
    void finish(Scene& sc, std::vector<uint8_t>& rgb) override {
        for (auto& c : acc) c = c / (float)done;
        if (op.denoise) {   // tiny cross-bilateral so previews are readable
            for (auto& c : alb) c = c / (float)done; for (auto& c : nrm) c = c / (float)done; std::vector<vec3> o(acc.size());
            parallelFor(op.h, [&](int y) { for (int x = 0; x < op.w; x++) { size_t k = (size_t)y * op.w + x; vec3 s = v3(0); float w = 0; for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= op.w || Y >= op.h) continue; size_t q = (size_t)Y * op.w + X; float g = expf(-(i * i + j * j) * .12f - length2(nrm[k] - nrm[q]) * 14.f - length2(alb[k] - alb[q]) * 60.f); vec3 c = acc[q]; g /= 1 + lum(c) * sc.exposure; s += c * g; w += g; } o[k] = s / w; } });
            acc.swap(o);
        }
        PostP q{op.w, op.h, op.frame, sc.exposure, sc.bloom, sc.flare, sc.vignette, sc.visor, .012f, {0, 0}, sc.saturation}; PostBuf B{}; std::vector<std::vector<vec3>> st; int w = op.w, h = op.h; st.reserve(16);
        for (int l = 0; l < 10 && w > 12 && h > 7; l++) { w = (w + 1) / 2; h = (h + 1) / 2; st.emplace_back((size_t)w * h); B.lv[l] = st.back().data(); st.emplace_back((size_t)(w + 4) * (h + 4)); B.tmp[l] = st.back().data(); B.lw[l] = w; B.lh[l] = h; B.n = l + 1; }
        rgb.resize((size_t)op.w * op.h * 3);
        auto pf = [](int n, auto f) { parallelFor((n + 4095) / 4096, [&](int b) { for (int i = b * 4096; i < std::min(n, (b + 1) * 4096); i++) f(i); }); };
        postProcess(pf, q, acc.data(), B, rgb.data()); overlayTitle(sc, op.w, op.h, rgb);
    }
};
std::unique_ptr<Backend> makeCpuBackend() { return std::make_unique<CpuBackend>(); }
