#!/usr/bin/env python3
"""Writes small test levels in the baker's input format.
  make_level.py analytic <dir>   black floor under one light of every type, for the comparison with formulas
  make_level.py furnace <dir>    closed box whose walls all glow (known answer), with strong light outside that must not get in
  make_level.py stress <dir>     hall with 250 finely meshed balls: fills a 4096 atlas, about 1 M triangles, 40 lamps, four groups (for timing)
  make_level.py front <dir>      two plates one behind the other with the same UVs, for lmPick
  make_level.py corridor <dir> [atlas]   corridor with props, two lamp groups, sunlight through portholes, a cut-out grate, two probes
Only the Python standard library is used."""
import json, math, os, struct, sys

class Level:
    def __init__(s, atlas): s.atlas = atlas; s.bin = bytearray(); s.meshes = []; s.inst = []; s.tex = {}; s.shelf = [0, 0, 0]
    def add(s, name, P, N, UV, I, color=(.7, .7, .7), uv1=None, **kw):   # uv1: scale of a second, repeating UV set for the image
        off = {}
        for k, fmt, data in (("pos", "f", [c for p in P for c in p]), ("nrm", "f", [c for p in N for c in p]), ("uv", "f", [c for p in UV for c in p]), ("uv1", "f", [c * k for p in UV for c, k in zip(p, uv1 or (1, 1))]), ("idx", "I", I)): 
            if k == "uv1" and not uv1: continue
            off[k] = len(s.bin); s.bin += struct.pack("<%d%s" % (len(data), fmt), *data)
        m = {"name": name, "vertexCount": len(P), "indexCount": len(I), "offsets": off, "albedo": None, "color": list(color), "rough": .7, "metal": 0, "emissive": [0, 0, 0], "alphaCut": False}; m.update(kw); s.meshes.append(m); return len(s.meshes) - 1
    def place(s, mesh, T=(0, 0, 0), size=0, rot=0, scale=1, zone="corridor", **kw):   # rot about z, degrees; tiles packed on shelves
        c, d = math.cos(math.radians(rot)) * scale, math.sin(math.radians(rot)) * scale; lm = None
        if size:
            x, y, h = s.shelf
            if x + size > s.atlas: x, y, h = 0, y + h, 0
            if y + size > s.atlas: sys.exit("test atlas is full")
            lm = {"x": x, "y": y, "size": size}; s.shelf = [x + size, y, max(h, size)]
        i = {"mesh": mesh, "matrix": [c, d, 0, 0, -d, c, 0, 0, 0, 0, scale, 0, T[0], T[1], T[2], 1], "lm": lm, "zone": zone}; i.update(kw); s.inst.append(i)
    def texture(s, name, w, h, f): s.tex[name] = bytes(v for y in range(h) for x in range(w) for v in f(x, y)); return {"file": name, "w": w, "h": h}
    def write(s, d, **top):
        os.makedirs(d, exist_ok=True); open(d + "/level.bin", "wb").write(s.bin)
        for n, b in s.tex.items(): open(d + "/" + n, "wb").write(b)
        json.dump(dict({"meshes": s.meshes, "instances": s.inst, "atlas": s.atlas}, **top), open(d + "/level.json", "w"), indent=1)
def quad(o, u, v, uv=(0, 0, 1, 1)):   # corner o, edges u and v; normal u x v
    n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; l = math.sqrt(sum(c * c for c in n)); n = [c / l for c in n]; add = lambda a, b: [x + y for x, y in zip(a, b)]
    return [list(o), add(o, u), add(add(o, u), v), add(o, v)], [n] * 4, [[uv[0], uv[1]], [uv[2], uv[1]], [uv[2], uv[3]], [uv[0], uv[3]]], [0, 1, 2, 0, 2, 3]
def merge(parts):
    P, N, U, I = [], [], [], []
    for p, n, u, i in parts: I += [k + len(P) for k in i]; P += p; N += n; U += u
    return P, N, U, I
