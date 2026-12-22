// Tug cockpit: assembly (see modules.h for the contract).
#include "cockpit_parts.h"
namespace ck {
void weather(Scene& sc, size_t first, float k) {   // an old work tug: the set's own, more worn versions of the stock finishes
    struct W { int id; float wear, scratch, grime, rough; vec3 tone; }; const W w[] = {{M_CREAM_INT, .60f, .45f, .95f, .07f, {.93f, .92f, .88f}}, {M_SAGE_INT, .60f, .42f, .95f, .07f, {.92f, .92f, .90f}}, {M_GREY_INT, .52f, .45f, .80f, 0, {1, 1, 1}}, {M_DARK_INT, .52f, .34f, .65f, -.06f, {1.25f, 1.22f, 1.16f}}, {M_ALU_DARK, .5f, .75f, .5f, 0, {1.1f, 1.08f, 1.05f}}, {M_PLASTIC_BLACK, .6f, .6f, .5f, 0, {1, 1, 1}}, {M_YELLOW_RAIL, .70f, .55f, .70f, 0, {.95f, .95f, .95f}}, {M_RUBBER_BLACK, .5f, .45f, .6f, -.05f, {1.15f, 1.15f, 1.15f}}, {M_ALU, .4f, .7f, .55f, .04f, {.92f, .91f, .89f}}};
    std::map<int, int> to; for (auto& q : w) { Mat m = sc.mats[q.id]; m.wear = lerp(m.wear, q.wear, k); m.scratch = lerp(m.scratch, q.scratch, k); if (m.kind == MK_PAINT) { m.noise = 1.7f; m.flags |= MF_MASKDIRT; } if (q.id == M_SAGE_INT) { m.rough = lerp(m.rough, .66f, k); m.bump = .00005f; m.bumpScale = 620.f; }   // hull walls: flat, slightly textured coat
        if (q.id == M_DARK_INT) { m.bump = .000035f; m.bumpScale = 1300.f; } m.grime = lerp(m.grime, q.grime, k); m.rough += q.rough * k; m.color = m.color * lerp(v3(1), q.tone, k); to[q.id] = sc.mat(m); }
    for (size_t i = first; i < sc.meshes.size(); i++) for (size_t v = 0; v < sc.meshes[i].A.size(); v++) if (float& a = sc.meshes[i].A[v].x; a > 0) { vec3 p = sc.meshes[i].P[v]; a *= .30f + .70f * smoothstep(-.12f, .42f, gnoise(p * 5.3f + v3(i * 3.1f)) + .45f * gnoise(p * 17.f)); }   // whole stretches of edge stay sound, others are knocked about
    for (int c : {M_CABLE_RED, M_CABLE_BLUE, M_CABLE_YELLOW, M_CABLE_ORANGE, M_CABLE_WHITE, M_CABLE_GREY}) { Mat m = sc.mats[c]; float l = lum(m.color); m.color = lerp(m.color, v3(l * 1.1f, l, l * .85f), .30f) * .86f; m.grime = .75f; m.rough += .10f; to[c] = sc.mat(m); }   // years of dust on the looms
    { Mat m = sc.mats[M_PAPER]; m.color = m.color * v3(.47f, .475f, .48f); to[M_PAPER] = sc.mat(m); m = sc.mats[M_PLASTIC_BLACK]; m.color = {.012f, .012f, .013f}; m.rough = .085f; m.wear = 0; m.scratch = .25f; m.grime = .30f; m.bump = 0; to[M_BOT_WHITE] = sc.mat(m); }   // greyed paper; gloss black dial faces
    for (size_t i = first; i < sc.meshes.size(); i++) for (auto& id : sc.meshes[i].M) { auto f = to.find(id); if (f != to.end()) id = (uint16_t)f->second; }
    // contact dirt: triangles of the dirt patches (vertex mask) take one of eleven darker, duller steps of their own paint; dithered, so no step shows
    std::map<int, int> lev; for (size_t i = first; i < sc.meshes.size(); i++) { Mesh& q = sc.meshes[i]; for (size_t t = 0; t < q.M.size(); t++) { const float y = (q.A[q.I[3 * t]].y + q.A[q.I[3 * t + 1]].y + q.A[q.I[3 * t + 2]].y) / 3.f; const int id = q.M[t]; if (y < .02f || sc.mats[id].kind != MK_PAINT) continue; const int L = std::clamp((int)lroundf(y * 11.f + .8f * (hashf((uint32_t)(t / 2), 7u + (uint32_t)i) - .5f)), 0, 11); if (!L) continue;
        auto f = lev.find(id * 16 + L); if (f == lev.end()) { Mat m = sc.mats[id]; const float u = L / 11.f; m.color = m.color * lerp(v3(1), v3(.36f, .30f, .23f), u); m.rough = lerp(m.rough, .82f, u); f = lev.insert({id * 16 + L, sc.mat(m)}).first; } q.M[t] = (uint16_t)f->second; } }
}
}
static std::map<const Scene*, std::vector<std::pair<int, float>>> lampBase;   // emission of every cabin lamp as built, written by buildCockpit
// Docking lamps on the right pod. phase 0: ALIGN + PROBE OUT, 1: CAPTURE + PROBE OUT, 2: CAPTURE + HARD DOCK (probe drawn in).
// Also keeps all lit keys and floods at a visible level when the shot is exposed for sunlight (the keys are as bright in the picture as in the cabin).
void setDockLamps(Scene& sc, const CockpitRig&, int phase) {
    const float gain = clampf(.30f / fmaxf2(.01f, sc.exposure), 1.f, 5.f); auto put = [&](int i, float e) { if (i >= 0) sc.inst[i].emit = e; }; auto it = lampBase.find(&sc); if (it != lampBase.end()) for (auto& q : it->second) if (q.first < (int)sc.inst.size()) put(q.first, q.second * gain);
    auto set = [&](const std::string& n, bool on, float e) { put(sc.find(n), on ? e * gain : .0015f); put(sc.find(n + "_halo"), on ? e * gain : 0.f); int k = sc.find(n + "_off"); if (k >= 0) sc.inst[k].hidden = on; };
    put(sc.find("cp_crt"), 1.f + .25f * (gain - 1)); put(sc.find("stick_l"), .5f + .5f * gain); put(sc.find("stick_r"), .5f + .5f * gain);
    set("cp_lamp_probe", phase < 2, .60f); set("cp_lamp_align", phase == 0, .30f); set("cp_lamp_capture", phase >= 1, .60f); set("cp_lamp_harddock", phase >= 2, .60f);
}
CockpitRig buildCockpit(Scene& sc, const Xf& root) {
    ck::Bld b{sc, root}; CockpitRig r; size_t m0 = sc.meshes.size(); ck::shell(b); ck::canopy(b); ck::canopyDress(b); ck::dash(b); ck::overhead(b); ck::sideConsoles(b); ck::lower(b);
    r.crtImage = ck::crtUnit(b);
    r.stickLBase = ck::stickBase(true); r.stickRBase = ck::stickBase(false); r.stickL = sc.add(ck::stickMesh(sc, true), root * r.stickLBase, 1.7f, "stick_l"); r.stickR = sc.add(ck::stickMesh(sc, false), root * r.stickRBase, 4.1f, "stick_r");
    ck::weather(sc, m0); { auto& v = lampBase[&sc]; v.clear(); for (auto& q : sc.names) if (q.first.rfind("cp_lit_", 0) == 0 || q.first.rfind("oh_flood", 0) == 0) v.push_back({q.second, sc.inst[q.second].emit}); } setDockLamps(sc, r, 0); drawCrt(sc, r, DockingState{}); return r;
}
static void aFull(Scene& sc) {   // viewer only: a daylight portal outside the windshield and two soft cabin fills (the film brings its own lights)
    sc.rectLight({2.4f, 1.1f, 1.5f}, {-1.9f, -.9f, -1.6f}, {0, 0, 1}, 1.1f, 1.1f, v3(60, 57, 52)); sc.rectLight({.42f, .05f, .37f}, {.25f, 0, -.95f}, {1, 0, 0}, .10f, .9f, v3(26.f, 23.6f, 20.f)); sc.rectLight({-.60f, 0, -.1f}, {1, 0, -.1f}, {0, 0, 1}, .8f, .5f, v3(1.2f, 1.4f, 1.7f));
    CockpitRig r = buildCockpit(sc, Xf{}); DockingState s; s.range = 6.4f; s.speed = 1.88f; s.x = -.14f; s.y = .10f; s.roll = -2.2f; s.pitch = .6f; s.yaw = -1.1f; s.t = .2f; drawCrt(sc, r, s); }
