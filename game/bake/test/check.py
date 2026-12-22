#!/usr/bin/env python3
"""check.py analytic|front|furnace <level dir> <bake out dir>   compares a bake with formulas. Exit code 1 on failure."""
import json, math, struct, sys
kind, lev, out = sys.argv[1:4]; J = json.load(open(lev + "/level.json")); N = J["atlas"]; bad = 0
def layer(g): d = open("%s/irr_%s.bin" % (out, g), "rb").read(); return lambda x, y: struct.unpack_from("<4e", d, 8 * (y * N + x))
def sub(a, b): return [x - y for x, y in zip(a, b)]
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def norm(a): l = math.sqrt(dot(a, a)); return [c / l for c in a]
def smooth(a, b, x): t = min(1, max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t)
def expect(l, p):   # irradiance of the red channel at floor point p, normal +z, by direct numerical integration
    t = l["type"]
    if t == "sun": return l["irradiance"][0] * norm(l["dir"])[2]
    if t in ("rect", "portal"):
        z = norm(l["normal"]); x = norm(cross(l["up"], z)); y = cross(z, x); M = 120; s = 0
        for j in range(M):
            for i in range(M):
                a, b = ((i + .5) / M - .5) * l["w"], ((j + .5) / M - .5) * l["h"]; q = [l["pos"][k] + x[k] * a + y[k] * b for k in range(3)]; d = sub(q, p); r2 = dot(d, d); r = math.sqrt(r2); s += max(0, d[2] / r) * max(0, -dot(d, z) / r) / r2
        return s * l["w"] * l["h"] / M / M * l["radiance"][0]
    if t == "sphere": d = sub(l["pos"], p); r2 = dot(d, d); return math.pi * l["radiance"][0] * l["radius"] ** 2 / r2 * d[2] / math.sqrt(r2)
    if t == "tube":
        M = 4000; s = 0; u = sub(l["b"], l["a"]); L = math.sqrt(dot(u, u)); ax = norm(u)
        for i in range(M): q = [l["a"][k] + u[k] * (i + .5) / M for k in range(3)]; d = sub(q, p); r2 = dot(d, d); w = norm(d); s += max(0, w[2]) * math.sqrt(max(0, 1 - dot(w, ax) ** 2)) / r2
        return s * L / M * 2 * l["radius"] * l["radiance"][0]
    if t == "spot":
        d = sub(l["pos"], p); r2 = dot(d, d); w = norm(d); c = -dot(w, norm(l["dir"])); ci, co = math.cos(math.radians(l["inner"])), math.cos(math.radians(l["outer"])); rr = min(1, max(0, (1 - c) / (1 - co)))
        return l["intensity"][0] / r2 * w[2] * smooth(co, ci, c) * (.55 + .45 * math.exp(-rr * 6) + .1 * math.exp(-((rr - .55) * 9) ** 2))
if kind == "analytic":
    lt = {l["type"]: l for l in J["lights"]}; pts = [(64, 64), (128, 128), (170, 110), (100, 180), (200, 200), (40, 210)]
    for t in ("rect", "sphere", "tube", "spot", "sun", "sky", "portal"):
        f = layer(t); row = []
        for x, y in pts:
            R = 2; v = [f(x + i, y + j)[0] for j in range(-R, R + 1) for i in range(-R, R + 1)]; got = sum(v) / len(v); e = 0   # 5 x 5 texels against the same area
            for j in (-2, 0, 2):
                for i in (-2, 0, 2):
                    p = [(x + i + .5) / N * 4 - 2, (y + j + .5) / N * 4 - 2, 0]; e += (math.pi * lt["sky"]["radiance"][0] - expect(lt["portal"], p) * lt["sky"]["radiance"][0] / lt["portal"]["radiance"][0] if t == "sky" else expect(lt[t], p)) / 9
            row.append((got, e))
        cub = struct.unpack("<36f", open("%s/cubes_%s.bin" % (out, t), "rb").read())
        for k, p in enumerate(J["cubes"]):   # the +Z face sees what the floor would see at that height
            if t == "sky": continue
            row.append((cub[k * 18 + 12], expect(lt[t], p)))
        peak = max(e for _, e in row); err = [abs(g - e) / e * 100 for g, e in row if e > .02 * peak]; m = max(err); bad += m > 3; print("%-7s worst error %.2f%%  %s   (baked/expected: %s)" % (t, m, "ok" if m <= 3 else "FAIL", " ".join("%.4g/%.4g" % r for r in row)))
elif kind == "front":
    f = layer("lamp"); e = lambda x: math.pi * 100 * .05 ** 2 / (1.3 - x) ** 2
    for k in (0, 1):
        o = [i for i in J["instances"]][k]["lm"]; mid = f(o["x"] + 64, o["y"] + 64)[0]; p = f(o["x"] + 20, o["y"] + 64)[0]; yy = (20.5 / 128 - .5) * 2; r2 = 1.3 ** 2 + yy ** 2; q = math.pi * 100 * .05 ** 2 * 1.3 / r2 ** 1.5
        print("plates%d: centre %.4f expected %.4f (the hidden plate has 0), outside the small plate %.4f expected %.4f" % (k, mid, e(.3), p, q)); bad += abs(mid / e(.3) - 1) > .03 or abs(p / q - 1) > .03
else:
    f, g = layer("glow"), layer("outside"); rho = J["meshes"][0]["color"][0]; e = math.pi / (1 - rho); v = [f(x, y) for y in range(0, N, 3) for x in range(0, N, 3)]; v = [a[0] for a in v if a[3] == 1]; w = [g(x, y) for y in range(N) for x in range(N)]; leak = max(max(a[:3]) for a in w); lit = sum(1 for a in w if a[3] == 1 and max(a[:3]) > 0); mean = sum(v) / len(v)
    print("furnace: mean %.4f expected %.4f error %.2f%%, min %.3f max %.3f, %d texels" % (mean, e, (mean / e - 1) * 100, min(v), max(v), len(v))); bad += abs(mean / e - 1) > .03
    print("leak: brightest texel from outside %.3g with radiance 1e4 around the box; %d texels above 0" % (leak, lit)); bad += leak > 1
sys.exit(1 if bad else 0)
