// node bake/test/denoise_error.mjs <bake with --raw> <reference with --raw --no-denoise>   relative error of the raw and the denoised atlas, split into chart rims and interiors
import { readFileSync } from 'node:fs'; const [a, r] = process.argv.slice(2); const J = JSON.parse(readFileSync(`${a}/bake.json`)), N = J.atlas; const f32 = f => { const b = readFileSync(f); return new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)); };
const h2f = h => { const s = h & 0x8000 ? -1 : 1, e = h >> 10 & 31, m = h & 1023; return e ? s * 2 ** (e - 15) * (1 + m / 1024) : s * m * 2 ** -24; };
const m1 = readFileSync(`${a}/mask.u8`), m2 = readFileSync(`${r}/mask.u8`), rim = new Uint8Array(N * N); for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) { if (m1[y * N + x] !== 1) continue; for (let j = -2; j <= 2; j++) for (let i = -2; i <= 2; i++) { const p = x + i, q = y + j; if (p < 0 || q < 0 || p >= N || q >= N || m1[q * N + p] !== 1) rim[y * N + x] = 1; } }
for (const g of Object.keys(J.layers)) {
  const raw = f32(`${a}/raw_${g}.f32`), ref = f32(`${r}/raw_${g}.f32`), b = readFileSync(`${a}/irr_${g}.bin`), den = new Uint16Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)); const S = [[0, 0, 0, 0], [0, 0, 0, 0]], bias = [0, 0];
  for (let i = 0; i < N * N; i++) { if (m1[i] !== 1 || m2[i] !== 1) continue; const k = rim[i], R = ref[3 * i + 1], d = h2f(den[4 * i + 1]); S[k][0] += R; S[k][1] += Math.abs(raw[3 * i + 1] - R); S[k][2] += Math.abs(d - R); S[k][3]++; bias[k] += d - R; }
  console.log(g.padEnd(10), ['interior', 'rim'].map((n, k) => `${n}: raw ${(100 * S[k][1] / S[k][0]).toFixed(2)}%  denoised ${(100 * S[k][2] / S[k][0]).toFixed(2)}%  bias ${(100 * bias[k] / S[k][0]).toFixed(2)}% (${S[k][3]} texels)`).join('   '));
}
