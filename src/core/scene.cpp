#include "scene.h"
#include "mats.h"

static Mat paint(vec3 c, float rough, float wear, float grime, float scratch = .3f, float streak = 0) {
    Mat m; m.kind = MK_PAINT; m.color = c; m.rough = rough; m.wear = wear; m.grime = grime; m.scratch = scratch; m.streak = streak;
    m.bump = 0.00003f; m.bumpScale = 700.f; m.tint = .06f; return m;
}
static Mat metal(vec3 f0, float rough, float scratch = .3f, float grime = .25f) {
    Mat m; m.kind = MK_METAL; m.color = f0; m.rough = rough; m.metallic = 1; m.scratch = scratch; m.grime = grime; m.wear = .25f; m.tint = .05f; return m;
}
static Mat diel(vec3 c, float rough, float grime = .25f, float scratch = .15f) {
    Mat m; m.kind = MK_DIEL; m.color = c; m.rough = rough; m.grime = grime; m.scratch = scratch; m.wear = .2f; m.tint = .05f; return m;
}
static Mat cloth(vec3 c, float thread, float sheen = .35f, float grime = .35f) {
    Mat m; m.kind = MK_FABRIC; m.color = c; m.rough = .85f; m.sheen = sheen; m.grime = grime; m.pattern = PT_WEAVE; m.pat = {thread, 0, 0, 0}; m.tint = .04f; return m;
}
static Mat glow(vec3 e, vec3 off = {.6f, .6f, .6f}) { Mat m; m.kind = MK_EMIT; m.emit = e; m.color = off; m.rough = .25f; m.flags = MF_CLAYKEEP; return m; }
static Mat ink(vec3 c, float wear = .35f) { Mat m; m.kind = MK_DECAL; m.color = c; m.rough = .55f; m.wear = wear; m.grime = .15f; return m; }
static Mat leaf(vec3 top, vec3 under, float trans, float rough = .42f) {
    Mat m; m.kind = MK_LEAF; m.color = top; m.color2 = under; m.trans = trans; m.rough = rough; m.flags = MF_TWOSIDED; m.tint = .35f; m.bump = .0004f; return m;
}

