#include "mesh.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <map>
#include <thread>
#include <unordered_map>
#include "font.h"

int g_threads = 0;
void parallelFor(int n, const std::function<void(int)>& f) {
    int nt = g_threads > 0 ? g_threads : (int)std::thread::hardware_concurrency();
    nt = std::min(std::max(1, nt), n);
    if (nt <= 1) { for (int i = 0; i < n; i++) f(i); return; }
    std::atomic<int> next{0};
    std::vector<std::thread> th;
    for (int t = 0; t < nt; t++) th.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (auto& t : th) t.join();
}

// ============================================================ Mesh
void Mesh::append(const Mesh& o, const Xf& x, int mo) {
    Pen p{this, x, 0};
    bool fl = p.flipped();
    uint32_t base = (uint32_t)P.size();
    P.reserve(P.size() + o.P.size()); N.reserve(N.size() + o.N.size());
    for (size_t i = 0; i < o.P.size(); i++) vert(x.pt(o.P[i]), normalize(p.nrm(o.N[i])), o.UV[i], o.A[i]);
    for (size_t t = 0; t < o.M.size(); t++) {
        uint32_t a = o.I[3 * t] + base, b = o.I[3 * t + 1] + base, c = o.I[3 * t + 2] + base;
        if (fl) std::swap(b, c);
        tri(a, b, c, mo >= 0 ? mo : o.M[t]);
    }
}
void Mesh::bounds(vec3& lo, vec3& hi) const {
    lo = v3(1e30f); hi = v3(-1e30f);
    for (auto& p : P) { lo = vmin(lo, p); hi = vmax(hi, p); }
}
static uint64_t weldKey(vec3 p) {
    auto q = [](float v) { return (uint64_t)(int64_t)llroundf(v * 20000.f) & 0x1fffff; };
    return q(p.x) | (q(p.y) << 21) | (q(p.z) << 42);
}
void Mesh::renormal(float creaseDeg) {
    size_t nt = M.size();
    std::vector<vec3> fn(nt);
    std::unordered_map<uint64_t, std::vector<uint32_t>> inc;
    inc.reserve(P.size());
    for (size_t t = 0; t < nt; t++) {
        vec3 a = P[I[3 * t]], b = P[I[3 * t + 1]], c = P[I[3 * t + 2]];
        fn[t] = cross(b - a, c - a);
        for (int k = 0; k < 3; k++) inc[weldKey(P[I[3 * t + k]])].push_back((uint32_t)t);
    }
    float cc = cosf(creaseDeg * DEG);
    // vertices are split per face corner only when needed: we keep shared vertices and average over compatible faces
    std::vector<vec3> acc(P.size(), v3(0));
    for (size_t t = 0; t < nt; t++) {
        vec3 f = normalize(fn[t]);
        for (int k = 0; k < 3; k++) {
            uint32_t vi = I[3 * t + k];
            vec3 s = v3(0);
            for (uint32_t o : inc[weldKey(P[vi])]) if (dot(normalize(fn[o]), f) > cc) s += fn[o];
            acc[vi] += normalize(s) * length(fn[t]);
        }
    }
    for (size_t i = 0; i < P.size(); i++) if (length2(acc[i]) > 0) N[i] = normalize(acc[i]);
}
void Mesh::displace(const std::function<vec3(vec3, vec3, vec2)>& f) {
    parallelFor((int)(P.size() / 4096 + 1), [&](int b) {
        size_t e = std::min(P.size(), (size_t)(b + 1) * 4096);
        for (size_t i = (size_t)b * 4096; i < e; i++) P[i] = f(P[i], N[i], UV[i]);
    });
    renormal(60.f);
}

// ============================================================ 2D helpers
Poly rrect(float w, float h, float r, int seg) {
    Poly p;
    r = std::min(r, std::min(w, h) * .5f - 1e-5f);
    if (r <= 1e-6f) return {{-w / 2, -h / 2}, {w / 2, -h / 2}, {w / 2, h / 2}, {-w / 2, h / 2}};
    vec2 c[4] = {{w / 2 - r, -h / 2 + r}, {w / 2 - r, h / 2 - r}, {-w / 2 + r, h / 2 - r}, {-w / 2 + r, -h / 2 + r}};
    for (int k = 0; k < 4; k++) for (int i = 0; i <= seg; i++) {
        float a = (-90.f + 90.f * k + 90.f * i / seg) * DEG;
        p.push_back(c[k] + v2(cosf(a), sinf(a)) * r);
    }
    return p;
}
Poly circle(float r, int n, vec2 c) { Poly p; for (int i = 0; i < n; i++) { float a = TAU * i / n; p.push_back(c + v2(cosf(a), sinf(a)) * r); } return p; }
Poly ngon(float r, int n, float rot) { Poly p; for (int i = 0; i < n; i++) { float a = TAU * i / n + rot * DEG; p.push_back(v2(cosf(a), sinf(a)) * r); } return p; }
Poly chamferRect(float w, float h, float c) {
    w *= .5f; h *= .5f;
    return {{-w + c, -h}, {w - c, -h}, {w, -h + c}, {w, h - c}, {w - c, h}, {-w + c, h}, {-w, h - c}, {-w, -h + c}};
}
Poly slot(float len, float w, int seg) {
    Poly p; float r = w * .5f, d = std::max(0.f, len * .5f - r);
    for (int i = 0; i <= 2 * seg; i++) { float a = (-90 + 180.f * i / (2 * seg)) * DEG; p.push_back({d + r * cosf(a), r * sinf(a)}); }
    for (int i = 0; i <= 2 * seg; i++) { float a = (90 + 180.f * i / (2 * seg)) * DEG; p.push_back({-d + r * cosf(a), r * sinf(a)}); }
    return p;
}
static vec2 miter(vec2 a, vec2 b, vec2 c) {  // outward offset direction (for CCW) with unit offset distance
    vec2 d0 = normalize(b - a), d1 = normalize(c - b);
    vec2 n0 = {d0.y, -d0.x}, n1 = {d1.y, -d1.x};
    vec2 s = n0 + n1;
    float l = dot(s, s);
    if (l < 1e-4f) return n0;
    s = s * (2.f / l);
    float ml = length(s);
    return ml > 3.f ? s * (3.f / ml) : s;
}
static float area2(const Poly& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) a += cross(p[i], p[(i + 1) % p.size()]); return a; }
Poly offsetPoly(const Poly& p, float d) {
    size_t n = p.size(); Poly r(n);
    for (size_t i = 0; i < n; i++) r[i] = p[i] + miter(p[(i + n - 1) % n], p[i], p[(i + 1) % n]) * d;
    return r;
}
Poly movePoly(Poly p, vec2 d, float rot) {
    float c = cosf(rot * DEG), s = sinf(rot * DEG);
    for (auto& q : p) q = v2(c * q.x - s * q.y, s * q.x + c * q.y) + d;
    return p;
}
Path to3(const Poly& p, float z) { Path r; for (auto q : p) r.push_back({q.x, q.y, z}); return r; }

