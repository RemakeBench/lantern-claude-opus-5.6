// CPU copies of the film's hash and noise functions (src/core/math.h). Bit-exact hashes, so seeds give the same result as in the film.
const imul = Math.imul;
export const hash1 = (x: number): number => { x ^= x >>> 16; x = imul(x, 0x7feb352d); x ^= x >>> 15; x = imul(x, 0x846ca68b); return (x ^ (x >>> 16)) >>> 0; };
export const hash3 = (x: number, y: number, z: number): number => hash1(imul(x, 0x8da6b343) ^ imul(y, 0xd8163841) ^ imul(z, 0xcb1ab31f));
export const u01 = (h: number): number => (h >>> 8) / 16777216;
export function gnoise(px: number, py: number, pz: number): number {
  const fx = Math.floor(px), fy = Math.floor(py), fz = Math.floor(pz), x = px - fx, y = py - fy, z = pz - fz;
  const s = (t: number) => t * t * t * (t * (t * 6 - 15) + 10), u = s(x), v = s(y), w = s(z), k = 2 / 1023;
  const g = (i: number, j: number, l: number) => { const h = hash3(fx + i, fy + j, fz + l); return ((h & 1023) * k - 1) * (x - i) + (((h >>> 10) & 1023) * k - 1) * (y - j) + (((h >>> 20) & 1023) * k - 1) * (z - l); };
  const m = (a: number, b: number, t: number) => a + (b - a) * t;
  return m(m(m(g(0, 0, 0), g(1, 0, 0), u), m(g(0, 1, 0), g(1, 1, 0), u), v), m(m(g(0, 0, 1), g(1, 0, 1), u), m(g(0, 1, 1), g(1, 1, 1), u), v), w) * 1.35;
}
export const saturate = (x: number): number => Math.min(1, Math.max(0, x));
export const smoothstep = (a: number, b: number, x: number): number => { const t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); };
