#!/usr/bin/env python3
"""Encodes the exporter's WAV files to AAC and writes index.json.  encode.py <wav folder> <output folder>"""
import csv, json, pathlib, subprocess, sys
import numpy as np

src, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
rows = list(csv.DictReader(open(src / "manifest.tsv"), delimiter="\t"))
RATE = 48000
index = []


def loop_start(m4a, ch, pad, period):
    """Loops carry `pad` spare samples at both ends, so every start point gives the same seamless loop before encoding. After
    encoding the two sides of the seam differ slightly: take the start where they differ least. Steps of 160 samples stay
    whole at 44.1 kHz, and half the pad stays free on both sides for decoders that shift the audio (2112 samples at most)."""
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(m4a), "-f", "f32le", "-"], check=True, capture_output=True).stdout
    x = np.frombuffer(raw, "<f4").reshape(-1, ch)
    miss = lambda a: float(np.abs(x[a - 6:a + 6] - x[a + period - 6:a + period + 6]).max())
    return min(range(pad // 2, pad * 3 // 2 + 1, 160), key=miss)


for r in rows:
    name = r["name"]
    wav, m4a = src / f"{name}.wav", out / f"{name}.m4a"
    # aac_at is Apple's encoder (macOS). ffmpeg's own "aac" also works, with a larger error on hard attacks.
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(wav), "-map_metadata", "-1", "-c:a", "aac_at", "-b:a", "96k",
                    "-movflags", "+faststart", str(m4a)], check=True)
    loop, period, pad = r["loop"] == "1", int(r["period_samples"]), int(r["pad_samples"])
    samples = (wav.stat().st_size - 44) // (2 * int(r["channels"]))
    clip = {"name": name, "file": m4a.name, "seconds": round((period if loop else samples) / RATE, 4), "loop": loop,
            "channels": int(r["channels"]), "gain": float(r["gain"])}
    if loop:
        start = loop_start(m4a, int(r["channels"]), pad, period)
        clip["loopStart"], clip["loopEnd"] = start / RATE, (start + period) / RATE
    index.append(clip)
(out / "index.json").write_text("[\n" + ",\n".join("  " + json.dumps(c) for c in index) + "\n]\n")
keep = {c["file"] for c in index} | {"index.json"}
stale = [p.name for p in out.iterdir() if p.suffix == ".m4a" and p.name not in keep]
total = sum((out / f).stat().st_size for f in keep)
print(f"{len(index)} clips, {total / 1e6:.2f} MB in {out}" + (f"; files not in the index: {stale}" if stale else ""))