static std::vector<Mat> palette() {
    std::vector<Mat> P(M_COUNT);
    auto set = [&](int id, Mat m) { P[id] = m; };
    set(M_NONE, diel({.5f, .5f, .5f}, .5f));
    { Mat m = paint({.74f, .73f, .69f}, .5f, .32f, .5f, .25f, .55f); m.noise = .25f; m.color2 = {.42f, .30f, .20f}; m.tint = .10f; set(M_WHITE_EXT, m);
      m.color = {.66f, .62f, .53f}; m.wear = .55f; m.streak = .8f; m.grime = .7f; set(M_WHITE_EXT_OLD, m); }
    { Mat m = paint({.30f, .31f, .32f}, .55f, .35f, .5f, .25f, .4f); m.noise = .3f; set(M_GREY_EXT, m); }
    { Mat m = paint({.045f, .046f, .05f}, .5f, .4f, .4f, .4f, .2f); m.noise = .4f; m.color2 = {.16f, .15f, .14f}; set(M_DARK_EXT, m); }
    { Mat m = paint({.80f, .26f, .035f}, .5f, .5f, .5f, .3f, .45f); m.noise = .35f; m.color2 = {.45f, .42f, .38f}; set(M_ORANGE_EXT, m); }
    { Mat m = paint({.78f, .50f, .04f}, .5f, .7f, .55f, .5f, .3f); m.pattern = PT_HAZARD; m.pat = {.12f, 0, 0, 0}; m.color2 = {.03f, .03f, .032f}; m.noise = .6f; set(M_HAZARD_EXT, m); }
    set(M_ALU, metal({.80f, .80f, .79f}, .34f, .35f)); set(M_ALU_DARK, metal({.17f, .175f, .185f}, .42f, .45f));
    { Mat m = metal({.78f, .78f, .77f}, .30f, .3f); m.pattern = PT_BRUSHED; set(M_ALU_BRUSHED, m); }
    set(M_STEEL, metal({.70f, .68f, .65f}, .22f, .35f)); set(M_STEEL_DARK, metal({.13f, .125f, .12f}, .38f, .3f, .4f));
    set(M_TITANIUM, metal({.54f, .50f, .46f}, .36f, .3f));
    set(M_BRASS, metal({.87f, .66f, .30f}, .28f)); set(M_COPPER, metal({.90f, .52f, .36f}, .30f)); set(M_GOLD_CONTACT, metal({1.f, .76f, .33f}, .16f, .1f, .1f));
    set(M_ANOD_BLUE, metal({.06f, .16f, .52f}, .30f, .5f)); set(M_ANOD_RED, metal({.55f, .05f, .04f}, .30f, .5f)); set(M_ANOD_ORANGE, metal({.85f, .28f, .05f}, .30f, .5f));
    { Mat m; m.kind = MK_FOIL; m.color = {1.f, .68f, .24f}; m.metallic = 1; m.rough = .20f; m.bump = .012f; m.bumpScale = 9.f; m.grime = .2f; m.tint = .12f; set(M_MLI_GOLD, m);
      m.color = {.86f, .87f, .88f}; m.rough = .18f; set(M_MLI_SILVER, m); }
    { Mat m; m.kind = MK_DIEL; m.color = {.012f, .016f, .045f}; m.rough = .12f; m.pattern = PT_CELLS; m.pat = {.16f, 0, 0, 0}; m.color2 = {.55f, .55f, .52f}; m.coat = 1; m.grime = .2f; m.tint = .3f; set(M_SOLAR_CELL, m); }
    { Mat m = paint({.80f, .80f, .78f}, .3f, .12f, .35f, .1f, .5f); m.pattern = PT_RIBS; m.pat = {.12f, .004f, 0, 0}; m.noise = .25f; set(M_RADIATOR, m); }
    { Mat m; m.kind = MK_MIRROR; m.metallic = 1; m.color = {.93f, .94f, .95f}; m.rough = .035f; m.grime = .3f; m.scratch = .3f; m.tint = .10f; m.bump = .0006f; m.bumpScale = 1.3f; set(M_MIRROR_SILVER, m);
      m.color = {1.f, .77f, .40f}; set(M_MIRROR_GOLD, m); }
    set(M_MIRROR_BACK, metal({.20f, .20f, .205f}, .5f, .2f, .5f));
    // interior
    set(M_CREAM_INT, paint({.66f, .62f, .52f}, .48f, .45f, .65f, .45f, .25f)); set(M_WHITE_INT, paint({.76f, .75f, .71f}, .45f, .3f, .45f, .35f, .12f));
    set(M_GREY_INT, paint({.27f, .28f, .285f}, .5f, .45f, .5f, .45f));
    { Mat m = paint({.055f, .056f, .058f}, .58f, .45f, .45f, .5f); m.bump = .00012f; m.bumpScale = 420.f; m.color2 = {.18f, .17f, .16f}; set(M_DARK_INT, m); }
    set(M_SAGE_INT, paint({.30f, .40f, .33f}, .48f, .4f, .55f, .4f, .2f));
    { Mat m = paint({.86f, .48f, .03f}, .42f, .75f, .5f, .7f); set(M_YELLOW_RAIL, m); }
    { Mat m = paint({.90f, .22f, .02f}, .40f, .6f, .5f, .6f); m.color2 = {.55f, .52f, .46f}; set(M_ORANGE_BOX, m); }
    set(M_RED_PAINT, paint({.60f, .035f, .025f}, .42f, .5f, .45f, .4f)); set(M_BLUE_PAINT, paint({.05f, .13f, .36f}, .42f, .5f, .45f, .4f));
    { Mat m = paint({.80f, .52f, .04f}, .5f, .8f, .6f, .6f); m.pattern = PT_HAZARD; m.pat = {.05f, 0, 0, 0}; m.color2 = {.03f, .03f, .032f}; set(M_HAZARD_INT, m); }
    // polymers
    set(M_PLASTIC_BLACK, diel({.028f, .028f, .030f}, .42f, .35f, .35f)); set(M_PLASTIC_GREY, diel({.22f, .225f, .23f}, .45f)); set(M_PLASTIC_WHITE, diel({.72f, .70f, .64f}, .40f, .4f));
    set(M_PLASTIC_YELLOW, diel({.85f, .50f, .03f}, .38f)); set(M_PLASTIC_RED, diel({.62f, .03f, .02f}, .35f)); set(M_PLASTIC_GREEN, diel({.04f, .32f, .12f}, .38f));
    { Mat m = diel({.022f, .022f, .023f}, .68f, .5f, .2f); m.bump = .00004f; m.bumpScale = 900; set(M_RUBBER_BLACK, m); m.color = {.13f, .135f, .14f}; set(M_RUBBER_GREY, m); m.color = {.035f, .034f, .033f}; m.rough = .55f; set(M_GASKET, m); }
    set(M_CABLE_BLACK, diel({.025f, .025f, .026f}, .45f, .4f)); set(M_CABLE_GREY, diel({.30f, .30f, .30f}, .45f, .4f)); set(M_CABLE_WHITE, diel({.68f, .66f, .60f}, .42f, .4f));
    set(M_CABLE_RED, diel({.55f, .03f, .025f}, .40f, .4f)); set(M_CABLE_BLUE, diel({.03f, .10f, .42f}, .40f, .4f)); set(M_CABLE_YELLOW, diel({.80f, .50f, .04f}, .40f, .4f)); set(M_CABLE_ORANGE, diel({.80f, .23f, .03f}, .40f, .4f));
    { Mat m = diel({.42f, .42f, .43f}, .45f, .2f); m.pattern = PT_RIBS; m.pat = {.00127f, .0004f, 0, 0}; set(M_RIBBON, m); }
    { Mat m = diel({.015f, .13f, .05f}, .30f, .15f); m.pattern = PT_PCB; m.pat = {.006f, 0, 0, 0}; m.color2 = {.55f, .42f, .15f}; set(M_PCB, m); }
    // cloth
    { Mat m = cloth({.60f, .585f, .54f}, .0011f, .30f, .5f); set(M_SUIT, m); m.color = {.80f, .19f, .035f}; m.grime = .35f; set(M_SUIT_ORANGE, m); m.color = {.17f, .175f, .18f}; set(M_SUIT_GREY, m); }
    { Mat m = cloth({.62f, .60f, .55f}, .0016f, .3f, .55f); m.pattern = PT_QUILT; m.pat = {.11f, .012f, .0016f, 0}; set(M_QUILT_WHITE, m); }
    set(M_STRAP_GREY, cloth({.16f, .165f, .17f}, .0022f, .2f)); set(M_STRAP_BLUE, cloth({.04f, .09f, .28f}, .0022f, .2f)); set(M_STRAP_ORANGE, cloth({.70f, .17f, .03f}, .0022f, .2f));
    { Mat m = cloth({.05f, .05f, .052f}, .0018f, .8f); set(M_VELCRO, m); }
    set(M_PAPER, diel({.72f, .69f, .60f}, .8f, .4f, 0)); set(M_TAPE_GREY, diel({.34f, .345f, .35f}, .38f, .4f, .3f)); set(M_TAPE_YELLOW, diel({.78f, .55f, .07f}, .45f, .4f, .3f));
    { Mat m = diel({.13f, .16f, .19f}, .62f, .4f, .2f); m.bump = .00005f; m.bumpScale = 800; set(M_GLOVE_PAD, m); }
    // transparent
    { Mat m; m.kind = MK_GLASS; m.color = {.97f, .985f, .98f}; m.rough = 0; m.grime = .06f; set(M_GLASS, m); m.grime = .45f; m.scratch = .5f; set(M_GLASS_DIRTY, m); m.color = {.9f, .95f, .93f}; m.grime = .15f; set(M_GLASS_LENS, m); }
    { Mat m; m.kind = MK_LIQUID; m.ior = 1.33f; m.color = {1, 1, 1}; m.rough = 0; set(M_WATER, m); }
    // emitters (radiance in film units; sunlit white paint is ~25)
    set(M_LED_GREEN, glow({.25f, 6.f, 1.0f}, {.05f, .25f, .08f})); set(M_LED_AMBER, glow({9.f, 3.6f, .25f}, {.4f, .2f, .04f})); set(M_LED_RED, glow({8.f, .35f, .15f}, {.35f, .03f, .03f}));
    set(M_LED_WHITE, glow({7.f, 7.5f, 8.f})); set(M_LED_BLUE, glow({.4f, 1.6f, 9.f}, {.03f, .06f, .3f})); { Mat m = diel({.05f, .055f, .05f}, .2f, .1f, .1f); set(M_LED_OFF, m); }
    set(M_LAMP_WARM, glow({22.f, 13.f, 5.5f})); set(M_LAMP_COLD, glow({14.f, 17.f, 20.f})); set(M_LAMP_RED, glow({10.f, .55f, .25f}, {.5f, .05f, .04f}));
    set(M_LAMP_GROW, glow({17.5f, 14.2f, 9.8f})); set(M_LAMP_AMBER, glow({18.f, 7.5f, .9f}, {.6f, .35f, .08f}));
    // inks
    set(M_INK_BLACK, ink({.025f, .025f, .028f})); set(M_INK_WHITE, ink({.80f, .79f, .74f})); set(M_INK_RED, ink({.62f, .04f, .03f})); set(M_INK_YELLOW, ink({.82f, .54f, .04f}));
    set(M_INK_ORANGE, ink({.80f, .24f, .03f})); set(M_INK_GREY, ink({.22f, .22f, .225f})); set(M_INK_BLUE, ink({.03f, .10f, .38f}));
    // plants
    set(M_LEAF_LETTUCE, leaf({.17f, .36f, .045f}, {.26f, .42f, .11f}, .50f)); set(M_LEAF_RED, leaf({.22f, .035f, .045f}, {.20f, .16f, .07f}, .35f)); set(M_LEAF_BASIL, leaf({.055f, .20f, .022f}, {.13f, .28f, .07f}, .42f, .34f));
    set(M_LEAF_DARK, leaf({.030f, .10f, .022f}, {.09f, .17f, .06f}, .28f, .36f)); set(M_LEAF_VINE, leaf({.070f, .21f, .030f}, {.15f, .27f, .08f}, .42f)); set(M_LEAF_STRAW, leaf({.055f, .19f, .035f}, {.18f, .29f, .13f}, .36f, .46f));
    set(M_LEAF_HERB, leaf({.10f, .24f, .06f}, {.17f, .28f, .12f}, .40f, .5f)); set(M_LEAF_DRY, leaf({.36f, .24f, .08f}, {.38f, .28f, .12f}, .4f, .65f));
    { Mat m = diel({.17f, .32f, .07f}, .45f, .1f, 0); m.trans = .15f; m.tint = .25f; set(M_STEM_GREEN, m); m.color = {.20f, .14f, .08f}; m.rough = .75f; m.trans = 0; set(M_STEM_WOODY, m); }
    { Mat m = diel({.62f, .025f, .015f}, .16f, 0, 0); m.coat = .6f; m.tint = .25f; m.trans = .05f; set(M_FRUIT_RED, m); m.color = {.85f, .25f, .02f}; set(M_FRUIT_ORANGE, m); m.color = {.18f, .36f, .05f}; set(M_FRUIT_GREEN, m); m.color = {.10f, .02f, .09f}; set(M_FRUIT_PURPLE, m); }
    set(M_PETAL_WHITE, leaf({.80f, .80f, .74f}, {.75f, .76f, .68f}, .5f, .6f)); set(M_PETAL_YELLOW, leaf({.85f, .60f, .05f}, {.8f, .6f, .1f}, .5f, .6f));
    { Mat m = diel({.42f, .36f, .24f}, .95f, .5f, 0); m.bump = .0012f; m.bumpScale = 160; set(M_ROCKWOOL, m); m.color = {.055f, .038f, .026f}; m.bump = .003f; set(M_SOIL, m); m.color = {.62f, .56f, .42f}; m.bump = .0002f; set(M_ROOT, m); }
    { Mat m = paint({.74f, .72f, .65f}, .42f, .6f, .6f, .6f, .15f); m.color2 = {.24f, .22f, .20f}; set(M_BOT_WHITE, m); m.color = {.86f, .47f, .025f}; m.wear = .7f; set(M_BOT_YELLOW, m); }
    set(M_CHROME, metal({.90f, .90f, .90f}, .06f, .1f, .05f));
    return P;
}
Scene::Scene() { mats = palette(); }

