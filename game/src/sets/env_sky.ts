// A small procedural surround for reflections and soft light: black space, the Earth below with cloud, sea and limb.
// It is never drawn as a background; it only feeds scene.environment, and can be replaced by a render of the real Earth.
import * as THREE from 'three/webgpu';
export type SkyKind = 'day' | 'dawn' | 'cabin';
const im = Math.imul, h3 = (x: number, y: number, z: number) => { let h = im(x, 0x8da6b343) ^ im(y, 0xd8163841) ^ im(z, 0xcb1ab31f); h ^= h >>> 16; h = im(h, 0x7feb352d); h ^= h >>> 15; h = im(h, 0x846ca68b); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
const fade = (t: number) => t * t * (3 - 2 * t), lerp = (a: number, b: number, t: number) => a + (b - a) * t, sat = (x: number) => Math.min(1, Math.max(0, x)), ss = (a: number, b: number, x: number) => fade(sat((x - a) / (b - a)));
function vn(x: number, y: number, s: number) { const X = Math.floor(x), Y = Math.floor(y), u = fade(x - X), v = fade(y - Y); return lerp(lerp(h3(X, Y, s), h3(X + 1, Y, s), u), lerp(h3(X, Y + 1, s), h3(X + 1, Y + 1, s), u), v) * 2 - 1; }
function fbm(x: number, y: number, s: number, o = 5) { let a = .5, r = 0; for (let i = 0; i < o; i++) { r += a * vn(x, y, s + i); x = x * 2.03 + 5.1; y = y * 2.03 - 3.7; a *= .5; } return r; }
const RE = 6371, ALT = 420, HOR = -Math.acos(RE / (RE + ALT));   // horizon 20.2 degrees below the level plane
type C = [number, number, number];
// Radiance towards direction (x, y, z) in the station frame, for a sun that gives a white wall the radiance 1.
function day(x: number, y: number, z: number, sun: THREE.Vector3): C {
  const el = Math.asin(z); if (el > HOR) { const h = (el - HOR) * 57.3, a = Math.exp(-h * 1.5) * .8, b = Math.exp(-h * .55) * .25; return [a * .30 + b * .02, a * .55 + b * .10, a * 1.0 + b * .42]; }
  const r = RE + ALT, b = r * z, t = -b - Math.sqrt(Math.max(0, b * b - (r * r - RE * RE))), gx = x * t, gy = y * t, k = 1 / 420, u = gx * k, v = gy * k; const w = fbm(u * .55, v * .55, 11, 3), c0 = fbm(u * .9 + w * 1.3, v * .9 - w * 1.1, 3, 6), c1 = fbm(u * 3.2 + w * 2, v * 3.2, 21, 4); const cloud = sat(ss(-.24, .22, c0 + .30 * c1) * 1.02), thick = ss(.05, .5, c0 + .25 * c1);
  const nz = (z * t + r) / RE, mu = Math.max(0, (gx * sun.x + gy * sun.y) / RE + nz * sun.z), haze = Math.pow(sat(t / 2300), 1.6) * .72 + .06; const sea: C = [.024, .062, .115], cl = lerp(.50, .82, thick); const c: C = [lerp(sea[0], cl, cloud), lerp(sea[1], cl * 1.005, cloud), lerp(sea[2], cl * 1.03, cloud)]; const hz: C = [.46, .58, .76]; return [0, 1, 2].map(i => lerp(c[i], hz[i], haze) * (mu * .92 + .05)) as C;
}
function dawn(x: number, y: number, z: number, sun: THREE.Vector3): C {   // night side, a thin lit limb that burns brightest where the sun comes up
  const el = Math.asin(z), h = (el - HOR) * 57.3, az = Math.max(-1, Math.min(1, (x * sun.x + y * sun.y) / (Math.hypot(x, y) * Math.hypot(sun.x, sun.y) + 1e-6))), near = Math.pow(Math.max(0, (az + 1) / 2), 7), broad = Math.pow(Math.max(0, (az + 1) / 2), 2.2) * .22, k = near * 2.6 + broad; const sky = .004;
  if (h < -.25) { const g = Math.exp((h + .25) * .5) * k * .10; return [.004 + g * 1.0, .005 + g * .5, .009 + g * .3]; } const o = Math.exp(-Math.pow((h - .05) / .42, 2)), m = Math.exp(-Math.pow((h - .75) / .55, 2)), b = Math.exp(-Math.max(0, h - .9) * .85) * ss(.3, 1.2, h); const q = Math.acos(Math.max(-1, Math.min(1, x * sun.x + y * sun.y + z * sun.z))) * 57.3, glow = Math.exp(-q / 2.2) * 6 + Math.exp(-q / 9) * .03; return [k * (o * 1.7 + m * .75 + b * .12) + glow + sky * .55, k * (o * .55 + m * .70 + b * .34) + glow * .86 + sky * .8, k * (o * .10 + m * .75 + b * 1.05) + glow * .66 + sky * 1.35];
}
function cabin(x: number, y: number, z: number): C {   // tug frame: warm tubes overhead, dim walls, cool light through the panes ahead
  const el = Math.asin(z) * 57.3, az = Math.atan2(y, x) * 57.3; let r = .050, g = .046, b = .042; const box = (a: number, e: number, wa: number, we: number, c: C) => { const q = ss(wa * 1.25, wa * .8, Math.abs(((az - a + 540) % 360) - 180)) * ss(we * 1.3, we * .75, Math.abs(el - e)); r += c[0] * q; g += c[1] * q; b += c[2] * q; };
  box(180, 52, 60, 13, [1.5, 1.32, 1.08]); box(75, 24, 26, 5, [1.25, 1.0, .68]); box(-75, 24, 26, 5, [1.25, 1.0, .68]); box(0, 4, 38, 20, [.16, .19, .25]); box(0, -36, 12, 7, [.02, .18, .06]); if (z < -.3) { r *= .6; g *= .6; b *= .6; } return [r, g, b];
}
export function skyTexture(kind: SkyKind, sun = new THREE.Vector3(0, 0, 1), w = kind === 'cabin' ? 128 : 768): THREE.DataTexture {
  const h = w >> 1, d = new Uint16Array(w * h * 4), H = THREE.DataUtils.toHalfFloat; for (let j = 0; j < h; j++) { const e = Math.PI * ((j + .5) / h - .5), cy = Math.sin(e), ce = Math.cos(e); for (let i = 0; i < w; i++) { const a = Math.PI * 2 * ((i + .5) / w - .5), x = ce * Math.cos(a), z = ce * Math.sin(a), c = kind === 'day' ? day(x, cy, z, sun) : kind === 'dawn' ? dawn(x, cy, z, sun) : cabin(x, cy, z), k = (j * w + i) * 4; d[k] = H(c[0]); d[k + 1] = H(c[1]); d[k + 2] = H(c[2]); d[k + 3] = 15360; } }
  const t = new THREE.DataTexture(d, w, h, THREE.RGBAFormat, THREE.HalfFloatType); t.mapping = THREE.EquirectangularReflectionMapping; t.colorSpace = THREE.LinearSRGBColorSpace; t.minFilter = t.magFilter = THREE.LinearFilter; t.wrapS = THREE.RepeatWrapping; t.generateMipmaps = false; t.needsUpdate = true; return t;
}