static bool inTri(vec2 p, vec2 a, vec2 b, vec2 c) {
    return cross(b - a, p - a) >= 0 && cross(c - b, p - b) >= 0 && cross(a - c, p - c) >= 0;
}
static std::vector<uint32_t> triangulateOnce(const Poly& outer, const std::vector<Poly>& holes, Poly& pts) {
    // Ear clipping with hole bridging.
    pts.clear();
    std::vector<uint32_t> ring;
    bool ccw = area2(outer) > 0;
    for (size_t i = 0; i < outer.size(); i++) { ring.push_back((uint32_t)pts.size()); pts.push_back(ccw ? outer[i] : outer[outer.size() - 1 - i]); }
    std::vector<std::vector<uint32_t>> hs;
    for (auto& h : holes) {
        std::vector<uint32_t> r; bool hc = area2(h) > 0;
        for (size_t i = 0; i < h.size(); i++) { r.push_back((uint32_t)pts.size()); pts.push_back(hc ? h[h.size() - 1 - i] : h[i]); }  // holes clockwise
        hs.push_back(r);
    }
    auto maxx = [&](const std::vector<uint32_t>& r) { size_t b = 0; for (size_t i = 1; i < r.size(); i++) if (pts[r[i]].x > pts[r[b]].x) b = i; return b; };
    std::sort(hs.begin(), hs.end(), [&](auto& a, auto& b) { return pts[a[maxx(a)]].x > pts[b[maxx(b)]].x; });
    for (auto& h : hs) {
        size_t hi = maxx(h); vec2 M = pts[h[hi]];
        // find visible ring vertex: ray to +x, then nearest candidate inside the triangle
        float bx = 1e30f; size_t bi = (size_t)-1; size_t n = ring.size();
        for (size_t i = 0; i < n; i++) {
            vec2 a = pts[ring[i]], b = pts[ring[(i + 1) % n]];
            if ((a.y > M.y) == (b.y > M.y) && a.y != M.y && b.y != M.y) continue;
            if (fabsf(a.y - b.y) < 1e-12f) continue;
            float t = (M.y - a.y) / (b.y - a.y); if (t < 0 || t > 1) continue;
            float x = a.x + t * (b.x - a.x);
            if (x >= M.x - 1e-9f && x < bx) { bx = x; bi = a.x > b.x ? i : (i + 1) % n; }
        }
        if (bi == (size_t)-1) continue;
        vec2 I = {bx, M.y}, Pp = pts[ring[bi]];
        size_t best = bi; float bestAng = 1e30f, bestD = 1e30f;
        auto inside = [&](size_t i) {   // is M in the interior sector of ring corner i (counter-clockwise from next to previous)?
            vec2 a = pts[ring[i]], pv = pts[ring[(i + n - 1) % n]] - a, nx = pts[ring[(i + 1) % n]] - a, m = M - a;
            return cross(-pv, nx) >= 0 ? cross(nx, m) >= -1e-12f && cross(m, pv) >= -1e-12f : !(cross(pv, m) > 1e-12f && cross(m, nx) > 1e-12f); };
        if (!inside(best)) for (size_t i = 0; i < n; i++) { vec2 q = pts[ring[i]] - pts[ring[bi]]; if (dot(q, q) < 1e-16f && inside(i)) { best = i; break; } }
        { vec2 q = pts[ring[best]]; bestAng = q.x > M.x + 1e-12f ? fabsf(q.y - M.y) / (q.x - M.x) : 1e29f; bestD = length(q - M); }
        vec2 ta = M, tb = I, tc = Pp; if (cross(tb - ta, tc - ta) < 0) std::swap(tb, tc);
        for (size_t i = 0; i < n; i++) {
            vec2 q = pts[ring[i]];
            if (!inTri(q, ta, tb, tc)) continue;
            float ang = q.x > M.x + 1e-12f ? fabsf(q.y - M.y) / (q.x - M.x) : 1e29f, ds = length(q - M);
            if (!inside(i)) continue;   // a vertex may occur several times after earlier bridges: only one copy faces this hole
            if (ang < bestAng - 1e-7f || (ang < bestAng + 1e-7f && ds < bestD)) { bestAng = ang; bestD = ds; best = i; }
        }
        std::vector<uint32_t> nr(ring.begin(), ring.begin() + best + 1);
        for (size_t k = 0; k <= h.size(); k++) nr.push_back(h[(hi + k) % h.size()]);
        nr.insert(nr.end(), ring.begin() + best, ring.end());
        ring.swap(nr);
    }
    std::vector<uint32_t> out;
    std::vector<uint32_t>& r = ring;
    int guard = 0;
    size_t i = 0;
    while (r.size() > 3 && guard < (int)r.size() * 2 + 8) {
        size_t n = r.size(); i %= n;
        uint32_t a = r[(i + n - 1) % n], b = r[i], c = r[(i + 1) % n];
        vec2 A = pts[a], B = pts[b], C = pts[c];
        float cr = cross(B - A, C - B);
        bool ear = cr > 0;
        if (cr <= 1e-14f && cr >= -1e-14f) { r.erase(r.begin() + i); guard = 0; continue; }
        if (ear) for (size_t k = 0; k < n; k++) {
            uint32_t q = r[k]; if (q == a || q == b || q == c) continue;
            vec2 Q = pts[q];
            if ((Q.x == A.x && Q.y == A.y) || (Q.x == B.x && Q.y == B.y) || (Q.x == C.x && Q.y == C.y)) continue;
            if (inTri(Q, A, B, C)) { ear = false; break; }
        }
        if (ear) { out.insert(out.end(), {a, b, c}); r.erase(r.begin() + i); guard = 0; i++; }
        else { i++; guard++; }
    }
    if (r.size() == 3) out.insert(out.end(), {r[0], r[1], r[2]});
    return out;
}

