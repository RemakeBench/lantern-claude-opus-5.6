// Triangle meshes and the modelling pen ("Pen") every asset is drawn with.
//
// Conventions: metres, right-handed, +Z is "out of the face" for plates/text/panels and the axis of
// cylinders/lathes. Triangles wind counter-clockwise seen from outside.
// Per-vertex attributes that drive the wear shaders:
//   A.x "edge"  1 on convex (bevelled) edges falling to 0 a few mm in -> paint chips there
//   A.y "mask"  free per-material mask (glove pads, leaf veins, foil seams, ...)
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "math.h"

using Poly = std::vector<vec2>;    // closed 2D polygon, counter-clockwise, last point != first
using Path = std::vector<vec3>;

struct Mesh {
    std::string name;
    std::vector<vec3> P, N;
    std::vector<vec2> UV, A;
    std::vector<uint32_t> I;       // 3 per triangle
    std::vector<uint16_t> M;       // material id per triangle
    uint32_t vert(vec3 p, vec3 n, vec2 uv = {0, 0}, vec2 a = {0, 0}) {
        P.push_back(p); N.push_back(n); UV.push_back(uv); A.push_back(a);
        return (uint32_t)P.size() - 1;
    }
    void tri(uint32_t a, uint32_t b, uint32_t c, int mat) { I.push_back(a); I.push_back(b); I.push_back(c); M.push_back((uint16_t)mat); }
    void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d, int mat) { tri(a, b, c, mat); tri(a, c, d, mat); }
    void append(const Mesh& o, const Xf& x, int matOverride = -1);
    size_t tris() const { return M.size(); }
    void bounds(vec3& lo, vec3& hi) const;
    void displace(const std::function<vec3(vec3 p, vec3 n, vec2 uv)>& f);  // moves vertices, then recomputes normals (smooth, welded)
    void renormal(float creaseDeg = 40.f);                                  // welded smooth normals with creases
};

// A processed 2D profile (for lathe/sweep): corners rounded, normals and edge-wear attribute known.
struct ProfPt { vec2 p, n; float e; bool brk; };  // brk: starts a new strip (hard crease)
using Prof = std::vector<ProfPt>;
// Travel direction d has its outward normal on the right: n = (d.y, -d.x). So a CCW closed polygon and a lathe
// profile walked from the bottom of the axis, outward, up, and back to the axis both face outward.
Prof prof(const std::vector<vec2>& pts, float bevel, bool closed, float creaseDeg = 28.f, int seg = 2, float wearW = 0.f);

// ---- 2D/3D path helpers
Poly rrect(float w, float h, float r, int seg = 5);         // rounded rectangle centred at 0
Poly circle(float r, int n = 32, vec2 c = {0, 0});
Poly ngon(float r, int n, float rotDeg = 0);                // r = circumradius
Poly chamferRect(float w, float h, float c);                // rectangle with 45 deg cut corners
Poly slot(float len, float w, int seg = 6);                 // stadium, long axis X, total length len
Poly offsetPoly(const Poly& p, float d);                    // d>0 grows
Poly movePoly(Poly p, vec2 d, float rotDeg = 0);
Path fillet(const Path& p, float r, int seg = 6, bool closed = false);   // round the corners of a polyline
Path spline(const Path& ctrl, int perSeg = 10, bool closed = false);     // Catmull-Rom
Path resample(const Path& p, float step, bool closed = false);
Path to3(const Poly& p, float z = 0);                        // polygon in XY plane as closed path
std::vector<uint32_t> triangulate(const Poly& outer, const std::vector<Poly>& holes, Poly& outPts);

struct Pen {
    Mesh* m = nullptr;
    Xf xf{};
    int mat = 0;
    float edgeW = 0.f;      // width of the edge-wear falloff in metres (0 = auto from bevel)

    Pen at(const Xf& x) const { Pen p = *this; p.xf = xf * x; return p; }
    Pen at(float x, float y, float z) const { return at(T(x, y, z)); }
    Pen mt(int id) const { Pen p = *this; p.mat = id; return p; }

