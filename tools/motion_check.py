"""Finds pops and flicker in a rendered video: python tools/motion_check.py video.mp4
pop score = mean |f[t+1]-2f[t]+f[t-1]| (acceleration of the image) relative to its local median; local = worst 60x60 tile."""
import subprocess, sys, numpy as np
W, H = 480, 270; raw = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", sys.argv[1], "-vf", "scale=%d:%d" % (W, H), "-f", "rawvideo", "-pix_fmt", "gray", "-"], capture_output=True).stdout
f = np.frombuffer(raw, np.uint8).reshape(-1, H, W).astype(np.float32); n = len(f); print("frames", n)
acc = np.abs(f[2:] - 2 * f[1:-1] + f[:-2]); g = acc.mean((1, 2)); t = acc[:, :H // 30 * 30, :W // 30 * 30].reshape(n - 2, H // 30, 30, W // 30, 30).mean((2, 4)); loc = t.reshape(n - 2, -1); cut = {300, 600, 900, 1200, 1560, 1860, 2040}
def med(x, k=15): return np.array([np.median(x[max(0, i - k):i + k + 1]) for i in range(len(x))])
rg = g / (med(g) + .15); rl = loc.max(1); rm = rl / (med(rl) + .6)
bad = [(round(float(rm[i]), 1), round(float(rg[i]), 1), i + 2, tuple(int(v) for v in np.unravel_index(loc[i].argmax(), t.shape[1:]))) for i in range(n - 2) if (rm[i] > 3 or rg[i] > 2.5) and not any(abs(i + 2 - c) <= 2 for c in cut)]
print("suspicious frames (local ratio, global ratio, frame, tile row/col of 30 px at 480x270):"); [print(b) for b in sorted(bad, key=lambda b: b[2])[:80]]
S = [1, 301, 601, 901, 1201, 1561, 1861, 2041, n + 1]
for s in range(8):
    a, b = S[s] - 1, S[s + 1] - 1
    if a + 4 < n: b = min(b, n); d = np.abs(np.diff(f[a:b], axis=0)).mean(); print("shot %d: mean luma %.0f, mean frame diff %.2f, mean image acceleration %.2f, black %.0f%%, clipped %.2f%%" % (s + 1, f[a:b].mean(), d, g[a:b - 2].mean(), 100 * (f[a:b] < 18).mean(), 100 * (f[a:b] > 250).mean()))