std::vector<uint32_t> triangulate(const Poly& outer, const std::vector<Poly>& holes, Poly& pts) {
    float want = fabsf(area2(outer)); for (auto& h : holes) want -= fabsf(area2(h));
    std::vector<uint32_t> best; Poly bestP; float bestErr = 1e30f;
    for (int k = 0; k < 10; k++) {
        float a = k * 37.3f; Poly o = movePoly(outer, {0, 0}, a); std::vector<Poly> hs; for (auto& h : holes) hs.push_back(movePoly(h, {0, 0}, a));
        Poly p; auto ix = triangulateOnce(o, hs, p); float got = 0; for (size_t i = 0; i + 2 < ix.size(); i += 3) got += fabsf(cross(p[ix[i + 1]] - p[ix[i]], p[ix[i + 2]] - p[ix[i]]));
        float err = fabsf(got - want); if (err < bestErr) { bestErr = err; best = ix; bestP = k ? movePoly(p, {0, 0}, -a) : p; } if (err <= want * 2e-4f + 1e-10f) break;
    }
    pts = bestP; return best;
}
// ============================================================ 3D paths
Path fillet(const Path& p, float r, int seg, bool closed) {
    Path o; int n = (int)p.size();
    for (int i = 0; i < n; i++) {
        if (!closed && (i == 0 || i == n - 1)) { o.push_back(p[i]); continue; }
        vec3 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
        vec3 u = normalize(a - b), w = normalize(c - b);
        float ca = clampf(dot(u, w), -1, 1), half = acosf(ca) * .5f;
        if (half > PI * .5f - 0.02f) { o.push_back(b); continue; }
        float d = std::min(r / tanf(half), std::min(length(a - b), length(c - b)) * .49f), rr = d * tanf(half);
        vec3 ctr = b + normalize(u + w) * (rr / sinf(half));
        vec3 s = b + u * d - ctr, e = b + w * d - ctr;
        float ang = PI - 2 * half;
        for (int k = 0; k <= seg; k++) {
            float t = (float)k / seg;
            o.push_back(ctr + (s * sinf((1 - t) * ang) + e * sinf(t * ang)) / sinf(ang));
        }
    }
    return o;
}
Path spline(const Path& c, int per, bool closed) {
    Path o; int n = (int)c.size(); if (n < 3 && !closed) return c;
    int segs = closed ? n : n - 1;
    for (int i = 0; i < segs; i++) {
        vec3 p1 = c[i], p2 = c[(i + 1) % n];
        vec3 p0 = closed ? c[(i + n - 1) % n] : (i > 0 ? c[i - 1] : p1 * 2.f - p2);
        vec3 p3 = closed ? c[(i + 2) % n] : (i + 2 < n ? c[i + 2] : p2 * 2.f - p1);
        for (int k = 0; k < per; k++) {
            float t = (float)k / per, t2 = t * t, t3 = t2 * t;
            o.push_back((p1 * 2.f + (p2 - p0) * t + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * t2 + (p1 * 3.f - p0 - p2 * 3.f + p3) * t3) * .5f);
        }
    }
    if (!closed) o.push_back(c.back());
    return o;
}
Path resample(const Path& p, float step, bool closed) {
    Path q = p; if (closed) q.push_back(p[0]);
    float L = 0; for (size_t i = 1; i < q.size(); i++) L += length(q[i] - q[i - 1]);
    int n = std::max(1, (int)(L / step + .5f)); float ds = L / n;
    Path o; o.push_back(q[0]); float acc = 0, next = ds;
    for (size_t i = 1; i < q.size(); i++) {
        float l = length(q[i] - q[i - 1]);
        while (next <= acc + l + 1e-6f && (int)o.size() <= n) { o.push_back(lerp(q[i - 1], q[i], l > 0 ? (next - acc) / l : 0)); next += ds; }
        acc += l;
    }
    if (closed && o.size() > 1) o.pop_back();
    return o;
}

// ============================================================ profiles
Prof prof(const std::vector<vec2>& in, float bevel, bool closed, float creaseDeg, int seg, float wearW) {
    std::vector<vec2> pts;
    for (auto& p : in) if (pts.empty() || length(p - pts.back()) > 1e-7f) pts.push_back(p);
    if (closed && pts.size() > 1 && length(pts.front() - pts.back()) < 1e-7f) pts.pop_back();
    int n = (int)pts.size();
    if (wearW <= 0) wearW = std::max(0.004f, bevel * 3.f);
    Prof o;
    auto nr = [](vec2 d) { d = normalize(d); return v2(d.y, -d.x); };
    float cc = cosf(creaseDeg * DEG);
    for (int i = 0; i < n; i++) {
        bool end = !closed && (i == 0 || i == n - 1);
        if (end) { vec2 d = i == 0 ? pts[1] - pts[0] : pts[n - 1] - pts[n - 2]; o.push_back({pts[i], nr(d), 0, i == 0}); continue; }
        vec2 a = pts[(i + n - 1) % n], b = pts[i], c = pts[(i + 1) % n];
        vec2 d0 = normalize(b - a), d1 = normalize(c - b), n0 = nr(d0), n1 = nr(d1);
        float l0 = length(b - a), l1 = length(c - b);
        if (dot(d0, d1) > cc) { o.push_back({b, normalize(n0 + n1), 0, false}); continue; }
        bool convex = cross(d0, d1) > 0;
        float ang = acosf(clampf(dot(d0, d1), -1, 1)), tn = tanf(ang * .5f);
        float d = std::min(bevel * tn, std::min(l0, l1) * .45f);
        if (bevel <= 0 || d < 1e-7f) {
            o.push_back({b, n0, convex ? 1.f : 0.f, false});
            o.push_back({b, n1, convex ? 1.f : 0.f, true});
            continue;
        }
        float r = d / tn, w0 = std::min(wearW + d, l0 * .48f), w1 = std::min(wearW + d, l1 * .48f);
        vec2 ctr = b - d0 * d - n0 * (convex ? r : -r);
        if (convex && w0 > d * 1.05f) o.push_back({b - d0 * w0, n0, 0, false});
        for (int k = 0; k <= seg; k++) {
            float t = (float)k / seg;
            vec2 nn = normalize(n0 * sinf((1 - t) * ang) + n1 * sinf(t * ang));
            o.push_back({ctr + nn * (convex ? r : -r), nn, convex ? 1.f : 0.f, false});
        }
        if (convex && w1 > d * 1.05f) o.push_back({b + d1 * w1, n1, 0, false});
    }
    if (closed && !o.empty()) { ProfPt f = o[0]; if (f.brk) { /* first point is a hard crease start */ } f.brk = false; o.push_back(f); }
    return o;
}