int Scene::add(int mesh, const Xf& xf, float seed, const std::string& name) {
    Inst i; i.mesh = mesh; i.xf = xf; i.seed = seed >= 0 ? seed : (float)(inst.size() % 977) * 1.37f; i.tint = hashf((uint32_t)inst.size(), 77u) * 2 - 1;
    inst.push_back(i);
    if (!name.empty()) names[name] = (int)inst.size() - 1;
    return (int)inst.size() - 1;
}
int Scene::rectLight(vec3 p, vec3 n, vec3 up, float w, float h, vec3 L, float vol) {
    Light l; l.type = LT_RECT; l.pos = p; Xf f = frame(p, n, up); l.u = f.col(0) * (w * .5f); l.v = f.col(1) * (h * .5f); l.n = f.col(2); l.L = L; l.vol = vol; lights.push_back(l); return (int)lights.size() - 1;
}
int Scene::sphereLight(vec3 p, float r, vec3 L, float vol) { Light l; l.type = LT_SPHERE; l.pos = p; l.radius = r; l.L = L; l.vol = vol; lights.push_back(l); return (int)lights.size() - 1; }
int Scene::spotLight(vec3 p, vec3 d, float r, float in, float out, vec3 I, float vol) {
    Light l; l.type = LT_SPOT; l.pos = p; l.n = normalize(d); l.radius = r; l.cosIn = cosf(in * DEG); l.cosOut = cosf(out * DEG); l.L = I; l.vol = vol; lights.push_back(l); return (int)lights.size() - 1;
}
int Scene::tubeLight(vec3 a, vec3 b, float r, vec3 L, float vol) { Light l; l.type = LT_TUBE; l.pos = (a + b) * .5f; l.u = (b - a) * .5f; l.radius = r; l.L = L; l.vol = vol; lights.push_back(l); return (int)lights.size() - 1; }
size_t Scene::triCount() const { size_t n = 0; for (auto& m : meshes) n += m.tris(); return n; }
size_t Scene::triInstanced() const { size_t n = 0; for (auto& i : inst) n += meshes[i.mesh].tris(); return n; }

