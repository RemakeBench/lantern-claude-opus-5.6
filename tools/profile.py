#!/usr/bin/env python3
"""Profile at final settings on one pod: python3 tools/profile.py <pod tag> <workdir> --spps a,..,h --slices N [--src dir] [--frames f,..]
Renders 20 frames spread over the eight beats at 3840x2160, prints seconds per frame per beat, the projected film time and the cost at that pod's price."""
import json, os, re, subprocess, sys, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); a = sys.argv[1:]
def opt(n, d): return a[a.index(n) + 1] if n in a else d
tag, wd = a[0], a[1]; spps = opt("--spps", "128,96,96,96,80,80,96,128"); sl = opt("--slices", "4"); src = opt("--src", "work/good")
F = [int(x) for x in opt("--frames", "60,250,330,450,580,640,735,870,940,1040,1160,1240,1400,1480,1550,1600,1820,1900,2000,2150").split(",")]
N = [300, 300, 300, 300, 360, 300, 180, 210]; S0 = [1, 301, 601, 901, 1201, 1561, 1861, 2041, 2251]
beat = lambda f: next(i for i in range(8) if f < S0[i + 1])
env = dict(os.environ, SRCDIR=src, TAIL="400"); t0 = time.time()
r = subprocess.run(["tools/gpu.sh", tag, wd, "work/profile/" + tag, "frame", ",".join(map(str, F)), "--size", "3840x2160", "--spp", "64", "--spps", spps, "--slices", sl, "--jpg", "-o", "OUT"], cwd=ROOT, env=env, capture_output=True, text=True)
rec = json.load(open(os.path.join(ROOT, "work/pods", tag + ".json"))); T = [[] for _ in range(8)]
for m in re.finditer(r"frame (\d+) shot \S+ set ([\d.]+)s render ([\d.]+)s", r.stdout): T[beat(int(m[1]))].append(float(m[3]))
if not all(T): print(r.stdout[-2000:], r.stderr[-2000:]); sys.exit(1)
gpu = re.search(r"GPU backend: ([^,]+)", r.stdout); avg = [sum(t) / len(t) for t in T]; film = sum(n * (x + .6) for n, x in zip(N, avg))   # +0.6 s: encode and pipe
out = {"tag": tag, "gpu": rec["gpu"], "rate": rec["rate"], "spps": spps, "slices": sl, "s_per_frame": [round(x, 2) for x in avg], "mean": round(film / 2250, 2), "film_hours": round(film / 3600, 2), "film_cost": round(film / 3600 * rec["rate"], 2), "cents_per_frame": round(film / 2250 * rec["rate"] / 36, 4)}
os.makedirs(os.path.join(ROOT, "work/profile"), exist_ok=True); open(os.path.join(ROOT, "work/profile/results.jsonl"), "a").write(json.dumps(out) + "\n"); print(json.dumps(out, indent=1)); print("wall %.0f s" % (time.time() - t0))
