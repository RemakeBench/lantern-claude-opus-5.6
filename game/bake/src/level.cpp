#include "level.h"
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
[[noreturn]] static void die(const char* f, ...) { va_list a; va_start(a, f); fprintf(stderr, "level error: "); vfprintf(stderr, f, a); fprintf(stderr, "\n"); exit(3); }
struct Js {   // minimal JSON value
    enum K { NUL, BOOL, NUM, STR, ARR, OBJ } k = NUL; double n = 0; std::string s; std::vector<Js> a; std::vector<std::pair<std::string, Js>> o;
    const Js* get(const char* key) const { for (auto& p : o) if (p.first == key) return p.second.k == NUL ? nullptr : &p.second; return nullptr; }
};
struct Parser {
    const char *b, *p, *e; [[noreturn]] void bad(const char* m) { int line = 1; for (const char* q = b; q < p; q++) line += *q == '\n'; die("level.json line %d: %s", line, m); }
    void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
    std::string str() { std::string r; p++; while (p < e && *p != '"') { if (*p == '\\') { p++; if (p >= e) break; char c = *p++; if (c == 'n') r += '\n'; else if (c == 't') r += '\t'; else if (c == 'u') { p += 4; r += '?'; } else r += c; } else r += *p++; } if (p >= e) bad("open string"); p++; return r; }
    Js val(int depth = 0) {
        ws(); Js v; if (p >= e || depth > 60) bad("unexpected end"); char c = *p;
        if (c == '{') { v.k = Js::OBJ; p++; ws(); if (*p == '}') { p++; return v; } for (;;) { ws(); if (p >= e || *p != '"') bad("key expected"); std::string k = str(); ws(); if (p >= e || *p != ':') bad("':' expected"); p++; v.o.emplace_back(k, val(depth + 1)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; return v; } bad("',' or '}' expected"); } }
        if (c == '[') { v.k = Js::ARR; p++; ws(); if (*p == ']') { p++; return v; } for (;;) { v.a.push_back(val(depth + 1)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; return v; } bad("',' or ']' expected"); } }
        if (c == '"') { v.k = Js::STR; v.s = str(); return v; }
        if (!strncmp(p, "true", 4)) { v.k = Js::BOOL; v.n = 1; p += 4; return v; } if (!strncmp(p, "false", 5)) { v.k = Js::BOOL; p += 5; return v; } if (!strncmp(p, "null", 4)) { p += 4; return v; }
        char* q; v.n = strtod(p, &q); if (q == p) bad("value expected"); v.k = Js::NUM; p = q; return v;
    }
};
static const Js* any(const Js& o, std::initializer_list<const char*> keys) { for (auto k : keys) if (auto* v = o.get(k)) return v; return nullptr; }
static float num(const Js& o, std::initializer_list<const char*> k, float d) { auto* v = any(o, k); return v ? (float)v->n : d; }
static bool flag(const Js& o, const char* k, bool d = false) { auto* v = o.get(k); return v ? v->n != 0 : d; }
static vec3 vec(const Js* v, const char* what) { if (!v || v->k != Js::ARR || v->a.size() < 3) die("%s: three numbers expected", what); return v3((float)v->a[0].n, (float)v->a[1].n, (float)v->a[2].n); }
static float power(const BLight& l) { float k = lum(l.L); if (l.type == BL_RECT) return k * 4 * length(cross(l.u, l.v)); if (l.type == BL_SPHERE) return k * PI * l.radius * l.radius; if (l.type == BL_TUBE) return k * 4 * length(l.u) * l.radius; return k; }