def box(x, y, z, m=.012):   # centred box; six charts in a 3 x 2 grid with a margin
    a, b, c = x / 2, y / 2, z / 2; f = [((-a, -b, c), (x, 0, 0), (0, y, 0)), ((-a, b, -c), (x, 0, 0), (0, -y, 0)), ((-a, -b, -c), (x, 0, 0), (0, 0, z)), ((a, b, -c), (-x, 0, 0), (0, 0, z)), ((a, -b, -c), (0, y, 0), (0, 0, z)), ((-a, b, -c), (0, -y, 0), (0, 0, z))]
    return merge([quad(o, u, v, (k % 3 / 3 + m, k // 3 / 2 + m, (k % 3 + 1) / 3 - m, (k // 3 + 1) / 2 - m)) for k, (o, u, v) in enumerate(f)])
def ball(r, nu=20, nv=10, m=.02):
    P, N, U, I = [], [], [], []
    for j in range(nv + 1):
        for i in range(nu + 1): t, p = math.pi * j / nv, 2 * math.pi * i / nu; n = [math.sin(t) * math.cos(p), math.sin(t) * math.sin(p), math.cos(t)]; N.append(n); P.append([r * c for c in n]); U.append([m + (1 - 2 * m) * i / nu, m + (1 - 2 * m) * j / nv])
    for j in range(nv):
        for i in range(nu): a = j * (nu + 1) + i; b = a + nu + 1; I += [a, b, b + 1, a, b + 1, a + 1]
    return P, N, U, I
def pipe(r, L, nu=16, m=.02):   # open cylinder along x
    P, N, U, I = [], [], [], []
    for j in range(2):
        for i in range(nu + 1): p = 2 * math.pi * i / nu; n = [0, math.cos(p), math.sin(p)]; N.append(n); P.append([L * (j - .5), r * n[1], r * n[2]]); U.append([m + (1 - 2 * m) * j, m + (1 - 2 * m) * i / nu])
    for i in range(nu): a, b = i, i + nu + 1; I += [a, b + 1, b, a, a + 1, b + 1]
    return P, N, U, I

def analytic(d):
    L = Level(256); L.place(L.add("floor", *quad((-2, -2, 0), (4, 0, 0), (0, 4, 0)), color=(0, 0, 0)), size=256)
    L.write(d, groups=["rect", "sphere", "tube", "spot", "sun", "sky", "portal"], probes=[{"name": "p0", "pos": [0, 0, .5]}], cubes=[[0, 0, .3], [-1.2, .8, .2]], lights=[
        {"type": "rect", "group": "rect", "pos": [.3, -.2, 1.2], "normal": [.2, .1, -1], "up": [0, 1, 0], "w": 1.0, "h": .6, "radiance": [10, 5, 1]},
        {"type": "sphere", "group": "sphere", "pos": [-.5, .4, .8], "radius": .15, "radiance": [20, 10, 2]},
        {"type": "tube", "group": "tube", "a": [-.8, .6, .7], "b": [.9, .2, 1.0], "radius": .012, "radiance": [100, 50, 10]},
        {"type": "spot", "group": "spot", "pos": [.2, .3, 1.5], "dir": [-.2, -.1, -1], "radius": .001, "inner": 15, "outer": 40, "intensity": [30, 15, 3]},
        {"type": "sun", "group": "sun", "dir": [.36, .78, .52], "irradiance": [33, 30.6, 26.4], "size": .27},
        {"type": "sky", "group": "sky", "radiance": [1, 2, 3]},
        {"type": "portal", "group": "portal", "pos": [1.2, 1.5, .9], "normal": [-1, -1, -.4], "up": [0, 0, 1], "w": .4, "h": .4, "radiance": [5.6, 5.5, 5.4]}])
def front(d):   # the small plate stands 0.3 m before the large one and is listed first in one mesh, last in the other
    L = Level(256); big = quad((0, -1, -1), (0, 2, 0), (0, 0, 2)); small = quad((.3, -.5, -.5), (0, 1, 0), (0, 0, 1), (.25, .25, .75, .75))
    for k, parts in enumerate(([big, small], [small, big])): L.place(L.add("plates%d" % k, *merge(parts), color=(0, 0, 0), lmPick="front"), T=(0, 10 * k, 0), size=128)
    L.write(d, groups=["lamp"], lights=[{"type": "sphere", "group": "lamp", "pos": [1.3, 10 * k, 0], "radius": .05, "radiance": [100, 100, 100]} for k in (0, 1)])
def furnace(d):
    L = Level(384); s = 3.0; rho = .5   # every wall is its own mesh and instance, so cracks between instances would show
    for k, (o, u, v) in enumerate([((0, 0, 0), (s, 0, 0), (0, s, 0)), ((0, s, s), (s, 0, 0), (0, -s, 0)), ((0, 0, 0), (0, 0, s), (s, 0, 0)), ((0, s, 0), (s, 0, 0), (0, 0, s)), ((0, 0, 0), (0, s, 0), (0, 0, s)), ((s, 0, 0), (0, 0, s), (0, s, 0))]):
        P, N, U, I = quad((0, 0, 0), u, v); L.place(L.add("wall%d" % k, P, N, U, I, color=(rho, rho, rho), emissive=[1, 1, 1], group="glow"), T=o, size=128)
    L.write(d, groups=["glow", "outside"], maxBounces=30, lights=[
        {"type": "sun", "group": "outside", "dir": [.3, .5, .8], "irradiance": [1e4, 1e4, 1e4]}, {"type": "sky", "group": "outside", "radiance": [1e4, 1e4, 1e4]},
        {"type": "rect", "group": "outside", "pos": [1.5, 1.5, 3.02], "normal": [0, 0, -1], "up": [1, 0, 0], "w": 6, "h": 6, "radiance": [1e4, 1e4, 1e4]}, {"type": "sphere", "group": "outside", "pos": [-.5, 1.5, 1.5], "radius": .3, "radiance": [1e4, 1e4, 1e4]}])
def corridor(d, atlas):
    k = atlas / 1024; S = lambda n: max(16, int(n * k)); L = Level(atlas); x0, x1, w, h, t = 0, 8, 1.05, 2.15, .12
    chk = L.texture("panel.rgba", 64, 64, lambda x, y: ((190, 180, 160) if (x // 32 + y // 32) % 2 else (120, 125, 120)) + (255,)); grate = L.texture("grate.rgba", 64, 64, lambda x, y: (90, 90, 95, 0 if (x % 16) in range(5, 14) and (y % 16) in range(5, 14) else 255))
    box_at = lambda name, lo, hi, size, **kw: L.place(L.add(name, *box(*[b - a for a, b in zip(lo, hi)]), **kw), T=[(a + b) / 2 for a, b in zip(lo, hi)], size=size)
    box_at("floor", (x0 - t, -w - t, -t), (x1 + t, w + t, 0), S(384), color=(.8, .8, .8), albedoScale=[.8, .8, .8], albedo=chk, uv1=(12, 3)); box_at("ceiling", (x0 - t, -w - t, h), (x1 + t, w + t, h + t), S(256), color=(.76, .75, .71)); box_at("wall_right", (x0 - t, -w - t, 0), (x1 + t, -w, h), S(256), color=(.66, .62, .52))
    # left wall with three square portholes, built from slabs that touch
    hx, r, z = (2.0, 4.3, 6.6), .21, 1.5; box_at("wall_low", (x0 - t, w, 0), (x1 + t, w + t, z - r), S(256), color=(.66, .62, .52)); box_at("wall_top", (x0 - t, w, z + r), (x1 + t, w + t, h), S(192), color=(.66, .62, .52))
    e = [x0 - t] + [c for q in hx for c in (q - r, q + r)] + [x1 + t]
    for i in range(0, 8, 2): box_at("wall_mid%d" % i, (e[i], w, z - r), (e[i + 1], w + t, z + r), S(96), color=(.66, .62, .52))
    box_at("end_a", (x0 - t, -w, 0), (x0, w, h), S(128), color=(.30, .40, .33)); box_at("end_b", (x1, -w, 0), (x1 + t, w, h), S(128), color=(.30, .40, .33))
    box_at("locker", (2.6, -w + .001, -.03), (3.5, -w + .45, 1.4), S(160), color=(.80, .26, .035)); box_at("crate", (5.0, .2, 0), (5.6, .8, .5), S(128), color=(.06, .16, .52)); b = L.add("crate2", *box(.3, .3, .3), color=(.75, .74, .70)); L.place(b, T=(5.3, .5, .65), rot=30, size=S(96))
    L.place(L.add("ball", *ball(.28), color=(.7, .7, .7)), T=(4.0, -.2, .28), size=S(128)); L.place(L.add("pipe", *pipe(.05, 7.6), color=(.86, .48, .03)), T=(4, -w + .12, 1.75), size=S(128))
    L.place(L.add("grate", *quad((-.5, -.5, 0), (1, 0, 0), (0, 1, 0)), color=(1, 1, 1), albedo=grate, alphaCut=True, doubleSided=True), T=(1.2, 0, 1.2), size=S(64)); lamp = L.add("lamp", *box(.6, .2, .02), color=(.6, .6, .6), emissive=[17.4, 15.6, 13.2])
    lights = [{"type": "portal", "group": "earthsky", "pos": [q, w + .06, z], "normal": [0, -1, 0], "up": [0, 0, 1], "w": .42, "h": .42, "radiance": [.8, 1.0, 1.4]} for q in hx] + [{"type": "sun", "group": "earthsky", "dir": [.36, .78, .52], "irradiance": [33, 30.6, 26.4], "size": .27}]
    for q in (1.2, 4.0, 6.8): L.place(lamp, T=(q, .3, h - .011)); lights.append({"type": "rect", "group": "practical", "pos": [q, .3, h - .023], "normal": [0, 0, -1], "up": [0, 1, 0], "w": .6, "h": .2, "radiance": [17.4, 15.6, 13.2]})
    lights += [{"type": "tube", "group": "red", "a": [6.0, -.95, .12], "b": [7.8, -.95, .12], "radius": .015, "radiance": [60, 3.4, 1.5]}, {"type": "sphere", "group": "red", "pos": [.3, .8, 1.8], "radius": .035, "radiance": [78, 4.4, 1.9]}, {"type": "spot", "group": "red", "pos": [7.8, .6, 1.9], "dir": [-1, -.3, -.6], "radius": .02, "inner": 15, "outer": 35, "intensity": [6, .4, .2]}]
    L.write(d, groups=["practical", "red", "earthsky"], lights=lights, cubes=[[1, 0, 1], [4, .5, 1], [7, 0, 1], [3, -.8, .7]], probes=[{"name": "mid", "pos": [4, 0, 1.3]}, {"name": "end", "pos": [7.2, 0, 1.3]}], cameras=[{"name": "a", "pos": [.4, -.5, 1.5], "look": [6, .1, .8], "fov": 65}, {"name": "b", "pos": [7.7, .6, 1.2], "look": [3, -.5, .8], "fov": 65}, {"name": "c", "pos": [4.2, -.9, 1.5], "look": [5.4, .5, .3], "fov": 55}])
def stress(d):
    L = Level(4096); w, l, h, t = 4, 26, 2.7, .1; W = lambda n, lo, hi: L.place(L.add(n, *box(*[b - a for a, b in zip(lo, hi)]), color=(.6, .6, .58)), T=[(a + b) / 2 for a, b in zip(lo, hi)], size=256)
    W("floor", (-t, -t, -t), (l + t, w + t, 0)); W("ceiling", (-t, -t, h), (l + t, w + t, h + t)); W("side_a", (-t, -t, 0), (l + t, 0, h)); W("side_b", (-t, w, 0), (l + t, w + t, h)); W("end_a", (-t, 0, 0), (0, w, h)); W("end_b", (l, 0, 0), (l + t, w, h))
    b = L.add("ball", *ball(.18, 64, 32), color=(.55, .5, .4))
    for k in range(250): L.place(b, T=(.6 + (k % 25) * 1.03, .5 + (k // 25 % 5) * .75, .5 + (k // 125) * 1.1), size=256)
    lights = [{"type": "sun", "group": "earthsky", "dir": [.36, .78, .52], "irradiance": [33, 30.6, 26.4]}]
    for k in range(40): g = ("practical", "red", "grow", "earthsky")[k % 4]; q = [.6 + k * .635, 1 + (k % 3), h - .05]; lights.append({"type": ("rect", "sphere", "tube", "rect")[k % 4], "group": g, "pos": q, "normal": [0, 0, -1], "up": [0, 1, 0], "w": .4, "h": .2, "radius": .03, "a": [q[0] - .3, q[1], q[2]], "b": [q[0] + .3, q[1], q[2]], "radiance": [17, 14, 10]})
    L.write(d, groups=["practical", "red", "grow", "earthsky"], lights=lights, probes=[{"name": "p%d" % k, "pos": [2 + 4.5 * k, 2.35, 1.05]} for k in range(6)])
if __name__ == "__main__":
    k, d = sys.argv[1], sys.argv[2]
    if k == "analytic": analytic(d)
    elif k == "furnace": furnace(d)
    elif k == "front": front(d)
    elif k == "stress": stress(d)
    elif k == "corridor": corridor(d, int(sys.argv[3]) if len(sys.argv) > 3 else 1024)
    else: sys.exit(__doc__)
    print("wrote", d)
