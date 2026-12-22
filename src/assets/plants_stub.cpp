// Temporary placeholder so other modules link while plants are being modelled. Deleted when plants.cpp lands.
#include "modules.h"
#ifndef LANTERN_HAVE_PLANTS
__attribute__((weak)) int plantMesh(Scene& sc, int type, int variant) {
    int id = sc.mesh("plant_stub"); Pen g = sc.pen(id, type % 2 ? M_LEAF_RED : M_LEAF_LETTUCE); Rng r(type * 31 + variant);
    for (int i = 0; i < 9; i++) g.at(Rz(i * 137.5f) * Ry(-35 - i * 4)).patch(6, 10, [&](float u, float v) { float w = .035f * sinf(PI * fminf2(1, v * 1.05f)); return v3((u - .5f) * 2 * w, 0, 0) + v3(0, v * .11f, .02f * sinf(v * 3)); });
    return id;
}
__attribute__((weak)) int vineMesh(Scene& sc, float w, float h, uint32_t seed) { int id = sc.mesh("vine_stub"); Pen g = sc.pen(id, M_STEM_GREEN); g.tube({{0, 0, 0}, {w * .2f, .02f, h * .5f}, {0, .02f, h}}, .004f, 8); return id; }
#endif
