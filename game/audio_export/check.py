#!/usr/bin/env python3
"""Measures every clip and draws the spectrogram sheets.  check.py <wav folder> <m4a folder> <sheet folder>
Clips are measured twice: the exporter's WAV, and the AAC file decoded again with ffmpeg."""
import json, pathlib, re, subprocess, sys, tempfile
import numpy as np
from PIL import Image, ImageDraw

wavs, m4as, sheets = map(pathlib.Path, sys.argv[1:4])
RATE = 48000
db = lambda x: 20 * np.log10(max(float(x), 1e-9))
def read(path, ch):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-f", "f32le", "-"], check=True, capture_output=True).stdout
    return np.frombuffer(raw, "<f4").reshape(-1, ch).astype(float)
def loudness(path):
    t = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path), "-af", "ebur128", "-f", "null", "-"], capture_output=True, text=True).stderr
    return float(re.findall(r"I:\s+(-?[\d.]+) LUFS", t)[-1])
def seam(x, a, b):
    """Sample jump and slope jump where playback goes from sample b-1 back to a, and the largest values inside the loop."""
    y = np.concatenate([x[a:b], x[a:a + 4]]); d1, d2 = np.abs(np.diff(y, axis=0)), np.abs(np.diff(y, 2, axis=0)); n = b - a
    return d1[n - 1].max(), d1[:n - 1].max(), d2[n - 2:n].max(), d2[:n - 2].max()

clips, bad = json.loads((m4as / "index.json").read_text()), []
print(f"{'clip':22}{'sec':>7}{'peak':>7}{'rms':>7}{'DC':>9}{'end quiet':>10}{'aac peak':>9}{'aac err':>8}")
for c in clips:
    w, m = read(wavs / (c["name"] + ".wav"), c["channels"]), read(m4as / c["file"], c["channels"])
    pk, rms, dc = np.abs(w).max(), np.sqrt((w ** 2).mean()), np.abs(w.mean(0)).max()
    loud = np.nonzero(np.abs(w).max(1) > 10 ** (-60 / 20) * pk)[0]; quiet = (len(w) - 1 - loud[-1]) / RATE
    k = min(len(w), len(m)); err = np.sqrt(((w[:k] - m[:k]) ** 2).mean()) / rms
    print(f"{c['name']:22}{len(w) / RATE:7.2f}{db(pk):7.1f}{db(rms):7.1f}{dc:9.5f}{quiet * 1000:8.0f}ms{db(np.abs(m).max()):9.1f}{db(err):8.1f}")
    if not np.isfinite(w).all() or pk >= .99 or np.abs(m).max() >= .99: bad.append(c["name"] + " clips")
    if dc > .002: bad.append(c["name"] + " DC")
    if not c["loop"] and (quiet > .15 or abs(w[0]).max() > .002 or abs(w[-1]).max() > .002): bad.append(c["name"] + " edges")
    if not c["loop"] and not -12.6 <= db(pk) <= -2.9 : bad.append(c["name"] + " level")
print(f"\n{'loop':22}{'sec':>6}{'LUFS':>7}{'peak':>7} | {'wav: jump':>10}{'max':>9}{'slope':>9}{'max':>9} | {'aac: jump':>10}{'max':>9}{'slope':>9}{'max':>9}")
for c in clips:
    if not c["loop"]: continue
    a, b = round(c["loopStart"] * RATE), round(c["loopEnd"] * RATE); w, m = read(wavs / (c["name"] + ".wav"), c["channels"]), read(m4as / c["file"], c["channels"]); l = loudness(m4as / c["file"]); s, t = seam(w, a, b), seam(m, a, b)
    print(f"{c['name']:22}{c['seconds']:6.1f}{l:7.1f}{db(np.abs(w).max()):7.1f} | {s[0]:10.5f}{s[1]:9.5f}{s[2]:9.5f}{s[3]:9.5f} | {t[0]:10.5f}{t[1]:9.5f}{t[2]:9.5f}{t[3]:9.5f}")
    if t[0] > t[1] or t[2] > t[3]: bad.append(c["name"] + " seam")
    if not -30.6 <= l <= -23.4: bad.append(c["name"] + " loudness")
print("\nproblems:", bad or "none")

W, H, PADX, LAB = 300, 150, 8, 16
with tempfile.TemporaryDirectory(dir=sheets) as tmp:
    for part, sel in (("loops", [c for c in clips if c["loop"]]), ("oneshots", [c for c in clips if not c["loop"]])):
        cols = 4 if part == "loops" else 7; rows = -(-len(sel) // cols)
        sheet = Image.new("RGB", (cols * (W + PADX), rows * (H + LAB + PADX)), "black"); draw = ImageDraw.Draw(sheet)
        for i, c in enumerate(sel):
            png = pathlib.Path(tmp) / "s.png"
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(m4as / c["file"]), "-lavfi", f"aformat=channel_layouts=mono,showspectrumpic=s={2 * W}x1024:legend=0:fscale=log:start=30:stop=12000:drange=80:color=intensity", str(png)], check=True)
            x, y = i % cols * (W + PADX), i // cols * (H + LAB + PADX); sheet.paste(Image.open(png).convert("RGB").resize((W, H)), (x, y + LAB)); draw.text((x + 2, y + 2), f"{c['name']}  {c['seconds']:.2f} s", fill="white")
        sheet.save(sheets / f"spectrograms_{part}.png"); print("wrote", sheets / f"spectrograms_{part}.png", sheet.size)