// ============================================================ Pen
vec3 Pen::nrm(vec3 n) const {
    vec3 a = xf.col(0), b = xf.col(1), c = xf.col(2);
    vec3 r = cross(b, c) * n.x + cross(c, a) * n.y + cross(a, b) * n.z;
    return dot(a, cross(b, c)) < 0 ? -r : r;
}
bool Pen::flipped() const { return dot(xf.col(0), cross(xf.col(1), xf.col(2))) < 0; }
void Pen::triangle(vec3 a, vec3 b, vec3 c) const { vec3 n = cross(b - a, c - a); t(v(a, n, {a.x, a.y}, {0, 0}), v(b, n, {b.x, b.y}, {0, 0}), v(c, n, {c.x, c.y}, {0, 0})); }

void Pen::box(vec3 s, float bev, int seg) const {
    vec3 h = s * .5f;
    bev = std::min(bev, minc(h) * .98f);
    float ew = edgeW > 0 ? edgeW : std::max(0.004f, bev * 2.5f);
    struct K { float o, t, e; };  // offset, tan angle, edge attr
    auto axis = [&](float hh) {
        std::vector<K> k; float hi = hh - bev, w = std::min(ew, hi * .9f);
        for (int i = 0; i <= seg; i++) { float a = 45.f * (1 - (float)i / seg); k.push_back({-hi, -tanf(a * DEG), lerp(.55f, 1.f, a / 45.f)}); }
        if (hi > 1e-5f) { k.push_back({-hi + w, 0, 0}); if (hi - w > 1e-6f) k.push_back({hi - w, 0, 0}); }
        for (int i = seg; i >= 0; i--) { float a = 45.f * (1 - (float)i / seg); k.push_back({hi, tanf(a * DEG), lerp(.55f, 1.f, a / 45.f)}); }
        return k;
    };
    std::vector<K> ax[3] = {axis(h.x), axis(h.y), axis(h.z)};
    for (int f = 0; f < 6; f++) {
        int d = f / 2, u = (d + 1) % 3, w = (d + 2) % 3; float sg = f & 1 ? -1.f : 1.f;
        auto &U = ax[u], &W = ax[w]; int nu = (int)U.size(), nw = (int)W.size();
        uint32_t base = (uint32_t)m->P.size();
        for (int j = 0; j < nw; j++) for (int i = 0; i < nu; i++) {
            vec3 n; n[d] = sg; n[u] = U[i].t; n[w] = W[j].t; n = normalize(n);
            vec3 c; c[d] = sg * (h[d] - bev); c[u] = U[i].o; c[w] = W[j].o;
            vec3 p = c + n * bev;
            v(p, n, {p[u], p[w]}, {std::max(U[i].e, W[j].e), 0});
        }
        for (int j = 0; j + 1 < nw; j++) for (int i = 0; i + 1 < nu; i++) {
            uint32_t a = base + j * nu + i, b = a + 1, c = b + nu, e = a + nu;
            if (sg > 0) q(a, b, c, e); else q(a, e, c, b);
        }
    }
}
static int autoN(float r) { return std::clamp((int)(TAU * r / std::max(0.0012f, 0.35f * sqrtf(r * 0.004f)) ), 12, 96); }

