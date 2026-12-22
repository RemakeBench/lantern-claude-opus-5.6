// Packs a bake for the game:  node tools/bakepack.mjs [level folder = work/level] [bake folder = work/bake_out] [target = public/light] [--quality 92]
// Light layers are lossless WebP by default: lossy WebP stores colour at half resolution, which cost the red layer 12% (lossless 1.4%) and bleeds over chart edges.
//   <group>.webp   irradiance as sqrt(E / range), 8 bits per channel, whole atlas, row 0 = v 0.   E = range * rgb * rgb
//   d.webp         dominant light direction in level axes, d * 0.5 + 0.5; its length says how directional the light is (0..1)
//   ao.webp        ambient occlusion (grey)
//   cubes.bin      float32: groups in order, points x 6 directions (+X -X +Y -Y +Z -Z) x RGB irradiance
//   probe_<name>_<group>.bin   half float RGBA 256 x 128, three.js equirect layout, row 0 = v 0 (DataTexture, flipY false), axes three (x, y, z) = level (x, z, -y)
//   index.json     where every instance sits in the atlas, ranges, probes
import sharp from 'sharp';
import { mkdirSync, readFileSync, readdirSync, statSync, unlinkSync, writeFileSync } from 'node:fs';
const [LEVEL = 'work/level', BAKE = 'work/bake_out', OUT = 'public/light'] = process.argv.slice(2).filter((a, i, all) => a !== '--quality' && all[i - 1] !== '--quality'), qi = process.argv.indexOf('--quality'), Q = qi > 0 ? +process.argv[qi + 1] : 0;
const L = JSON.parse(readFileSync(`${LEVEL}/level.json`)), B = JSON.parse(readFileSync(`${BAKE}/bake.json`)), N = B.atlas, groups = Object.keys(B.layers);
if (N !== (L.atlas ?? 4096)) throw new Error(`the bake has a ${N} atlas, the level wants ${L.atlas}: bake again`);
mkdirSync(OUT, { recursive: true }); for (const f of readdirSync(OUT)) if (/\.(webp|bin|json)$/.test(f)) unlinkSync(`${OUT}/${f}`);
const typed = (file, T) => { const b = readFileSync(file); return new T(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)); };
const H2F = new Float32Array(65536); for (let h = 0; h < 65536; h++) { const s = h & 0x8000 ? -1 : 1, e = h >> 10 & 31, m = h & 1023; H2F[h] = e === 31 ? 65504 * s : e ? s * 2 ** (e - 15) * (1 + m / 1024) : s * m * 2 ** -24; }
const f32 = new Float32Array(1), u32 = new Uint32Array(f32.buffer);
const F2H = v => { f32[0] = Math.min(65504, Math.max(0, v)); const x = u32[0], e = (x >> 23 & 255) - 112, m = x & 0x7fffff; if (e <= 0) return e < -10 ? 0 : (m | 0x800000) + (1 << 13 - e) >> 14 - e; return Math.min(0x7bff, (e << 10) + (m + 0x1000 >> 13)); };
const size = f => statSync(`${OUT}/${f}`).size, index = { atlas: N, groups, rects: {} }; let bytes = 0; const done = (f, note = '') => { const s = size(f); bytes += s; console.log(f.padEnd(26), `${(s / 1e6).toFixed(2)} MB`, note); };

const pad0 = L.pad ?? 0; let last = 0;
L.instances.forEach((q, i) => { if (!q.lm) return; const p = q.lm.pad ?? pad0, id = q.id ?? String(i); if (index.rects[id]) throw new Error(`instance id ${id} is used twice`); index.rects[id] = [(q.lm.x + p) / N, (q.lm.y + p) / N, (q.lm.size - 2 * p) / N]; last = Math.max(last, q.lm.y + q.lm.size); });