void Level::load(const std::string& dir) {
    std::ifstream f(dir + "/level.json", std::ios::binary); if (!f) die("cannot read %s/level.json", dir.c_str()); std::stringstream ss; ss << f.rdbuf(); std::string t = ss.str(); Parser ps{t.data(), t.data(), t.data() + t.size()}; Js J = ps.val();
    std::ifstream g(dir + "/level.bin", std::ios::binary | std::ios::ate); if (!g) die("cannot read %s/level.bin", dir.c_str()); std::vector<char> bin((size_t)g.tellg()); g.seekg(0); g.read(bin.data(), bin.size());
    auto *jl = J.get("lights"), *jm = J.get("meshes"), *ji = J.get("instances"); if (!jl || !jm || !ji) die("meshes, instances and lights are required");
    atlas = (int)num(J, {"atlas"}, 4096); if (atlas < 16 || atlas > 8192) die("atlas %d is outside 16..8192", atlas); maxBounce = (int)num(J, {"maxBounces"}, 12); aoDist = num(J, {"aoDistance"}, .5f); clampInd = num(J, {"clampIndirect"}, 100); dirPerGroup = flag(J, "directionPerGroup"); const int pad0 = (int)num(J, {"pad"}, 0);
    if (auto* p = J.get("probeSize")) { probeW = (int)p->a.at(0).n; probeH = (int)p->a.at(1).n; } if (auto* p = J.get("probeLayout")) { if (p->s == "zup") layout = 1; else if (p->s != "three") die("probeLayout must be \"three\" or \"zup\""); }
    if (auto* p = J.get("groups")) for (auto& x : p->a) groups.push_back(x.s); else for (auto& l : jl->a) if (auto* q = l.get("group")) if (std::find(groups.begin(), groups.end(), q->s) == groups.end()) groups.push_back(q->s);
    if (groups.empty() || groups.size() > MAXG) die("%zu light groups, 1 to %d are possible", groups.size(), MAXG);
    auto grp = [&](const Js* v) { if (!v) return -1; for (size_t i = 0; i < groups.size(); i++) if (groups[i] == v->s) return (int)i; return -2; };
    if (auto* p = J.get("exclude")) for (auto& x : p->a) { int q = grp(&x); if (q < 0) { printf("note: excluded group \"%s\" is not in groups\n", x.s.c_str()); continue; } exclude |= 1u << q; excludeNames += (excludeNames.empty() ? "\"" : ", \"") + x.s + "\""; }
    // meshes
    auto need = [&](double off, size_t bytes, const std::string& n) { if (off < 0 || (size_t)off % 4 || (size_t)off + bytes > bin.size()) die("mesh %s: data at offset %.0f (+%zu) is outside level.bin (%zu bytes) or not aligned", n.c_str(), off, bytes, bin.size()); return bin.data() + (size_t)off; };
    std::map<std::string, int> texIds; size_t badN = 0, tris = 0;
    for (auto& m : jm->a) {
        LMesh q; if (auto* n = m.get("name")) q.name = n->s; size_t nv = (size_t)num(m, {"vertexCount"}, 0), ni = (size_t)num(m, {"indexCount"}, 0); auto* o = m.get("offsets"); if (!o || !o->get("pos") || !o->get("idx") || ni % 3) die("mesh %s: offsets.pos, offsets.idx and a multiple of 3 indices are required", q.name.c_str());
        q.P.resize(nv); q.N.assign(nv, v3(0)); q.UV.assign(nv, v2(0, 0)); q.I.resize(ni); if (nv) memcpy(q.P.data(), need(o->get("pos")->n, nv * 12, q.name), nv * 12); if (auto* n = o->get("nrm")) if (nv) memcpy(q.N.data(), need(n->n, nv * 12, q.name), nv * 12); if (auto* n = o->get("uv")) if (nv) memcpy(q.UV.data(), need(n->n, nv * 8, q.name), nv * 8); if (ni) memcpy(q.I.data(), need(o->get("idx")->n, ni * 4, q.name), ni * 4);
        q.LM = q.UV; if (auto* n = o->get("uv1")) if (nv) memcpy(q.UV.data(), need(n->n, nv * 8, q.name), nv * 8);   // uv: lightmap; uv1: albedo image
        for (auto i : q.I) if (i >= nv) die("mesh %s: index %u, but only %zu vertices", q.name.c_str(), i, nv);
        if (m.get("color")) q.color = vec(m.get("color"), "mesh color"); if (m.get("emissive")) q.emit = vec(m.get("emissive"), "mesh emissive"); q.group = grp(m.get("group")); if (q.group == -2) printf("note: mesh %s names an unknown light group\n", q.name.c_str()), q.group = -1;
        if (auto* f = m.get("lmPick")) { if (f->s != "front") die("mesh %s: lmPick can only be \"front\"", q.name.c_str()); q.front = true; } if (flag(m, "doubleSided")) q.flags |= BM_TWOSIDED; if (!flag(m, "cast", true)) q.flags |= BM_NOCAST;
        if (auto* a = m.get("albedo")) { std::string fn = a->get("file") ? a->get("file")->s : ""; int w = (int)num(*a, {"w"}, 0), h = (int)num(*a, {"h"}, 0); auto it = texIds.find(fn);
            if (it == texIds.end()) { LTex x{w, h, {}}; std::ifstream tf(dir + "/" + fn, std::ios::binary | std::ios::ate); if (!tf || w < 1 || h < 1 || (size_t)tf.tellg() != (size_t)w * h * 4) die("mesh %s: %s is missing or is not %d x %d RGBA8", q.name.c_str(), fn.c_str(), w, h); x.px.resize((size_t)w * h * 4); tf.seekg(0); tf.read((char*)x.px.data(), x.px.size()); tex.push_back(std::move(x)); it = texIds.emplace(fn, (int)tex.size() - 1).first; }
            q.tex = it->second; q.color = m.get("albedoScale") ? vec(m.get("albedoScale"), "albedoScale") : v3(1); if (flag(*a, "flipY")) q.flags |= BM_FLIPY; if (flag(m, "alphaCut")) q.flags |= BM_ALPHA; }
        for (size_t i = 0; i + 2 < ni; i += 3) { vec3 gn = cross(q.P[q.I[i + 1]] - q.P[q.I[i]], q.P[q.I[i + 2]] - q.P[q.I[i]]); badN += dot(gn, q.N[q.I[i]] + q.N[q.I[i + 1]] + q.N[q.I[i + 2]]) < 0; } tris += ni / 3; meshes.push_back(std::move(q));
    }
    if (badN > tris / 1000) printf("WARNING: %zu of %zu triangles are wound against their vertex normals; the buried-texel test uses the winding\n", badN, tris);
    // instances
    std::vector<uint8_t> used((size_t)atlas * atlas, 0); size_t tl = 0, emitNo = 0;
    for (auto& x : ji->a) {
        BInst q{}; q.mesh = (int)num(x, {"mesh"}, -1); if (q.mesh < 0 || q.mesh >= (int)meshes.size()) die("instance %zu: mesh %d does not exist", inst.size(), q.mesh); auto* m = x.get("matrix"); if (!m || m->a.size() != 16) die("instance %zu: matrix needs 16 numbers", inst.size());
        for (int c = 0; c < 4; c++) for (int r = 0; r < 3; r++) q.o2w.m[4 * r + c] = (float)m->a[4 * c + r].n; vec3 c0 = q.o2w.col(0); float det = dot(c0, cross(q.o2w.col(1), q.o2w.col(2))); if (fabsf(det) < 1e-18f) die("instance %zu (%s): matrix is singular", inst.size(), meshes[q.mesh].name.c_str()); q.w2o = inverse(q.o2w);
        q.group = x.get("group") ? grp(x.get("group")) : meshes[q.mesh].group; if (q.group < 0) { q.group = -1; emitNo += maxc(meshes[q.mesh].emit) > 0; }
        if (auto* l = x.get("lm")) { LTile z{(int)num(*l, {"x"}, 0), (int)num(*l, {"y"}, 0), (int)num(*l, {"size"}, 0), (int)num(*l, {"pad"}, (float)pad0)}; if (z.size < 1 || z.x < 0 || z.y < 0 || z.x + z.size > atlas || z.y + z.size > atlas || 2 * z.pad >= z.size) die("instance %zu: tile %d,%d size %d pad %d does not fit the %d atlas", inst.size(), z.x, z.y, z.size, z.pad, atlas);
            for (int r = 0; r < z.size; r++) for (int c = 0; c < z.size; c++) { uint8_t& u = used[(size_t)(z.y + r) * atlas + z.x + c]; if (u) die("instance %zu: its tile overlaps another at %d,%d", inst.size(), z.x + c, z.y + r); u = 1; } tl += (size_t)z.size * z.size;
            q.lm = 1; q.lx = (float)(z.x + z.pad); q.ly = (float)(z.y + z.pad); q.ls = (float)(z.size - 2 * z.pad); tiles.push_back(z); meshes[q.mesh].usedLm = true; }
        inst.push_back(q);
    }
    for (auto& m : meshes) if (m.usedLm) { size_t out = 0; for (auto& u : m.LM) out += u.x < -1e-4f || u.x > 1.0001f || u.y < -1e-4f || u.y > 1.0001f; if (out) printf("WARNING: mesh %s has %zu lightmap UVs outside 0..1; they spill into other tiles\n", m.name.c_str(), out); }
    // lights
    std::vector<BLight> ls; int idx = -1, skipped = 0, nInd = 0;
    for (auto& x : jl->a) {
        idx++; std::string ty = x.get("type") ? x.get("type")->s : "", w = "light " + std::to_string(idx) + " (" + ty + ")"; BLight l; int g = grp(x.get("group")); if (g == -1) die("%s: group is missing", w.c_str()); if (g == -2) { skipped++; continue; } l.group = g; if (flag(x, "twoSided")) l.flags |= BF_TWOSIDED; if (flag(x, "visible")) l.flags |= BF_VISIBLE; if (flag(x, "indirectOnly")) { l.flags |= BF_INDIRECT; nInd++; } const char* W = w.c_str();
        if (ty == "sky") { if (l.flags & BF_INDIRECT) die("%s: indirectOnly works for whole groups only here, use exclude", W); sky[g] += vec(any(x, {"radiance", "L"}), W); continue; }
        if (ty == "sun") { l.type = BL_SUN; l.n = normalize(vec(any(x, {"dir", "direction"}), W)); l.L = vec(any(x, {"irradiance", "radiance", "L"}), W); l.cosOut = cosf(num(x, {"size", "angularSize"}, .27f) * DEG); suns.push_back(l); continue; }
        if (ty == "rect" || ty == "portal") { l.pos = vec(x.get("pos"), W); Xf f = frame(l.pos, vec(any(x, {"normal", "n", "dir"}), W), x.get("up") ? vec(x.get("up"), W) : v3(0, 0, 1)); float ww = num(x, {"w", "width"}, 0), hh = num(x, {"h", "height"}, 0); if (ww <= 0 || hh <= 0) die("%s: w and h are required", W); l.u = f.col(0) * (ww * .5f); l.v = f.col(1) * (hh * .5f); l.n = f.col(2); if (ty == "portal") { l.flags |= BF_PORTAL; portals = true; } }
        else if (ty == "sphere") { l.type = BL_SPHERE; l.pos = vec(x.get("pos"), W); l.radius = num(x, {"radius", "r"}, 0); if (l.radius <= 0) die("%s: radius is required", W); }
        else if (ty == "spot") { l.type = BL_SPOT; l.pos = vec(x.get("pos"), W); l.n = normalize(vec(any(x, {"dir", "direction", "normal"}), W)); l.radius = num(x, {"radius", "r"}, .01f); l.cosIn = cosf(num(x, {"inner", "innerDeg"}, 20) * DEG); l.cosOut = cosf(num(x, {"outer", "outerDeg"}, 40) * DEG); if (l.cosIn <= l.cosOut) l.cosIn = l.cosOut + 1e-4f; }
        else if (ty == "tube") { l.type = BL_TUBE; vec3 a = vec(x.get("a"), W), b = vec(x.get("b"), W); l.pos = (a + b) * .5f; l.u = (b - a) * .5f; l.radius = num(x, {"radius", "r"}, 0); if (l.radius <= 0 || length(l.u) <= 0) die("%s: a, b and radius are required", W); }
        else die("%s: unknown type", W);
        l.L = vec(any(x, {"radiance", "intensity", "L"}), W); l.power = power(l); if (l.power > 0) ls.push_back(l);
    }
    for (int k = 0; k < (int)groups.size(); k++) { gBegin[k] = (int)lights.size(); for (auto& l : ls) if (l.group == k) lights.push_back(l); } for (int k = (int)groups.size(); k <= MAXG; k++) gBegin[k] = (int)lights.size();
    if (auto* p = J.get("probes")) for (auto& x : p->a) probes.push_back({x.get("name") ? x.get("name")->s : "p" + std::to_string(probes.size()), vec(x.get("pos"), "probe pos")});
    if (auto* p = J.get("cameras")) for (auto& x : p->a) cams.push_back({x.get("name") ? x.get("name")->s : "cam" + std::to_string(cams.size()), vec(x.get("pos"), "camera pos"), vec(x.get("look"), "camera look"), num(x, {"fov"}, 60)});
    if (auto* p = J.get("cubes")) for (auto& x : p->a) cubes.push_back(vec(&x, "cubes"));
    size_t ti = 0; for (auto& i : inst) ti += meshes[i.mesh].I.size() / 3; printf("level: %zu meshes, %zu triangles (%zu placed), %zu instances, %zu lightmapped, %zu textures, %zu lights + %zu suns (%d indirect only), %zu probes, %zu cubes\n", meshes.size(), tris, ti, inst.size(), tiles.size(), tex.size(), lights.size(), suns.size(), nInd, probes.size(), cubes.size());
    printf("atlas %d, tiles cover %.1f%%; groups:", atlas, 100. * tl / atlas / atlas); for (size_t i = 0; i < groups.size(); i++) printf(" %s%s", groups[i].c_str(), exclude >> i & 1 ? " (indirect only)" : ""); printf("\n");
    if (skipped) printf("note: %d lights belong to groups that are not listed and are left out\n", skipped); if (emitNo) printf("note: %zu instances have an emissive mesh without a light group: visible in probes (layer %s), but they do not light the lightmap\n", emitNo, groups[0].c_str()); fflush(stdout);
}
std::vector<vec3> LMesh::charts() const {   // texels are looked up from z = -1 towards +z, so the front (largest local x) gets the smallest z
    float lo = 1e30f, hi = -1e30f; for (auto& p : P) { lo = fminf2(lo, p.x); hi = fmaxf2(hi, p.x); } const float k = front && hi > lo ? .9f / (hi - lo) : 0.f; std::vector<vec3> f(LM.size()); for (size_t i = 0; i < f.size(); i++) f[i] = v3(LM[i].x, LM[i].y, k > 0 ? (hi - P[i].x) * k : 0.f); return f;
}
void fillBake(BParams& P, const Level& L) { P.maxBounce = L.maxBounce; P.nG = (int)L.groups.size(); P.nL = (int)L.lights.size(); P.nSun = (int)L.suns.size(); P.exclude = L.exclude; P.portals = L.portals; P.aoDist = L.aoDist; P.clampInd = L.clampInd; P.layout = L.layout; for (int i = 0; i <= MAXG; i++) P.gBegin[i] = L.gBegin[i]; for (int i = 0; i < MAXG; i++) P.sky[i] = L.sky[i]; }