    // ---- solids (all centred at the origin unless noted)
    void box(vec3 size, float bevel = 0.002f, int seg = 1) const;
    void box(float x, float y, float z, float bevel = 0.002f, int seg = 1) const { box(v3(x, y, z), bevel, seg); }
    void cyl(float r, float h, float bevel = 0.001f, int n = 0) const;                    // axis Z
    void ring(float rOut, float rIn, float h, float bevel = 0.001f, int n = 0) const;     // pipe section / washer
    void cone(float r0, float r1, float h, float bevel = 0.001f, int n = 0) const;        // r0 at -h/2, r1 at +h/2
    void sphere(float r, int n = 24) const;
    void ellipsoid(vec3 r, int n = 24) const;
    void capsule(float r, float h, int n = 16) const;                                     // total length h, axis Z
    void torus(float R, float r, int nu = 48, int nv = 12) const;                         // axis Z
    // profile points are (radius, z); walk bottom->outside->top for an outward-facing surface
    void lathe(const std::vector<vec2>& pts, float bevel = 0.001f, int n = 0, float a0 = 0, float a1 = 360) const;
    void latheP(const Prof& p, int n = 0, float a0 = 0, float a1 = 360) const;
    // Extruded polygon with bevelled rims. Lies in XY, thickness along Z, centred on z=0. Holes are CCW polygons too.
    void plate(const Poly& outline, float thick, float bevel = 0.001f, const std::vector<Poly>& holes = {}, bool back = true) const;
    void face(const Poly& outline, const std::vector<Poly>& holes = {}) const;            // flat single-sided polygon at z=0
    // ---- sweeps
    // profile is CCW in the (side, up) plane of the path; `up` fixes the frame (0 = parallel transport)
    void sweep(const Path& path, const Prof& profile, bool closedPath = false, vec3 up = {0, 0, 0}, bool caps = true,
               const std::function<float(float)>& scale = nullptr) const;
    void tube(const Path& path, float r, int n = 10, bool closed = false, bool caps = true) const;
    void rod(vec3 a, vec3 b, float r, int n = 10, float bevel = 0.f) const;               // straight strut
    void bar(vec3 a, vec3 b, float w, float h, float bevel = 0.001f, vec3 up = {0, 0, 1}) const;  // rectangular strut
    // ---- surfaces: f(u,v) u,v in [0,1]; du x dv is the outside. wrapU welds normals at u=0/1
    void patch(int nu, int nv, const std::function<vec3(float, float)>& f, vec2 uvScale = {1, 1}, bool wrapU = false, bool wrapV = false,
               const std::function<vec2(float, float)>& attr = nullptr) const;
    // ---- raw
    void mesh(const Mesh& o, int matOverride = -1) const { m->append(o, xf, matOverride); }
    void triangle(vec3 a, vec3 b, vec3 c) const;
    // ---- text: vector stroke font laid in XY facing +Z. align -1 left, 0 centre, 1 right. y=0 is the middle of the capitals.
    // Returns the width. weight = stroke width / cap height.
    float text(const std::string& s, float cap, int align = 0, float weight = 0.15f, float spacing = 1.f, float lift = 0.0004f) const;
    // text laid on a cylinder of radius R whose axis is local Y (use for hull stencils). Local +Z is outward at the text centre.
    void textCyl(const std::string& s, float cap, float R, int align = 0, float weight = 0.15f, float spacing = 1.f, float lift = 0.002f) const;

    uint32_t v(vec3 p, vec3 n, vec2 uv, vec2 a) const { return m->vert(xf.pt(p), normalize(nrm(n)), uv, a); }
    vec3 nrm(vec3 n) const;   // normal transform (handles mirrored / non-uniform scale)
    bool flipped() const;     // true if xf mirrors
    void q(uint32_t a, uint32_t b, uint32_t c, uint32_t d) const { if (flipped()) m->quad(a, d, c, b, mat); else m->quad(a, b, c, d, mat); }
    void t(uint32_t a, uint32_t b, uint32_t c) const { if (flipped()) m->tri(a, c, b, mat); else m->tri(a, b, c, mat); }
};

// ---- implicit surfaces: meshed with (projected) surface nets on sparse blocks, multithreaded.
struct SdfAttr { vec2 uv; vec2 a; int mat; };
void sdfMesh(Mesh& out, const Xf& xf, vec3 lo, vec3 hi, float cell, const std::function<float(vec3)>& f,
             const std::function<SdfAttr(vec3 p, vec3 n)>& attr, float lipschitz = 1.3f);
// SDF toolbox
HD float sdSphere(vec3 p, float r) { return length(p) - r; }
HD float sdCapsule(vec3 p, vec3 a, vec3 b, float r) { vec3 pa = p - a, ba = b - a; float h = saturate(dot(pa, ba) / dot(ba, ba)); return length(pa - ba * h) - r; }
HD float sdRoundCone(vec3 p, vec3 a, vec3 b, float r1, float r2) {
    vec3 ba = b - a; float l2 = dot(ba, ba), rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1.f / l2;
    vec3 pa = p - a; float y = dot(pa, ba), z = y - l2; vec3 q = pa * l2 - ba * y; float x2 = dot(q, q);
    float y2 = y * y * l2, z2 = z * z * l2, k = signf(rr) * rr * rr * x2;
    if (signf(z) * a2 * z2 > k) return sqrtf(x2 + z2) * il2 - r2;
    if (signf(y) * a2 * y2 < k) return sqrtf(x2 + y2) * il2 - r1;
    return (sqrtf(x2 * a2 * il2) + y * rr) * il2 - r1;
}
HD float sdBox(vec3 p, vec3 h, float r = 0) { vec3 q = vabs(p) - h + v3(r); return length(vmax(q, v3(0))) + fminf2(maxc(q), 0.f) - r; }
HD float sdCyl(vec3 p, float r, float h, float rd = 0) { vec2 d = v2(sqrtf(p.x * p.x + p.y * p.y) - r + rd, fabsf(p.z) - h * .5f + rd); return fminf2(fmaxf2(d.x, d.y), 0.f) + length(v2(fmaxf2(d.x, 0), fmaxf2(d.y, 0))) - rd; }
HD float sdEllipsoid(vec3 p, vec3 r) { float k0 = length(p / r), k1 = length(p / (r * r)); return k1 > 0 ? k0 * (k0 - 1.f) / k1 : -minc(r); }
HD float smin(float a, float b, float k) { float h = fmaxf2(k - fabsf(a - b), 0.f) / k; return fminf2(a, b) - h * h * k * 0.25f; }
HD float smax(float a, float b, float k) { return -smin(-a, -b, k); }

void parallelFor(int n, const std::function<void(int)>& f);   // simple thread pool loop
extern int g_threads;                                          // 0 = hardware