void Pen::latheP(const Prof& P, int n, float a0, float a1) const {
    float rm = 0; for (auto& p : P) rm = std::max(rm, p.p.x);
    if (n <= 0) n = std::max(6, (int)(autoN(rm) * fabsf(a1 - a0) / 360.f + .5f));
    float arc = 0; int prev = -1;
    for (size_t i = 0; i < P.size(); i++) {
        if (i) arc += length(P[i].p - P[i - 1].p);
        uint32_t row = (uint32_t)m->P.size();
        for (int k = 0; k <= n; k++) {
            float a = lerp(a0, a1, (float)k / n) * DEG, c = cosf(a), s = sinf(a);
            v({P[i].p.x * c, P[i].p.x * s, P[i].p.y}, {P[i].n.x * c, P[i].n.x * s, P[i].n.y}, {a * rm, arc}, {P[i].e, 0});
        }
        if (prev >= 0 && !P[i].brk) for (int k = 0; k < n; k++) {
            uint32_t a = prev + k, b = a + 1, c = row + k + 1, d = row + k;
            if (P[i - 1].p.x < 1e-7f) t(a, c, d);
            else if (P[i].p.x < 1e-7f) t(a, b, c + 0);
            else q(a, b, c, d);
        }
        prev = (int)row;
    }
}
void Pen::lathe(const std::vector<vec2>& pts, float bevel, int n, float a0, float a1) const { latheP(prof(pts, bevel, false, 28, 2, edgeW), n, a0, a1); }
void Pen::cyl(float r, float h, float b, int n) const { lathe({{0, -h / 2}, {r, -h / 2}, {r, h / 2}, {0, h / 2}}, b, n); }
void Pen::cone(float r0, float r1, float h, float b, int n) const { lathe({{0, -h / 2}, {r0, -h / 2}, {r1, h / 2}, {0, h / 2}}, b, n); }
void Pen::ring(float ro, float ri, float h, float b, int n) const {
    Prof p = prof({{ri, h / 2}, {ri, -h / 2}, {ro, -h / 2}, {ro, h / 2}}, b, true, 28, 2, edgeW);
    latheP(p, n);
}
void Pen::ellipsoid(vec3 r, int n) const {
    int nv = std::max(4, n / 2);
    uint32_t base = (uint32_t)m->P.size();
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= n; i++) {
        float ph = PI * j / nv - PI * .5f, th = TAU * i / n;
        vec3 d = {cosf(ph) * cosf(th), cosf(ph) * sinf(th), sinf(ph)};
        v(d * r, d / r, {th * r.x, ph * r.z}, {0, 0});
    }
    for (int j = 0; j < nv; j++) for (int i = 0; i < n; i++) {
        uint32_t a = base + j * (n + 1) + i, b = a + 1, c = b + n + 1, d = a + n + 1;
        if (j == 0) t(a, c, d); else if (j == nv - 1) t(a, b, c); else q(a, b, c, d);
    }
}
void Pen::sphere(float r, int n) const { ellipsoid(v3(r), n); }
void Pen::capsule(float r, float h, int n) const {
    std::vector<vec2> p; int k = std::max(3, n / 4); float d = std::max(0.f, h * .5f - r);
    for (int i = 0; i <= k; i++) { float a = PI * .5f * i / k; p.push_back({r * sinf(a), -d - r * cosf(a)}); }
    for (int i = 0; i <= k; i++) { float a = PI * .5f * i / k; p.push_back({r * cosf(a), d + r * sinf(a)}); }
    p.back().x = 0; latheP(prof(p, 0, false, 60), n);
}
void Pen::torus(float R, float r, int nu, int nv) const {
    patch(nu, nv, [=](float u, float w) { float a = u * TAU, b = w * TAU; float q = R + r * cosf(b); return v3(q * cosf(a), q * sinf(a), r * sinf(b)); }, {TAU * R, TAU * r}, true, true);
}
void Pen::patch(int nu, int nv, const std::function<vec3(float, float)>& f, vec2 us, bool wu, bool wv, const std::function<vec2(float, float)>& at) const {
    std::vector<vec3> p((nu + 1) * (nv + 1)), n(p.size(), v3(0));
    auto id = [&](int i, int j) { return j * (nu + 1) + i; };
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) p[id(i, j)] = f((float)i / nu, (float)j / nv);
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) {
        int i0 = i > 0 ? i - 1 : (wu ? nu - 1 : 0), i1 = i < nu ? i + 1 : (wu ? 1 : nu);
        int j0 = j > 0 ? j - 1 : (wv ? nv - 1 : 0), j1 = j < nv ? j + 1 : (wv ? 1 : nv);
        vec3 c = cross(p[id(i1, j)] - p[id(i0, j)], p[id(i, j1)] - p[id(i, j0)]);
        if (length2(c) < 1e-22f) {  // degenerate pole: look one step inside
            int ii = clampf(i, 1, nu - 1), jj = clampf(j, 1, nv - 1);
            c = cross(p[id(ii + 1 > nu ? nu : ii + 1, jj)] - p[id(ii - 1, jj)], p[id(ii, jj + 1 > nv ? nv : jj + 1)] - p[id(ii, jj - 1)]);
        }
        n[id(i, j)] = c;
    }
    uint32_t base = (uint32_t)m->P.size();
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, w = (float)j / nv;
        v(p[id(i, j)], n[id(i, j)], {u * us.x, w * us.y}, at ? at(u, w) : v2(0, 0));
    }
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) q(base + id(i, j), base + id(i + 1, j), base + id(i + 1, j + 1), base + id(i, j + 1));
}
void Pen::face(const Poly& o, const std::vector<Poly>& holes) const {
    Poly pts; auto ix = triangulate(o, holes, pts);
    uint32_t base = (uint32_t)m->P.size();
    for (auto p : pts) v({p.x, p.y, 0}, {0, 0, 1}, p, {0, 0});
    for (size_t i = 0; i + 2 < ix.size(); i += 3) t(base + ix[i], base + ix[i + 1], base + ix[i + 2]);
}
void Pen::plate(const Poly& outIn, float th, float bev, const std::vector<Poly>& holesIn, bool back) const {
    Poly out = outIn; if (area2(out) < 0) std::reverse(out.begin(), out.end());
    std::vector<Poly> holes = holesIn;
    for (auto& h : holes) if (area2(h) > 0) std::reverse(h.begin(), h.end());  // clockwise so "outward" points into the hole
    bev = std::min(bev, th * .49f);
    float ew = edgeW > 0 ? edgeW : std::max(0.004f, bev * 3.f);
    const int seg = bev > 0.003f ? 3 : (bev > 0 ? 1 : 0);
    if (!holes.empty()) {   // keep bevel and wear rings of neighbouring rims from crossing each other
        auto sd = [](vec2 p, vec2 a, vec2 b) { vec2 pa = p - a, ba = b - a; float l = dot(ba, ba), t = l > 0 ? saturate(dot(pa, ba) / l) : 0; return length(pa - ba * t); };
        auto pd = [&](const Poly& a, const Poly& b) { float d = 1e9f; for (auto& p : a) for (size_t i = 0; i < b.size(); i++) d = std::min(d, sd(p, b[i], b[(i + 1) % b.size()])); for (auto& p : b) for (size_t i = 0; i < a.size(); i++) d = std::min(d, sd(p, a[i], a[(i + 1) % a.size()])); return d; };
        float gap = 1e9f; for (size_t i = 0; i < holes.size(); i++) { gap = std::min(gap, pd(holes[i], out)); if (holes.size() < 40) for (size_t j = i + 1; j < holes.size(); j++) gap = std::min(gap, pd(holes[i], holes[j])); }
        bev = std::min(bev, gap * .22f); ew = std::min(ew, std::max(0.f, gap * .46f - bev));
    }
    struct Loop { Poly q; };
    auto inner = [&](const Poly& p, float d) { return offsetPoly(p, -d); };
    float A0 = fabsf(area2(out));
    auto valid = [&](const Poly& p, const Poly& ref) { float a = area2(p), b = area2(ref); if (a * b <= 0) return false;
        for (size_t i = 0; i < p.size(); i++) { vec2 e0 = ref[(i + 1) % ref.size()] - ref[i], e1 = p[(i + 1) % p.size()] - p[i]; if (dot(e0, e1) < 0) return false; } return true; };
    std::vector<Poly> capOut(1), capHole;
    auto side = [&](const Poly& p, bool hole) -> Poly {
        int n = (int)p.size();
        Poly q = inner(p, bev);
        if (bev > 0 && !valid(q, p)) q = inner(p, bev * .3f);
        Poly w = inner(p, bev + ew);
        bool haveW = ew > 1e-5f && valid(w, p) && (hole || fabsf(area2(w)) > 0.15f * A0);
        // rows from front to back: (loop blend, z, normal z)
        struct Row { float k, z, nz, nr, e; };
        std::vector<Row> rows;
        for (int i = 0; i <= seg; i++) { float a = seg ? 90.f * (1 - (float)i / seg) * DEG : 0; rows.push_back({cosf(a), th * .5f - bev + bev * sinf(a), sinf(a), cosf(a), 1.f}); }
        float hw = std::min(ew, (th - 2 * bev) * .45f);
        if (hw > 0.0008f) { rows.push_back({1, th * .5f - bev - hw, 0, 1, 0}); rows.push_back({1, -th * .5f + bev + hw, 0, 1, 0}); }
        for (int i = 0; i <= seg; i++) { float a = seg ? -90.f * ((float)i / seg) * DEG : 0; rows.push_back({cosf(a), -th * .5f + bev + bev * sinf(a), sinf(a), cosf(a), 1.f}); }
        if (!back) while (rows.size() > 2 && rows.back().z < -th * .5f + bev - 1e-7f) rows.pop_back();
        std::vector<vec2> sn(n); for (int i = 0; i < n; i++) { vec2 d = normalize(p[(i + 1) % n] - p[i]); sn[i] = {d.y, -d.x}; }
        float cc = cosf(30 * DEG), arc = 0;
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n; float len = length(p[j] - p[i]);
            if (len < 1e-8f) continue;
            vec2 n0 = dot(sn[(i + n - 1) % n], sn[i]) > cc ? normalize(sn[(i + n - 1) % n] + sn[i]) : sn[i];
            vec2 n1 = dot(sn[i], sn[j]) > cc ? normalize(sn[i] + sn[j]) : sn[i];
            uint32_t b0 = (uint32_t)m->P.size();
            for (auto& r : rows) {
                vec2 a = lerp(q[i], p[i], r.k), b = lerp(q[j], p[j], r.k);
                if (!seg) { a = p[i]; b = p[j]; }
                v({a.x, a.y, r.z}, {n0.x * r.nr, n0.y * r.nr, r.nz}, {arc, r.z}, {r.e, 0});
                v({b.x, b.y, r.z}, {n1.x * r.nr, n1.y * r.nr, r.nz}, {arc + len, r.z}, {r.e, 0});
            }
            for (size_t k = 0; k + 1 < rows.size(); k++) { uint32_t a = b0 + 2 * (uint32_t)k; this->q(a + 2, a + 3, a + 1, a); }
            arc += len;
        }
        if (haveW) for (int s = 0; s < (back ? 2 : 1); s++) {  // wear ring on the faces
            float z = s ? -th * .5f : th * .5f, nz = s ? -1.f : 1.f;
            uint32_t b0 = (uint32_t)m->P.size();
            for (int i = 0; i < n; i++) { v({q[i].x, q[i].y, z}, {0, 0, nz}, q[i], {1, 0}); v({w[i].x, w[i].y, z}, {0, 0, nz}, w[i], {0, 0}); }
            for (int i = 0; i < n; i++) { uint32_t a = b0 + 2 * i, b = b0 + 2 * ((i + 1) % n); if (!s) this->q(a, b, b + 1, a + 1); else this->q(a, a + 1, b + 1, b); }
        }
        return haveW ? w : q;
    };
    Poly co = side(out, false); std::vector<Poly> ch; for (auto& h : holes) ch.push_back(side(h, true));
    at(0, 0, th * .5f).face(co, ch);
    if (back) at(T(0, 0, -th * .5f) * S(1, 1, -1)).face(co, ch);
}