static int maskOf(const Mat& m) { return m.kind == MK_GLASS ? MASK_GLASS : m.kind == MK_DECAL ? MASK_DECAL : m.kind == MK_LIQUID ? MASK_LIQUID : m.kind == MK_GLOW || m.kind == MK_JET ? MASK_CAMONLY : MASK_SOLID; }
void Scene::finalize() {
    size_t nm = meshes.size(); std::vector<std::vector<std::pair<int, int>>> parts(nm);
    for (size_t i = 0; i < nm; i++) {
        int seen = 0; for (auto id : meshes[i].M) seen |= maskOf(mats[id]);
        if (seen == MASK_SOLID || seen == 0) continue;
        int keep = seen & MASK_SOLID ? MASK_SOLID : (seen & -seen);
        for (int bit = 1; bit <= 16; bit <<= 1) if ((seen & bit) && bit != keep) {
            meshes.emplace_back(); Mesh& d = meshes.back(); Mesh& m = meshes[i]; d.name = m.name + "#" + std::to_string(bit); std::vector<uint32_t> map(m.P.size(), ~0u);
            for (size_t t = 0; t < m.M.size(); t++) if (maskOf(mats[m.M[t]]) == bit) { uint32_t v[3]; for (int k = 0; k < 3; k++) { uint32_t o = m.I[3 * t + k]; if (map[o] == ~0u) map[o] = d.vert(m.P[o], m.N[o], m.UV[o], m.A[o]); v[k] = map[o]; } d.tri(v[0], v[1], v[2], m.M[t]); }
            parts[i].push_back({(int)meshes.size() - 1, bit});
        }
        Mesh& m = meshes[i]; Mesh k; k.name = m.name; std::vector<uint32_t> map(m.P.size(), ~0u);
        for (size_t t = 0; t < m.M.size(); t++) if (maskOf(mats[m.M[t]]) == keep) { uint32_t v[3]; for (int q = 0; q < 3; q++) { uint32_t o = m.I[3 * t + q]; if (map[o] == ~0u) map[o] = k.vert(m.P[o], m.N[o], m.UV[o], m.A[o]); v[q] = map[o]; } k.tri(v[0], v[1], v[2], m.M[t]); }
        m = std::move(k); parts[i].push_back({-1, keep});
    }
    size_t ni = inst.size();
    for (size_t i = 0; i < ni; i++) { if (inst[i].follow >= 0 || inst[i].mesh >= (int)nm) continue; for (auto& p : parts[inst[i].mesh]) if (p.first < 0) inst[i].mask = p.second; else { Inst c = inst[i]; c.mesh = p.first; c.mask = p.second; c.follow = (int)i; c.light = -1; inst.push_back(c); } }
    version.assign(meshes.size(), 0);
}
