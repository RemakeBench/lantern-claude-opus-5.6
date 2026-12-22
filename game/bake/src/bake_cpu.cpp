// CPU backend for tests on a machine without an NVIDIA GPU: own two-level BVH, no denoiser.
#include <algorithm>
#include <cstdlib>
#include "bake_shade.h"
#include "level.h"
struct Box { vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; void grow(vec3 p) { lo = vmin(lo, p); hi = vmax(hi, p); } void grow(const Box& b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); } float area() const { vec3 d = hi - lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; } };
struct Node { vec3 lo; uint32_t left; vec3 hi; uint32_t count; };
struct Bvh {
    std::vector<Node> n; std::vector<uint32_t> ix;
    void build(const std::vector<Box>& b) { ix.resize(b.size()); for (size_t i = 0; i < b.size(); i++) ix[i] = (uint32_t)i; std::vector<vec3> c(b.size()); for (size_t i = 0; i < b.size(); i++) c[i] = (b[i].lo + b[i].hi) * .5f; n.clear(); n.push_back({}); if (!b.empty()) rec(0, 0, (uint32_t)b.size(), b, c, 0); }
    void rec(uint32_t id, uint32_t s, uint32_t e, const std::vector<Box>& b, const std::vector<vec3>& c, int depth) {
        Box bb, cb; for (uint32_t i = s; i < e; i++) { bb.grow(b[ix[i]]); cb.grow(c[ix[i]]); } n[id] = {bb.lo, s, bb.hi, e - s}; if (e - s <= 4 || depth > 50) return;
        vec3 x = cb.hi - cb.lo; int a = x.x > x.y ? (x.x > x.z ? 0 : 2) : (x.y > x.z ? 1 : 2); float mid = (cb.lo[a] + cb.hi[a]) * .5f; uint32_t m = (uint32_t)(std::partition(ix.begin() + s, ix.begin() + e, [&](uint32_t i) { return c[i][a] < mid; }) - ix.begin()); if (m == s || m == e) { m = (s + e) / 2; std::nth_element(ix.begin() + s, ix.begin() + m, ix.begin() + e, [&](uint32_t i, uint32_t j) { return c[i][a] < c[j][a]; }); }
        uint32_t l = (uint32_t)n.size(); n.push_back({}); n.push_back({}); n[id].left = l; n[id].count = 0; rec(l, s, m, b, c, depth + 1); rec(l + 1, m, e, b, c, depth + 1);
    }
};
static bool slab(const Node& n, vec3 o, vec3 inv, float tmax) { float a = (n.lo.x - o.x) * inv.x, b = (n.hi.x - o.x) * inv.x, t0 = fminf2(a, b), t1 = fmaxf2(a, b); a = (n.lo.y - o.y) * inv.y; b = (n.hi.y - o.y) * inv.y; t0 = fmaxf2(t0, fminf2(a, b)); t1 = fminf2(t1, fmaxf2(a, b)); a = (n.lo.z - o.z) * inv.z; b = (n.hi.z - o.z) * inv.z; t0 = fmaxf2(t0, fminf2(a, b)); t1 = fminf2(t1, fmaxf2(a, b)); return t1 * 1.0000004f >= fmaxf2(t0, 0.f) && t0 < tmax; }
static vec3 safeInv(vec3 d) { auto f = [](float x) { return 1.f / (fabsf(x) < 1e-20f ? (x < 0 ? -1e-20f : 1e-20f) : x); }; return {f(d.x), f(d.y), f(d.z)}; }
struct Cpu : BakeBackend {
    const Level* L = nullptr; std::vector<Bvh> blas, uvb; Bvh tlas, utlas; std::vector<uint32_t> cast, lmi; std::vector<BMesh> mg; std::vector<BTex> tx; std::vector<std::vector<vec3>> flat; BParams P; Sums S; std::vector<vec3> atl, pts; int threads = getenv("BAKE_THREADS") ? atoi(getenv("BAKE_THREADS")) : 4;
    struct Tr {
        const Cpu& B;
        template <bool ANY> bool mesh(const Bvh& b, const vec3* V, int mi, vec3 o, vec3 d, float& tmax, Hit& h, bool alpha) const {
            const BMesh& m = B.mg[mi]; if (b.ix.empty()) return false; uint32_t st[128]; int sp = 0; st[sp++] = 0; vec3 inv = safeInv(d); bool f = false;
            while (sp) { const Node& n = b.n[st[--sp]]; if (!slab(n, o, inv, tmax)) continue; if (!n.count) { st[sp++] = n.left; st[sp++] = n.left + 1; continue; }
                for (uint32_t k = 0; k < n.count; k++) { uint32_t p = b.ix[n.left + k]; vec3 a = V[m.I[3 * p]], e1 = V[m.I[3 * p + 1]] - a, e2 = V[m.I[3 * p + 2]] - a, pv = cross(d, e2); float det = dot(e1, pv); if (fabsf(det) < 1e-24f) continue; float id = 1 / det; vec3 tv = o - a; float u = dot(tv, pv) * id; if (u < -1e-6f || u > 1.000001f) continue; vec3 q = cross(tv, e1); float v = dot(d, q) * id; if (v < -1e-6f || u + v > 1.000001f) continue; float t = dot(e2, q) * id; if (t <= 0 || t >= tmax) continue;
                    if (alpha && (m.flags & BM_ALPHA) && meshTexel(B.P, m, p, u, v).w < .5f) continue; tmax = t; h.t = t; h.prim = p; h.b1 = u; h.b2 = v; f = true; if (ANY) return true; } }
            return f;
        }
        template <bool ANY> bool go(const Bvh& T, const std::vector<uint32_t>& ids, bool uv, vec3 o, vec3 d, float tmax, Hit& h) const {
            if (ids.empty()) return false; uint32_t st[128]; int sp = 0; st[sp++] = 0; vec3 inv = safeInv(d); bool f = false;
            while (sp) { const Node& n = T.n[st[--sp]]; if (!slab(n, o, inv, tmax)) continue; if (!n.count) { st[sp++] = n.left; st[sp++] = n.left + 1; continue; }
                for (uint32_t k = 0; k < n.count; k++) { uint32_t ii = ids[T.ix[n.left + k]]; const BInst& in = B.L->inst[ii]; bool r = uv ? mesh<ANY>(B.uvb[in.mesh], B.flat[in.mesh].data(), in.mesh, v3((o.x - in.lx) / in.ls, (o.y - in.ly) / in.ls, o.z), d, tmax, h, false) : mesh<ANY>(B.blas[in.mesh], B.mg[in.mesh].P, in.mesh, in.w2o.pt(o), in.w2o.dir(d), tmax, h, true); if (r) { h.inst = ii; f = true; if (ANY) return true; } } }
            return f;
        }
        bool closest(vec3 o, vec3 d, float tmax, Hit& h) const { return go<false>(B.tlas, B.cast, false, o, d, tmax, h); }
        bool occluded(vec3 o, vec3 d, float tmax) const { Hit h; return tmax > 0 && go<true>(B.tlas, B.cast, false, o, d, tmax, h); }
        bool uvHit(float x, float y, Hit& h) const { return go<false>(B.utlas, B.lmi, true, v3(x, y, -1), v3(0, 0, 1), 2, h); }
    };
    void init(const Level& l) override {
        L = &l; size_t n = l.meshes.size(); blas.resize(n); uvb.resize(n); flat.resize(n); mg.resize(n); for (auto& t : l.tex) tx.push_back({t.w, t.h, t.px.data(), 0});
        par((int)n, [&](int i) { const LMesh& m = l.meshes[i]; mg[i] = {m.P.data(), m.N.data(), m.UV.data(), m.LM.data(), m.I.data(), m.color, m.tex, m.emit, m.flags}; flat[i] = m.charts(); std::vector<Box> b(m.I.size() / 3), u = b; for (size_t t = 0; t < m.I.size(); t++) { b[t / 3].grow(m.P[m.I[t]]); u[t / 3].grow(flat[i][m.I[t]]); } blas[i].build(b); if (m.usedLm) uvb[i].build(u); }, threads);
        std::vector<Box> a, u; for (size_t i = 0; i < l.inst.size(); i++) { const BInst& in = l.inst[i]; const LMesh& m = l.meshes[in.mesh]; Box b; for (auto& p : m.P) b.grow(in.o2w.pt(p)); if (!(m.flags & BM_NOCAST) && !m.I.empty()) { cast.push_back((uint32_t)i); a.push_back(b); } if (in.lm) { Box q; for (auto& p : m.LM) q.grow(v3(in.lx + p.x * in.ls, in.ly + p.y * in.ls, 0)); q.hi.z = 1; lmi.push_back((uint32_t)i); u.push_back(q); } } tlas.build(a); utlas.build(u);
        printf("CPU test backend, %d threads\n", threads);
    }
    void start(BParams p) override { P = p; size_t n = (size_t)P.w * P.h; S = Sums(); S.E.assign(n * P.nG, v3(0)); S.D = S.E; S.ao.assign(n, 0); S.cnt = S.rej = S.ao; S.alb.assign(n, v3(0)); S.nrm = S.alb; P.E = S.E.data(); P.D = S.D.data(); P.ao = S.ao.data(); P.cnt = S.cnt.data(); P.rej = S.rej.data(); P.alb = S.alb.data(); P.nrm = S.nrm.data(); P.meshes = mg.data(); P.inst = L->inst.data(); P.lights = L->lights.data(); P.suns = L->suns.data(); P.tex = tx.data(); P.atlas = atl.data(); P.pts = pts.data(); }
    void run(int s0, int n) override { P.spp0 = s0; P.sppN = n; Tr tr{*this}; par(P.h, [&](int y) { for (int x = 0; x < P.w; x++) launchPixel(P, tr, x, y); }, threads); }
    void read(Sums& s) override { s = S; }
    void setAtlas(const std::vector<vec3>& a, int n) override { atl = a; }
    void setPoints(const std::vector<vec3>& p) override { pts = p; }
};
BakeBackend* makeCpu() { return new Cpu; }