static std::vector<Xf> pathFrames(const Path& p, bool closed, vec3 up, std::vector<float>& ms) {
    int n = (int)p.size(); std::vector<Xf> f(n); ms.assign(n, 1.f);
    std::vector<vec3> tg(n);
    for (int i = 0; i < n; i++) {
        vec3 a = i > 0 ? p[i - 1] : (closed ? p[n - 1] : p[0]), c = i < n - 1 ? p[i + 1] : (closed ? p[0] : p[n - 1]);
        vec3 d0 = normalize(p[i] - a), d1 = normalize(c - p[i]);
        if (!closed && i == 0) d0 = d1;
        if (!closed && i == n - 1) d1 = d0;
        tg[i] = normalize(d0 + d1);
        ms[i] = 1.f / std::max(0.35f, dot(tg[i], d1));
    }
    bool pt = length2(up) < 1e-9f;
    vec3 u = up;
    if (pt) { u = fabsf(tg[0].z) < 0.9f ? v3(0, 0, 1) : v3(1, 0, 0); u = normalize(u - tg[0] * dot(u, tg[0])); }
    for (int i = 0; i < n; i++) {
        if (pt) { if (i) { vec3 ax = cross(tg[i - 1], tg[i]); float s = length(ax); if (s > 1e-7f) u = Raxis(ax, asinf(clampf(s, -1, 1)) / DEG).dir(u); } u = normalize(u - tg[i] * dot(u, tg[i])); }
        vec3 uu = pt ? u : normalize(up - tg[i] * dot(up, tg[i]));
        f[i] = xf_cols(cross(tg[i], uu), uu, tg[i], p[i]);  // x = side, y = up, z = forward
    }
    if (pt && closed) {  // distribute the closing twist
        vec3 ue = f[n - 1].col(1); vec3 ax = cross(tg[n - 1], tg[0]); float s = length(ax);
        if (s > 1e-7f) ue = Raxis(ax, asinf(clampf(s, -1, 1)) / DEG).dir(ue);
        float tw = atan2f(dot(cross(ue, f[0].col(1)), tg[0]), dot(ue, f[0].col(1)));
        for (int i = 0; i < n; i++) f[i] = f[i] * Rz(tw / DEG * i / n);
    }
    return f;
}
void Pen::sweep(const Path& path, const Prof& P, bool closed, vec3 up, bool caps, const std::function<float(float)>& sc) const {
    int n = (int)path.size(); if (n < 2) return;
    std::vector<float> ms; auto F = pathFrames(path, closed, up, ms);
    float L = 0; std::vector<float> arc(n + 1, 0); for (int i = 1; i <= n; i++) { if (i < n || closed) L += length(path[i % n] - path[i - 1]); arc[i] = L; }
    int rows = closed ? n + 1 : n, np = (int)P.size();
    std::vector<float> pa(np, 0); for (int k = 1; k < np; k++) pa[k] = pa[k - 1] + length(P[k].p - P[k - 1].p);
    uint32_t base = (uint32_t)m->P.size();
    for (int i = 0; i < rows; i++) {
        const Xf& f = F[i % n]; float s = sc ? sc(L > 0 ? arc[i] / L : 0) : 1.f;
        vec3 bend = v3(0); // miter: stretch along the bend direction
        if (ms[i % n] > 1.0005f) { vec3 a = path[(i % n + n - 1) % n], c = path[(i % n + 1) % n]; vec3 b = normalize(a - path[i % n]) + normalize(c - path[i % n]); bend = normalize(b - f.col(2) * dot(b, f.col(2))); }
        for (int k = 0; k < np; k++) {
            vec3 o = f.col(0) * (P[k].p.x * s) + f.col(1) * (P[k].p.y * s);
            if (ms[i % n] > 1.0005f) o += bend * (dot(o, bend) * (ms[i % n] - 1.f));
            v(f.pos() + o, f.col(0) * P[k].n.x + f.col(1) * P[k].n.y, {arc[i], pa[k]}, {P[k].e, 0});
        }
    }
    for (int i = 0; i + 1 < rows; i++) for (int k = 0; k + 1 < np; k++) {
        if (P[k + 1].brk) continue;
        uint32_t a = base + i * np + k, b = a + 1, c = b + np, d = a + np;
        q(a, b, c, d);
    }
    if (!closed && caps) {
        Poly pl; for (auto& pp : P) if (pl.empty() || length(pl.back() - pp.p) > 1e-7f) pl.push_back(pp.p);
        if (pl.size() > 2 && length(pl.front() - pl.back()) < 1e-6f) pl.pop_back();
        if (pl.size() > 2 && area2(pl) > 0) {
            float s0 = sc ? sc(0) : 1.f, s1 = sc ? sc(1) : 1.f;
            at(F[n - 1] * S(s1, s1, 1)).face(pl);
            at(F[0] * S(s0, s0, -1)).face(pl);
        }
    }
}
void Pen::tube(const Path& path, float r, int n, bool closed, bool caps) const {
    Prof p; for (int i = 0; i <= n; i++) { float a = TAU * i / n; vec2 d = {cosf(a), sinf(a)}; p.push_back({d * r, d, 0, false}); }
    sweep(path, p, closed, {0, 0, 0}, caps);
}
void Pen::rod(vec3 a, vec3 b, float r, int n, float bevel) const { vec3 d = b - a; at(frame((a + b) * .5f, d)).cyl(r, length(d), bevel, n); }
void Pen::bar(vec3 a, vec3 b, float w, float h, float bevel, vec3 up) const { vec3 d = b - a; at(frame((a + b) * .5f, d, up)).box({w, h, length(d)}, bevel); }