for (const g of groups) {
  const h = typed(`${BAKE}/${B.layers[g].file}`, Uint16Array), peak = []; for (let i = 0; i < h.length; i += 4) if (H2F[h[i + 3]] === 1) peak.push(Math.max(H2F[h[i]], H2F[h[i + 1]], H2F[h[i + 2]]));
  const p = Float32Array.from(peak).sort(), range = Math.max(1e-6, p[Math.min(p.length - 1, Math.floor(p.length * .9995))] ?? 1), px = new Uint8Array(N * N * 3), lut = new Uint8Array(65536); for (let k = 0; k < 65536; k++) lut[k] = Math.round(255 * Math.sqrt(Math.min(1, Math.max(0, H2F[k]) / range)));
  for (let i = 0, o = 0; i < h.length; i += 4) { px[o++] = lut[h[i]]; px[o++] = lut[h[i + 1]]; px[o++] = lut[h[i + 2]]; }
  const f = `${g}.webp`; await sharp(px, { raw: { width: N, height: N, channels: 3 } }).webp(Q ? { quality: Q, smartSubsample: true, effort: 4 } : { lossless: true, effort: 4 }).toFile(`${OUT}/${f}`);
  const back = await sharp(`${OUT}/${f}`).raw().toBuffer(); let e = 0, s = 0; for (let i = 0; i < N * N; i++) if (H2F[h[4 * i + 3]] === 1) { for (let c = 0; c < 3; c++) { const t = Math.min(range, H2F[h[4 * i + c]]), v = back[3 * i + c] / 255; e += Math.abs(v * v * range - t); s += t; } }
  index[g] = f; index[`range${g.toUpperCase()}`] = +range.toPrecision(6); done(f, `range ${range.toPrecision(4)}, brightest texel ${p.at(-1)?.toPrecision(4)}, packing error ${(100 * e / s).toFixed(2)}% of the mean`);
}
await sharp(`${BAKE}/dir.png`).removeAlpha().webp({ quality: 90, smartSubsample: true, effort: 4 }).toFile(`${OUT}/d.webp`); index.d = 'd.webp'; done('d.webp');
await sharp(`${BAKE}/ao.png`).greyscale().webp({ quality: 85, effort: 4 }).toFile(`${OUT}/ao.webp`); index.ao = 'ao.webp'; done('ao.webp');

if (B.cubes) { writeFileSync(`${OUT}/cubes.bin`, Buffer.concat(groups.map(g => readFileSync(`${BAKE}/${B.cubes.files[g]}`)))); index.cubes = 'cubes.bin'; index.cubeCount = B.cubes.count; done('cubes.bin', `${B.cubes.count} points`); }

// Probes: baked in the layout named in bake.json with level axes, resampled here to three.js axes.
const [W, H] = B.probeSize, PW = 256, PH = 128, TAU = 2 * Math.PI; index.probes = [];
const srcUv = B.probeLayout === 'zup' ? (x, y, z) => [Math.atan2(y, x) / TAU + .5, Math.acos(Math.min(1, Math.max(-1, z))) / Math.PI] : (x, y, z) => [Math.atan2(z, x) / TAU + .5, Math.asin(Math.min(1, Math.max(-1, y))) / Math.PI + .5];
for (const p of B.probes) {
  const entry = { zone: p.name, pos: p.pos };
  for (const g of groups) {
    const s = typed(`${BAKE}/${p.files[g]}`, Uint16Array), o = new Uint16Array(PW * PH * 4), S = 4; const at = (i, j, c) => H2F[s[4 * (Math.min(H - 1, Math.max(0, j)) * W + (i % W + W) % W) + c]];
    for (let y = 0; y < PH; y++) for (let x = 0; x < PW; x++) { const a = [0, 0, 0]; for (let j = 0; j < S; j++) for (let i = 0; i < S; i++) {
      const ph = ((x + (i + .5) / S) / PW - .5) * TAU, el = ((y + (j + .5) / S) / PH - .5) * Math.PI, tx = Math.cos(el) * Math.cos(ph), ty = Math.sin(el), tz = Math.cos(el) * Math.sin(ph), [u, v] = srcUv(tx, -tz, ty);   // three (x, y, z) -> level (x, -z, y)
      const fx = u * W - .5, fy = v * H - .5, i0 = Math.floor(fx), j0 = Math.floor(fy), kx = fx - i0, ky = fy - j0; for (let c = 0; c < 3; c++) a[c] += (at(i0, j0, c) * (1 - kx) + at(i0 + 1, j0, c) * kx) * (1 - ky) + (at(i0, j0 + 1, c) * (1 - kx) + at(i0 + 1, j0 + 1, c) * kx) * ky; }
      const q = 4 * (y * PW + x); for (let c = 0; c < 3; c++) o[q + c] = F2H(a[c] / S / S); o[q + 3] = 0x3c00; }
    const f = `probe_${p.name}_${g}.bin`; writeFileSync(`${OUT}/${f}`, Buffer.from(o.buffer)); entry[g] = f; bytes += size(f);
  }
  index.probes.push(entry);
}
if (index.probes.length) { index.probeSize = [PW, PH]; console.log(`${index.probes.length} probes x ${groups.length} groups, ${PW} x ${PH}`); }
writeFileSync(`${OUT}/index.json`, JSON.stringify(index)); console.log(`${Object.keys(index.rects).length} instances, atlas used down to row ${last} of ${N}, ${(bytes / 1e6).toFixed(1)} MB in ${OUT}`);
