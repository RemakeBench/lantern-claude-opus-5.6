// Earth-only views for look development.
#include "assets.h"
void earthPreset(Scene& sc, int k) {
    EarthP& E = sc.earth; E = EarthP{}; E.on = 1; E.up = {0, 0, 1}; E.east = {1, 0, 0}; E.north = {0, 1, 0}; sc.sunL = v3(100.f, 98.f, 95.f); sc.exposure = .050f;
    if (k == 0) { E.region = 0; sc.sunDir = normalize(v3(-.62f, -.35f, .70f)); }
    if (k == 1) { E.region = 1; E.night = 2.6f; E.aurora = 1.3f; E.stars = .30f; sc.sunDir = normalize(v3(-.90f, -.10f, -.42f)); sc.exposure = 1.2f; }
    if (k == 2) { E.region = 2; E.stars = 0; sc.sunDir = normalize(v3(1.f, .1f, -.325f)); sc.exposure = .10f; sc.bloom = .012f; sc.flare = 1; }
}
static void one(Scene& sc, int k) { earthPreset(sc, k); int id = sc.mesh("dot"); sc.pen(id, M_ALU).box(.01f, .01f, .01f); sc.add(id, T(0, 0, 50)); }
REGISTER_ASSET("earth/day", [](Scene& s) { one(s, 0); })
REGISTER_ASSET("earth/night", [](Scene& s) { one(s, 1); })
REGISTER_ASSET("earth/sunrise", [](Scene& s) { one(s, 2); })
// candidate ground tracks for the cupola shot
#define NIGHT_AT(i, X, Y) REGISTER_ASSET("earth/n" #i, [](Scene& s) { one(s, 1); s.earth.ox = X; s.earth.oy = Y; s.earth.night = 7.f; s.earth.aurora = 3.f; s.exposure = 1.25f; })
NIGHT_AT(0, 0, 0) NIGHT_AT(1, 900, 0) NIGHT_AT(2, -900, 0) NIGHT_AT(3, 0, -500) NIGHT_AT(4, 900, -500) NIGHT_AT(5, -900, -500) NIGHT_AT(6, 500, 400) NIGHT_AT(7, -500, 400)