REGISTER_ASSET("cockpit/full", aFull)
// Same set lit the way the film can light it: hard sun over the pilot's right shoulder line, two pod floods, weak earthshine from outside.
static void aNight(Scene& sc) {
    buildCockpit(sc, Xf{}); CockpitRig r; for (size_t i = 0; i < sc.images.size(); i++) r.crtImage = (int)i; DockingState s; s.range = 3.4f; s.speed = 1.14f; s.x = .05f; s.y = -.03f; s.roll = .8f; s.t = 6; drawCrt(sc, r, s);
    sc.sunDir = normalize(v3(.62f, -.50f, .60f)); sc.sunL = v3(60, 58, 55);
    for (int k = -1; k <= 1; k += 2) sc.spotLight({.640f, .309f * k, -.014f}, {-.032f, .462f * k, -.886f}, .010f, 32, 68, v3(1.3f, .92f, .55f)); sc.rectLight(ck::CRT_C + normalize(-ck::CRT_C) * .02f, -ck::CRT_C, {0, 0, 1}, .29f, .20f, v3(.06f, .42f, .15f));
    sc.rectLight({2.2f, 0, -1.2f}, {-1.4f, 0, 1.2f}, {0, 0, 1}, 1.6f, 1.6f, v3(.35f, .5f, .8f)); sc.exposure = 1.3f;
}
REGISTER_ASSET("cockpit/night", aNight)
