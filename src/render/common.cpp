#include <algorithm>
#include "../core/font.h"
#include "backend.h"
#include "shade.h"
float lightPower(const Light& l) {
    float k = lum(l.L);
    if (l.type == LT_RECT) return k * 4 * length(cross(l.u, l.v)) * ((l.flags & LF_PORTAL) ? 2.f : 1.f);
    if (l.type == LT_DISK) return k * PI * l.radius * l.radius;
    if (l.type == LT_SPHERE) return k * PI * l.radius * l.radius;
    if (l.type == LT_TUBE) return k * 4 * length(l.u) * l.radius;
    return k;
}
void packMesh(const Mesh& m, std::vector<VAttr>& v) {
    v.resize(m.P.size());
    for (size_t i = 0; i < m.P.size(); i++) {
        auto q = [](float x) { return (uint32_t)(saturate(x) * 65535.f + .5f); };
        v[i] = {octEncode(m.N[i]), m.UV[i].x, m.UV[i].y, q(m.A[i].x) | (q(m.A[i].y) << 16)};
    }
}
bool instHidden(const Scene& sc, size_t i) { const Inst& m = sc.inst[i]; return m.follow >= 0 ? sc.inst[m.follow].hidden : m.hidden; }
void buildInstances(const Scene& sc, std::vector<InstGPU>& out) {
    out.resize(sc.inst.size());
    for (size_t i = 0; i < out.size(); i++) {
        const Inst& me = sc.inst[i]; const Inst& s = me.follow >= 0 ? sc.inst[me.follow] : me; InstGPU& d = out[i];
        d.o2w = s.xf; d.w2o = inverse(s.xf); d.mesh = me.mesh; d.light = me.light; d.seed = s.seed; d.emit = s.emit; d.tint = s.tint;
        d.scale = length(s.xf.col(0)); d.id = (uint32_t)i; d.matOverride = me.mat;
    }
}
void fillParams(Params& P, const Scene& sc, const RenderOpts& o) {
    P = Params{};
    P.w = o.w; P.h = o.h; P.sppTotal = o.spp; P.maxDepth = sc.maxDepth; P.clay = o.clay; P.frame = o.frame;
    P.clampIndirect = sc.clampIndirect; P.ambient = sc.ambient; P.sunDir = normalize(sc.sunDir); P.sunCos = cosf(sc.sunSize * DEG); P.sunL = sc.sunL; P.sunVol = sc.sunVol; P.sunGobo = sc.sunGobo; P.beamO = sc.beamO; P.beamStep = sc.beamStep; P.beamR = sc.beamR; P.beamK = sc.beamK; P.wetO = sc.wetO; P.wetD = sc.wetD; P.wetR = sc.wetR;
    P.earth = sc.earth; P.earth.sun = P.sunDir; if (maxc(P.earth.sunL) <= 0) P.earth.sunL = sc.sunL; P.earth.expo = sc.exposure; P.med = sc.med; P.nLights = (int)sc.lights.size(); P.nMats = (int)sc.mats.size();
}
void overlayTitle(const Scene& sc, int w, int h, std::vector<uint8_t>& rgb) {
    if (sc.title > 0) {
        auto draw = [&](const std::string& s, float cap, float cx, float cy, float weight, float sp, float alpha) {
            float W = textWidth(s, sp) * cap, x0 = cx - W * .5f, hw = weight * cap * .5f;
            struct Seg { vec2 a, b; }; std::vector<Seg> segs;
            for (auto& pl : textStrokes(s, sp)) { if (pl.size() == 1) segs.push_back({{x0 + pl[0].x * cap, cy - pl[0].y * cap}, {x0 + pl[0].x * cap, cy - pl[0].y * cap}}); for (size_t i = 0; i + 1 < pl.size(); i++) segs.push_back({{x0 + pl[i].x * cap, cy - pl[i].y * cap}, {x0 + pl[i + 1].x * cap, cy - pl[i + 1].y * cap}}); }
            int ya = std::max(0, (int)(cy - cap * 1.3f)), yb = std::min(h, (int)(cy + cap * .5f)), xa = std::max(0, (int)(x0 - cap)), xb = std::min(w, (int)(x0 + W + cap));
            parallelFor(yb - ya, [&](int r) { int y = ya + r; for (int x = xa; x < xb; x++) { float d = 1e9f; vec2 p = {x + .5f, y + .5f}; for (auto& g : segs) { vec2 pa = p - g.a, ba = g.b - g.a; float l = dot(ba, ba), t = l > 0 ? saturate(dot(pa, ba) / l) : 0; d = std::min(d, length(pa - ba * t)); }
                float a = saturate(hw - d + .5f) * alpha; if (a <= 0) continue; for (int c = 0; c < 3; c++) { uint8_t& q = rgb[3 * ((size_t)y * w + x) + c]; q = (uint8_t)(q + (244 - q) * a); } } });
        };
        draw("LANTERN", h * .062f, w * .5f, h * .845f, .055f, 4.2f, sc.title); draw("rendered in C++", h * .0165f, w * .5f, h * .90f, .085f, 1.7f, sc.title * .85f);
    }
    if (sc.fade < 1) for (auto& q : rgb) q = (uint8_t)(q * sc.fade + .5f);
}