float Pen::text(const std::string& s, float cap, int align, float weight, float spacing, float lift) const {
    float W = textWidth(s, spacing) * cap, x0 = align < 0 ? 0 : (align == 0 ? -W * .5f : -W);
    auto raw = textStrokes(s, spacing); std::vector<std::vector<vec2>> st;
    float hw = weight * .5f * cap;
    for (auto& pl : raw) {   // sharp corners (N, M, V, Z...) become separate strokes with a round join, so no mitre spikes
        std::vector<vec2> cur; size_t n = pl.size(); bool ring = n > 2 && length(pl[0] - pl[n - 1]) < 1e-3f;
        for (size_t i = 0; i < n; i++) {
            cur.push_back(pl[i]); if (i == 0 || i + 1 >= n) continue; vec2 a = normalize(pl[i] - pl[i - 1]), b = normalize(pl[i + 1] - pl[i]);
            if (dot(a, b) < .55f) { st.push_back(cur); cur = {pl[i]}; at(0, 0, lift).face(circle(hw, 14, v2(x0 + pl[i].x * cap, (pl[i].y - .5f) * cap))); }
        }
        (void)ring; if (cur.size() > 1 || n == 1) st.push_back(cur);
    }
    auto isEnd = [&](vec2 q) { for (auto& r : raw) if (length(r.front() - q) < 1e-5f || length(r.back() - q) < 1e-5f) return true; return false; };
    for (auto& pl : st) {
        int n = (int)pl.size();
        if (n == 1) { Poly c = circle(hw * 1.15f, 10, v2(x0 + pl[0].x * cap, (pl[0].y - .5f) * cap)); at(0, 0, lift).face(c); continue; }
        std::vector<vec2> p; for (auto q : pl) p.push_back({x0 + q.x * cap, (q.y - .5f) * cap});
        bool closed = n > 2 && length(p[0] - p[n - 1]) < cap * 1e-3f; if (closed) { p.pop_back(); n--; }
        uint32_t base = (uint32_t)m->P.size();
        for (int i = 0; i < n; i++) {
            vec2 a = i > 0 ? p[i - 1] : (closed ? p[n - 1] : p[0] * 2.f - p[1]), c = i < n - 1 ? p[i + 1] : (closed ? p[0] : p[n - 1] * 2.f - p[n - 2]);
            vec2 o = miter(a, p[i], c) * hw, e = {0, 0};
            if (!closed && i == 0) e = normalize(p[0] - p[1]) * hw * (isEnd(pl.front()) ? .8f : 0.f);
            if (!closed && i == n - 1) e = normalize(p[n - 1] - p[n - 2]) * hw * (isEnd(pl.back()) ? .8f : 0.f);
            vec2 r = p[i] + o + e, l = p[i] - o + e;
            v({r.x, r.y, lift}, {0, 0, 1}, r, {1, 0}); v({l.x, l.y, lift}, {0, 0, 1}, l, {1, 1});
        }
        for (int i = 0; i + 1 < n + (closed ? 1 : 0); i++) { uint32_t a = base + 2 * i, b = base + 2 * ((i + 1) % n); q(a, b, b + 1, a + 1); }
    }
    return W;
}
void Pen::textCyl(const std::string& s, float cap, float R, int align, float weight, float spacing, float lift) const {
    Mesh tmp; Pen p{&tmp, {}, mat}; p.text(s, cap, align, weight, spacing, 0);
    // subdivide long triangles along x so the bend stays smooth
    float maxd = std::max(0.02f, R * 0.06f);
    for (int it = 0; it < 6; it++) {
        bool any = false; size_t nt = tmp.M.size();
        for (size_t t = 0; t < nt; t++) {
            uint32_t i[3] = {tmp.I[3 * t], tmp.I[3 * t + 1], tmp.I[3 * t + 2]}; int e = 0; float best = 0;
            for (int k = 0; k < 3; k++) { float d = fabsf(tmp.P[i[k]].x - tmp.P[i[(k + 1) % 3]].x); if (d > best) { best = d; e = k; } }
            if (best < maxd) continue;
            any = true; uint32_t a = i[e], b = i[(e + 1) % 3], c = i[(e + 2) % 3];
            uint32_t mm = tmp.vert((tmp.P[a] + tmp.P[b]) * .5f, tmp.N[a], (tmp.UV[a] + tmp.UV[b]) * .5f, (tmp.A[a] + tmp.A[b]) * .5f);
            tmp.I[3 * t] = a; tmp.I[3 * t + 1] = mm; tmp.I[3 * t + 2] = c; tmp.tri(mm, b, c, tmp.M[t]);
        }
        if (!any) break;
    }
    for (size_t i = 0; i < tmp.P.size(); i++) { vec3 q = tmp.P[i]; float a = q.x / R, r = R + lift; tmp.P[i] = {r * sinf(a), q.y, r * cosf(a) - R}; tmp.N[i] = {sinf(a), 0, cosf(a)}; }
    m->append(tmp, xf);
}

