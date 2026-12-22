// LANTERN: command line entry.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include "assets/assets.h"
#include "film/film.h"
#include "render/backend.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb/stb_image_write.h"

std::vector<AssetEntry>& assetRegistry() { static std::vector<AssetEntry> r; return r; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static bool saveImage(const std::string& f, int w, int h, const std::vector<uint8_t>& px) {
    if (f.size() > 4 && f.substr(f.size() - 4) == ".jpg") return stbi_write_jpg(f.c_str(), w, h, 3, px.data(), 93);
    stbi_write_png_compression_level = 5; return stbi_write_png(f.c_str(), w, h, 3, px.data(), w * 3);
}
struct Args {
    std::map<std::string, std::string> k; std::vector<std::string> pos;
    Args(int c, char** v) { for (int i = 1; i < c; i++) { std::string a = v[i]; if (a.rfind("--", 0) == 0) { std::string n = a.substr(2); if (i + 1 < c && (v[i + 1][0] != '-' || isdigit(v[i + 1][1]) || v[i + 1][1] == '.')) k[n] = v[++i]; else k[n] = "1"; } else if (a == "-o") k["o"] = v[++i]; else pos.push_back(a); } }
    bool has(const std::string& n) const { return k.count(n); }
    std::string s(const std::string& n, const std::string& d = "") const { auto i = k.find(n); return i == k.end() ? d : i->second; }
    float f(const std::string& n, float d) const { return has(n) ? atof(k.at(n).c_str()) : d; }
    int i(const std::string& n, int d) const { return has(n) ? atoi(k.at(n).c_str()) : d; }
    std::vector<float> v(const std::string& n) const { std::vector<float> r; std::stringstream ss(s(n)); std::string t; while (std::getline(ss, t, ',')) r.push_back(atof(t.c_str())); return r; }
    void size(int& w, int& h) const { sscanf(s("size", "").c_str(), "%dx%d", &w, &h); }
};
static std::unique_ptr<Backend> makeBackend(const Args& a) {
#ifdef LANTERN_GPU
    if (!a.has("cpu")) return makeGpuBackend();
#endif
    return makeCpuBackend();
}
static Camera orbitCam(vec3 tgt, float az, float el, float dist, float fov) {
    vec3 d = {cosf(el * DEG) * cosf(az * DEG), cosf(el * DEG) * sinf(az * DEG), sinf(el * DEG)};
    Camera c; c.fovy = fov; vec3 p = tgt + d * dist; c.c2w = frame(p, d, fabsf(d.z) > .999f ? v3(0, 1, 0) : v3(0, 0, 1)); c.focus = dist; return c;
}
// Renders the scene as it stands with a fixed camera.
static void still(Backend& b, Scene& sc, RenderOpts o, const std::string& out) {
    double t0 = now(); b.begin(sc, o); double t1 = now(); b.slice(sc, sc.cam, sc.cam, 0, o.spp); std::vector<uint8_t> rgb; b.finish(sc, rgb); double t2 = now();
    saveImage(out, o.w, o.h, rgb); printf("wrote %s (%dx%d %dspp%s) upload %.2fs render %.2fs\n", out.c_str(), o.w, o.h, o.spp, o.clay ? " clay" : "", t1 - t0, t2 - t1); fflush(stdout);
}
static void studio(Scene& sc, float scale, vec3 c, bool dark) {
    sc.earth.on = 2; sc.earth.sunL = v3(dark ? .05f : 1.f); sc.exposure = 1.f; sc.bloom = .03f; sc.vignette = 0;
    float s = scale;
    if (!dark) { sc.rectLight(c + v3(1.5f, -1.8f, 2.3f) * s, v3(-1.5f, 1.8f, -2.3f), {0, 0, 1}, 1.5f * s, 1.5f * s, v3(9.f, 8.8f, 8.4f)); sc.rectLight(c + v3(-2.6f, -.4f, .8f) * s, v3(2.6f, .4f, -.8f), {0, 0, 1}, .7f * s, 2.2f * s, v3(3.2f, 3.6f, 4.2f)); }
}
void validateScene(Scene& sc) {   // reports NaN vertices and bad indices, and removes them so the acceleration structures survive
    for (auto& m : sc.meshes) { size_t bad = 0, first = 0; for (size_t t = 0; t < m.M.size(); t++) { bool b = false; for (int k = 0; k < 3; k++) { uint32_t i = m.I[3 * t + k]; if (i >= m.P.size() || !finite3(m.P[i]) || !finite3(m.N[i])) b = true; } if (b) { if (!bad) first = t; bad++; m.I[3 * t] = m.I[3 * t + 1] = m.I[3 * t + 2] = 0; } }
        for (auto& p : m.P) if (!finite3(p)) p = v3(0); if (bad) printf("WARNING mesh '%s': %zu invalid triangles (first %zu, material %d)\n", m.name.c_str(), bad, first, (int)m.M[first]); }
}
static int cmdAsset(const Args& a) {
    std::string name = a.pos.size() > 1 ? a.pos[1] : ""; const AssetEntry* e = nullptr; for (auto& r : assetRegistry()) if (r.name == name) e = &r;
    if (!e) { fprintf(stderr, "no asset '%s' (try: lantern list)\n", name.c_str()); return 1; }
    double t0 = now(); Scene sc; e->build(sc); validateScene(sc); sc.finalize(); vec3 lo = v3(1e30f), hi = v3(-1e30f);
    for (auto& i : sc.inst) { vec3 l, h; sc.meshes[i.mesh].bounds(l, h); if (l.x > h.x) continue; for (int k = 0; k < 8; k++) { vec3 p = i.xf.pt({k & 1 ? l.x : h.x, k & 2 ? l.y : h.y, k & 4 ? l.z : h.z}); lo = vmin(lo, p); hi = vmax(hi, p); } }
    vec3 c = (lo + hi) * .5f; float R = length(hi - lo) * .5f;
    printf("asset %s: %zu meshes, %zu instances, %zu tris (%zu instanced), bounds (%.3f %.3f %.3f)..(%.3f %.3f %.3f), built in %.2fs\n", name.c_str(), sc.meshes.size(), sc.inst.size(), sc.triCount(), sc.triInstanced(), lo.x, lo.y, lo.z, hi.x, hi.y, hi.z, now() - t0);
    if (a.has("info")) return 0;
    if (sc.earth.on == 0 && (!a.has("ownlights") || sc.lights.empty())) studio(sc, a.f("lightscale", R), c, a.has("dark"));
    if (a.has("exposure")) sc.exposure = a.f("exposure", 1);
    RenderOpts o; o.w = 320; o.h = 180; a.size(o.w, o.h); o.spp = a.i("spp", 4); o.clay = a.has("clay"); o.denoise = !a.has("noisy");
    auto tv = a.v("target"); if (tv.size() == 3) c = {tv[0], tv[1], tv[2]};
    auto b = makeBackend(a); float fov = a.f("fov", 28); std::string out = a.s("o", "work/asset.png");
    auto views = std::vector<std::string>(); { std::stringstream ss(a.s("view", "-50,25")); std::string t; while (std::getline(ss, t, ':')) views.push_back(t); }   // "az,el[,dist]:az,el..."
    for (size_t k = 0; k < views.size(); k++) {
        float az = -50, el = 25, dist = R / sinf(fov * .5f * DEG) * .82f; sscanf(views[k].c_str(), "%f,%f,%f", &az, &el, &dist); 
        if (a.has("eye")) { auto ev = a.v("eye"); vec3 p = {ev[0], ev[1], ev[2]}; sc.cam.fovy = fov; sc.cam.c2w = frame(p, p - c, {0, 0, 1}); sc.cam.focus = length(p - c); } else sc.cam = orbitCam(c, az, el, dist * a.f("zoom", 1), fov);
        std::string f = out; if (views.size() > 1) f = out.substr(0, out.rfind('.')) + "_" + std::to_string(k) + out.substr(out.rfind('.')); still(*b, sc, o, f);
    }
    return 0;
}
// lantern survey list.tsv -o dir: per asset family one 2x2 sheet (clay wide, clay close / colour wide, colour close).
// line: id <tab> asset <tab> viewA <tab> viewB <tab> flags      view = o:az,el,zoom[,fx,fy,fz] (orbit; target offset in half extents) or e:ex,ey,ez,tx,ty,tz,fov
static int cmdSurvey(const Args& a) {
    std::ifstream f(a.pos.at(1)); std::string line, only = a.s("only"); auto b = makeBackend(a); RenderOpts o; o.w = 1280; o.h = 720; a.size(o.w, o.h); o.spp = a.i("spp", 96); int n = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue; std::vector<std::string> c; std::stringstream ss(line); std::string t; while (std::getline(ss, t, '\t')) if (!t.empty()) c.push_back(t); if (c.size() < 4) continue; if (!only.empty() && ("," + only + ",").find("," + c[0] + ",") == std::string::npos) continue;
        const AssetEntry* e = nullptr; for (auto& r : assetRegistry()) if (r.name == c[1]) e = &r; if (!e) { printf("no asset %s\n", c[1].c_str()); continue; } std::string flags = c.size() > 4 ? c[4] : "";
        Scene sc; e->build(sc); validateScene(sc); sc.finalize(); vec3 lo = v3(1e30f), hi = v3(-1e30f); for (auto& i : sc.inst) { vec3 l, h; sc.meshes[i.mesh].bounds(l, h); if (l.x > h.x || i.hidden) continue; for (int k = 0; k < 8; k++) { vec3 p = i.xf.pt({k & 1 ? l.x : h.x, k & 2 ? l.y : h.y, k & 4 ? l.z : h.z}); lo = vmin(lo, p); hi = vmax(hi, p); } } vec3 ctr = (lo + hi) * .5f, he = (hi - lo) * .5f; float R = length(he);
        if (flags.find("own") == std::string::npos && sc.earth.on == 0) studio(sc, R, ctr, flags.find("dark") != std::string::npos); size_t x; if (flags.find("grow") != std::string::npos) { vec3 q = ctr + v3(R * .5f, R * .9f, R * 1.3f); sc.rectLight(q, normalize(ctr - q), {1, 0, 0}, R * .7f, R * .25f, v3(15.f, 13.2f, 11.f)); }   /* a lamp from above and behind, as in the racks: leaves are judged with light through them */ if ((x = flags.find("exp=")) != std::string::npos) sc.exposure = atof(flags.c_str() + x + 4);
        std::vector<uint8_t> sheet((size_t)o.w * 2 * o.h * 2 * 3);
        for (int v = 0; v < 2; v++) { std::vector<float> q; std::string s = c[2 + v].substr(2); std::stringstream vs(s); while (std::getline(vs, t, ',')) q.push_back(atof(t.c_str())); q.resize(8, 0.f);
            if (flags.find("lamp") != std::string::npos && v == 0) { sc.earth.on = 0; sc.lights.clear(); for (int k = 0; k < 3; k++) sc.rectLight(v3(q[0] + 1.6f * k, q[1], q[2] + .55f), {.15f, 0, -1}, {0, 1, 0}, .7f, .5f, v3(6, 5.8f, 5.4f)); }
            if (c[2 + v][0] == 'o') { vec3 tg = ctr + v3(q[3] * he.x, q[4] * he.y, q[5] * he.z); sc.cam = orbitCam(tg, q[0], q[1], R / sinf(14 * DEG) * .82f * (q[2] > 0 ? q[2] : 1), 28); } else { vec3 p = {q[0], q[1], q[2]}, tg = {q[3], q[4], q[5]}; sc.cam = Camera{}; sc.cam.fovy = q[6] > 0 ? q[6] : 50; sc.cam.c2w = frame(p, p - tg, {0, 0, 1}); sc.cam.focus = length(p - tg); }
            if (flags.find("own") == std::string::npos && flags.find("dark") == std::string::npos && sc.earth.on == 2) {   // key light like the film's: one hard source over the camera's left shoulder, dim room around it
                vec3 X = sc.cam.c2w.dir({1, 0, 0}), Y = sc.cam.c2w.dir({0, 1, 0}), Z = sc.cam.c2w.dir({0, 0, 1}); sc.sunDir = normalize(X * -.62f + Y * .62f + Z * .52f); sc.sunL = v3(3.6f, 3.35f, 2.95f); sc.sunSize = 1.6f; if (v == 0) { sc.earth.sunL = v3(.46f, .49f, .54f); for (size_t k = 0; k < sc.lights.size() && k < 2; k++) sc.lights[k].L = sc.lights[k].L * (k ? .95f : .34f); } }
            for (int cl = 0; cl < 2; cl++) { o.clay = cl == 0; std::vector<uint8_t> rgb; b->begin(sc, o); b->slice(sc, sc.cam, sc.cam, 0, o.spp); b->finish(sc, rgb); for (int y = 0; y < o.h; y++) memcpy(&sheet[3 * ((size_t)(y + cl * o.h) * o.w * 2 + v * o.w)], &rgb[3 * (size_t)y * o.w], 3 * (size_t)o.w); } }
        std::string id = c[0]; saveImage(a.s("o", "work") + "/" + id + ".jpg", o.w * 2, o.h * 2, sheet); printf("survey %d %s <- %s\n", ++n, id.c_str(), c[1].c_str()); fflush(stdout);
    }
    return 0;
}
// Renders one film frame: several time slices, each with its own instance poses and a continuous camera.
static void filmFrame(Backend& b, Film& film, int f, const RenderOpts& o, std::vector<uint8_t>& rgb) {
    const float shutter = .14f;   // 50 degrees: labels stay readable while the camera moves
    Scene& s0 = film.at(f); RenderOpts op = o; op.frame = f; b.begin(s0, op);
    int S = std::max(1, o.slices), per = std::max(1, o.spp / S);
    for (int k = 0; k < S; k++) {
        double ta = f + shutter * k / S, tb = f + shutter * (k + 1) / S, tm = (ta + tb) * .5; Camera c1 = film.at(tb).cam, c0 = film.at(ta).cam; Scene& sc = film.at(tm); b.slice(sc, c0, c1, k * per, per);
    }
    b.finish(film.at(f), rgb);
}
static int cmdFrame(const Args& a) {   // lantern frame 120,450,... [--clay] [-o dir_or_file]
    RenderOpts o; o.w = 320; o.h = 180; a.size(o.w, o.h); o.spp = a.i("spp", 4); o.slices = a.i("slices", 1); o.clay = a.has("clay"); o.denoise = !a.has("noisy");
    auto b = makeBackend(a); Film film; std::vector<int> fs; { std::stringstream ss(a.pos.at(1)); std::string t; while (std::getline(ss, t, ',')) fs.push_back(atoi(t.c_str())); }
    std::string out = a.s("o", "work");
    std::vector<float> per = a.v("spps");   // samples per beat: --spps 128,96,...
    for (int f : fs) { if (per.size() == 8) o.spp = (int)per[Film::shotOf(f)]; double t0 = now(); film.at(f); double t1 = now(); std::vector<uint8_t> rgb; filmFrame(*b, film, f, o, rgb); double t2 = now(); char nm[64]; snprintf(nm, 64, "/f%04d%s.%s", f, o.clay ? "_clay" : "", a.has("jpg") ? "jpg" : "png"); std::string file = out.find(".png") != std::string::npos || out.find(".jpg") != std::string::npos ? out : out + nm; saveImage(file, o.w, o.h, rgb);
        printf("frame %d shot %s: set %.2fs render %.2fs  %zu tris, %zu instanced, %zu inst, %zu lights -> %s\n", f, Film::shotName(Film::shotOf(f)), t1 - t0, t2 - t1, film.sc->triCount(), film.sc->triInstanced(), film.sc->inst.size(), film.sc->lights.size(), file.c_str()); fflush(stdout); }
    return 0;
}
static int cmdFilm(const Args& a) {    // lantern film --start 1 --end 75 -o seg.mp4 [--crf 12] [--stills dir]
    RenderOpts o; o.w = 3840; o.h = 2160; a.size(o.w, o.h); o.spp = a.i("spp", 64); o.slices = a.i("slices", 4); o.clay = a.has("clay");
    int s = a.i("start", 1), e = a.i("end", FRAMES), step = a.i("step", 1); std::string out = a.s("o", "work/film.mp4"), stills = a.s("stills");
    char cmd[2048]; snprintf(cmd, sizeof cmd, "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s %dx%d -r %d -i - -an -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -profile:v high -preset %s -crf %s -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -g 30 '%s'", o.w, o.h, FPS, a.s("preset", "medium").c_str(), a.s("crf", "12").c_str(), out.c_str());
    FILE* p = popen(cmd, "w"); if (!p) { fprintf(stderr, "cannot start ffmpeg\n"); return 1; }
    auto b = makeBackend(a); Film film; double t0 = now();
    for (int f = s; f <= e; f += step) {
        double ta = now(); std::vector<uint8_t> rgb; filmFrame(*b, film, f, o, rgb);
        if (fwrite(rgb.data(), 1, rgb.size(), p) != rgb.size()) { fprintf(stderr, "ffmpeg pipe failed\n"); return 2; }
        if (!stills.empty() && f % 30 == 0) { char nm[64]; snprintf(nm, 64, "/f%04d.png", f); saveImage(stills + nm, o.w, o.h, rgb); }
        printf("frame %d %.2fs (avg %.2fs)\n", f, now() - ta, (now() - t0) / ((f - s) / step + 1)); fflush(stdout);
    }
    int rc = pclose(p); printf("segment %s rc=%d frames=%d total %.1fs\n", out.c_str(), rc, (e - s) / step + 1, now() - t0); return rc ? 3 : 0;
}
int main(int c, char** v) {
    Args a(c, v); g_threads = a.i("threads", 0); std::string cmd = a.pos.empty() ? "" : a.pos[0];
    if (cmd == "list") { for (auto& e : assetRegistry()) printf("%s\n", e.name.c_str()); return 0; }
    if (cmd == "asset") return cmdAsset(a);
    if (cmd == "survey") return cmdSurvey(a);
    if (cmd == "frame") return cmdFrame(a);
    if (cmd == "film") return cmdFilm(a);
    if (cmd == "bounds") {   // lantern bounds <frame> <name prefix,...>: world boxes of posed instances, for clearance checks
        Film f; Scene& sc = f.at(atof(a.pos.at(1).c_str())); std::string pre = a.pos.at(2); float zmin = a.f("above", -1e9f); for (size_t i = 0; i < sc.inst.size(); i++) { std::string nm = i < sc.inst.size() ? sc.meshes[sc.inst[i].mesh].name : ""; for (auto& k : sc.names) if (k.second == (int)i) nm += " (" + k.first + ")"; size_t p = 0; bool hit = false; while (p <= pre.size()) { size_t q = pre.find(',', p); if (q == std::string::npos) q = pre.size(); if (nm.find(pre.substr(p, q - p)) != std::string::npos) hit = true; p = q + 1; } if (!hit || sc.inst[i].hidden) continue;
            const Mesh& m = sc.meshes[sc.inst[i].mesh]; vec3 lo = v3(1e9f), hi = v3(-1e9f); for (auto& v : m.P) { vec3 w = sc.inst[i].xf.pt(v); if (w.z < zmin) continue; lo = vmin(lo, w); hi = vmax(hi, w); } printf("%-44s x %7.3f..%7.3f  y %7.3f..%7.3f  z %7.3f..%7.3f\n", nm.c_str(), lo.x, hi.x, lo.y, hi.y, lo.z, hi.z); }
        return 0; }
    if (cmd == "sound") return synthSoundtrack(a.s("o", "work/sound.wav")) ? 0 : 1;
    if (cmd == "census") { for (auto& e : assetRegistry()) { Scene sc; e.build(sc); std::map<int, int> ms; for (auto& m : sc.meshes) for (auto id : m.M) ms[id]++; printf("%-34s meshes %4zu  inst %6zu  tris %9zu  instanced %10zu  materials %zu\n", e.name.c_str(), sc.meshes.size(), sc.inst.size(), sc.triCount(), sc.triInstanced(), ms.size()); fflush(stdout); } return 0; }
    printf("usage: lantern list | asset <name> [--view az,el[,dist]:...] [--target x,y,z] [--eye x,y,z] [--fov f] [--clay] [--size WxH] [--spp n] [-o f.png]\n"
           "       lantern frame <n,n,..> [--clay] [--size WxH] [--spp n] [--slices n] [-o dir]\n       lantern film --start a --end b -o seg.mp4 [--size WxH] [--spp n] [--slices n] [--stills dir]\n       lantern sound -o f.wav | census\n");
    return cmd.empty() ? 0 : 1;
}