// ============================================================ SDF meshing (surface nets, vertices projected onto the surface)
void sdfMesh(Mesh& out, const Xf& xf, vec3 lo, vec3 hi, float cell, const std::function<float(vec3)>& f, const std::function<SdfAttr(vec3, vec3)>& attr, float lip) {
    const int B = 12;  // cells per block
    int bx = (int)ceilf((hi.x - lo.x) / (cell * B)), by = (int)ceilf((hi.y - lo.y) / (cell * B)), bz = (int)ceilf((hi.z - lo.z) / (cell * B));
    int nb = bx * by * bz;
    struct BV { ivec3 c; vec3 p; };
    struct Block { std::vector<BV> v; std::vector<std::array<ivec3, 4>> quads; };
    std::vector<Block> blocks(nb);
    float half = cell * B * .5f, rad = half * 1.7321f * 1.12f;
    parallelFor(nb, [&](int b) {
        int ix = b % bx, iy = (b / bx) % by, iz = b / (bx * by);
        vec3 o = lo + v3((float)ix, (float)iy, (float)iz) * (cell * B);
        if (fabsf(f(o + v3(half))) > rad * lip) return;
        const int M = B + 2;  // samples -1..B+... we need cells 0..B-1 plus neighbours for quads handled via global coords
        std::vector<float> g((M) * (M) * (M));
        auto G = [&](int i, int j, int k) -> float& { return g[(k * M + j) * M + i]; };
        for (int k = 0; k < M; k++) for (int j = 0; j < M; j++) for (int i = 0; i < M; i++) G(i, j, k) = f(o + v3((float)i, (float)j, (float)k) * cell);
        Block& bl = blocks[b];
        for (int k = 0; k < B; k++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) {
            float c[8]; int s = 0;
            for (int q = 0; q < 8; q++) { c[q] = G(i + (q & 1), j + ((q >> 1) & 1), k + (q >> 2)); s |= (c[q] < 0) << q; }
            ivec3 gc = {ix * B + i, iy * B + j, iz * B + k};
            if (s != 0 && s != 255) {
                vec3 sum = v3(0); int cnt = 0;
                static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
                for (auto& e : E) if ((c[e[0]] < 0) != (c[e[1]] < 0)) {
                    float t = c[e[0]] / (c[e[0]] - c[e[1]]);
                    vec3 a = v3((float)(e[0] & 1), (float)((e[0] >> 1) & 1), (float)(e[0] >> 2)), d = v3((float)(e[1] & 1), (float)((e[1] >> 1) & 1), (float)(e[1] >> 2));
                    sum += lerp(a, d, t); cnt++;
                }
                vec3 p = o + (v3((float)i, (float)j, (float)k) + sum / (float)cnt) * cell;
                float h = cell * .25f;
                for (int it = 0; it < 2; it++) {
                    float v0 = f(p); vec3 gr = v3(f(p + v3(h, 0, 0)) - f(p - v3(h, 0, 0)), f(p + v3(0, h, 0)) - f(p - v3(0, h, 0)), f(p + v3(0, 0, h)) - f(p - v3(0, 0, h))) / (2 * h);
                    float l2 = length2(gr); if (l2 > 1e-6f) { vec3 st = gr * (v0 / l2); float sl = length(st); if (sl > cell * .5f) st = st * (cell * .5f / sl); p = p - st; }
                }
                bl.v.push_back({gc, p});
            }
            // quads for the 3 edges starting at this cell's min corner
            bool in0 = G(i, j, k) < 0;
            auto Q = [&](ivec3 a, ivec3 b2, ivec3 c2, ivec3 d, bool flip) { if (flip) bl.quads.push_back({a, d, c2, b2}); else bl.quads.push_back({a, b2, c2, d}); };
            auto C = [&](int dx, int dy, int dz) { return ivec3{gc.x - dx, gc.y - dy, gc.z - dz}; };
            if (in0 != (G(i + 1, j, k) < 0)) Q(C(0, 1, 1), C(0, 0, 1), C(0, 0, 0), C(0, 1, 0), !in0);
            if (in0 != (G(i, j + 1, k) < 0)) Q(C(1, 0, 1), C(1, 0, 0), C(0, 0, 0), C(0, 0, 1), !in0);
            if (in0 != (G(i, j, k + 1) < 0)) Q(C(1, 1, 0), C(0, 1, 0), C(0, 0, 0), C(1, 0, 0), !in0);
        }
    });
    std::unordered_map<uint64_t, uint32_t> map; size_t nv = 0; for (auto& b : blocks) nv += b.v.size(); map.reserve(nv * 2);
    auto key = [](ivec3 c) { return (uint64_t)(uint32_t)(c.x + 1) | ((uint64_t)(uint32_t)(c.y + 1) << 21) | ((uint64_t)(uint32_t)(c.z + 1) << 42); };
    std::vector<vec3> P; P.reserve(nv);
    for (auto& b : blocks) for (auto& q : b.v) { map[key(q.c)] = (uint32_t)P.size(); P.push_back(q.p); }
    std::vector<vec3> N(P.size()); std::vector<SdfAttr> A(P.size());
    parallelFor((int)(P.size() / 1024 + 1), [&](int b) {
        size_t e = std::min(P.size(), (size_t)(b + 1) * 1024); float h = cell * .6f;
        for (size_t i = (size_t)b * 1024; i < e; i++) {
            vec3 p = P[i];
            N[i] = normalize(v3(f(p + v3(h, 0, 0)) - f(p - v3(h, 0, 0)), f(p + v3(0, h, 0)) - f(p - v3(0, h, 0)), f(p + v3(0, 0, h)) - f(p - v3(0, 0, h))));
            A[i] = attr(p, N[i]);
        }
    });
    Pen pen{&out, xf, 0}; uint32_t base = (uint32_t)out.P.size();
    for (size_t i = 0; i < P.size(); i++) pen.v(P[i], N[i], A[i].uv, A[i].a);
    for (auto& b : blocks) for (auto& q : b.quads) {
        uint32_t id[4]; bool ok = true;
        for (int k = 0; k < 4; k++) { auto it = map.find(key(q[k])); if (it == map.end()) { ok = false; break; } id[k] = it->second; }
        if (!ok) continue;
        pen.mat = A[id[0]].mat;
        // split along the shorter diagonal
        if (length2(P[id[0]] - P[id[2]]) <= length2(P[id[1]] - P[id[3]])) pen.q(base + id[0], base + id[1], base + id[2], base + id[3]);
        else pen.q(base + id[1], base + id[2], base + id[3], base + id[0]);
    }
}
