// The film's atmosphere (src/render/earth.h) in two forms: CPU code for sun colour and view transmittance, and one small GPU table of
// in-scattered light. Seen from a fixed altitude the in-scatter depends only on two angles, so the table replaces the film's ray march.
import * as THREE from 'three/webgpu';
import { TSL } from './tsl';
import { smoothstep } from './filmmath';
const { Fn, If, Loop, float, int, vec2, vec3, vec4, exp, log, sqrt, abs, max, min, clamp, dot, floor, fract, uniform, uv, texture } = TSL;

export const ER = 6371, ATM = 100, HR = 8, HM = 1.2, BM = .0032, BMA = .00036;
export const BETA_R = [.005802, .013558, .0331], BETA_O = [.000650, .001881, .000085];
/** Altitude at which rays that meet clouds stop collecting air light, km. */
export const CLOUD_END = 4;
const PI = Math.PI;

function chapCPU(X: number, h: number, c: number): number {
  const q = Math.sqrt(X + h); if (c >= 0) return q / (q * c + 1) * Math.exp(-h);
  const x0 = Math.sqrt(Math.max(0, 1 - c * c)) * (X + h); return 2 * Math.sqrt(x0) * Math.exp(Math.min(X - x0, 40)) - q / (1 - q * c) * Math.exp(-h);
}
/** Transmittance towards the sun from altitude `alt` km, zenith cosine `mu`. */
export function sunTransCPU(alt: number, mu: number): [number, number, number] {
  const r = ER + alt; if (mu < 0 && r * Math.sqrt(Math.max(0, 1 - mu * mu)) < ER - 2) return [0, 0, 0];
  const a = chapCPU(ER / HR, alt / HR, mu) * HR, b = chapCPU(ER / HM, alt / HM, mu) * HM, oz = 15 / Math.max(.10, Math.abs(mu) + .06) * (mu < 0 ? 1.7 : 1) * Math.exp(-((Math.max(0, alt - 25) / 14) ** 2)) * .55;
  return [0, 1, 2].map(k => Math.exp(-(BETA_R[k] * a + (BM + BMA) * b + BETA_O[k] * oz))) as [number, number, number];
}
/** Transmittance of the limb for a direction with zenith cosine `mu`, seen from `alt` km (film: skySunT). 0 behind the ground, 1 above the air. */
export function limbTransCPU(alt: number, mu: number): [number, number, number] {
  if (mu > 0) return [1, 1, 1]; const rp = (ER + alt) * Math.sqrt(Math.max(0, 1 - mu * mu)), h = rp - ER; if (h < 0) return [0, 0, 0]; if (h > ATM) return [1, 1, 1];
  const a = Math.sqrt(2 * PI * rp * HR) * Math.exp(-h / HR), b = Math.sqrt(2 * PI * rp * HM) * Math.exp(-h / HM), o = 130 * Math.exp(-(((h - 22) / 14) ** 2));
  return [0, 1, 2].map(k => Math.exp(-(BETA_R[k] * a + (BM + BMA) * b + BETA_O[k] * o))) as [number, number, number];
}
/** Extra high aerosol layers of the sunrise region. */
const haze2 = (h: number) => .030 * Math.exp(-(((h - 15.5) / 1.3) ** 2)) + .009 * Math.exp(-(((h - 24) / 2.2) ** 2));

export const TT_N = 256;
export const TT_ROWS = 3;
/** View transmittance table, three rows (0: rays past the limb, by sqrt(perigee / 100 km); 1: rays to the ground, by sqrt(nv); 2: like 1 but ending at CLOUD_END).
 *  rgb = exp(-0.70 tau) as in the film, a = airglow integral in km. */
export function viewTransTable(alt: number, region: number, out: Uint16Array): void {
  const ro = ER + alt;
  for (let row = 0; row < TT_ROWS; row++) for (let i = 0; i < TT_N; i++) {
    const v = i / (TT_N - 1), nv = v * v, rEnd = row === 2 ? ER + CLOUD_END : ER, rp = row !== 0 ? ER * Math.sqrt(1 - nv * nv) : ER + ATM * v * v, b = -Math.sqrt(Math.max(0, ro * ro - rp * rp));
    const half = Math.sqrt(Math.max(0, (ER + ATM) ** 2 - rp * rp)), t0 = Math.max(0, -b - half), te = row !== 0 ? -b - Math.sqrt(Math.max(0, rEnd * rEnd - rp * rp)) : -b + half;
    let R = 0, M = 0, O = 0, G = 0; const N = 160; const w = 160, tp = Math.min(Math.max(-b, t0), te), ua = -Math.log(1 - (t0 - tp) / w), ub = Math.log(1 + (te - tp) / w);
    const inv = (u: number) => tp + (u < 0 ? -w * (Math.exp(-u) - 1) : w * (Math.exp(u) - 1)); let prev = t0;
    for (let k = 0; k < N; k++) {
      const tn = k === N - 1 ? te : inv(ua + (ub - ua) * (k + 1) / N), s = inv(ua + (ub - ua) * (k + .5) / N) + b, ds = tn - prev; prev = tn;
      const h = Math.max(0, Math.sqrt(rp * rp + s * s) - ER); R += Math.exp(-h / HR) * ds; M += (Math.exp(-h / HM) + (region === 2 ? haze2(h) : 0)) * ds; O += Math.max(0, 1 - Math.abs(h - 25) / 15) * ds; G += Math.exp(-(((h - 92) / 13) ** 2)) * ds;
    }
    const o = (row * TT_N + i) * 4; for (let c = 0; c < 3; c++) out[o + c] = THREE.DataUtils.toHalfFloat(Math.exp(-.70 * (BETA_R[c] * R + (BM + BMA) * M + BETA_O[c] * O))); out[o + 3] = THREE.DataUtils.toHalfFloat(G);
  }
}

/** Table of sunTransCPU for the surface shader: x by sqrt(mu), y by sqrt(altitude), 0.1 to 16 km. The planet's shadow gets a soft edge. Half floats, linear filter. */
export class SunTable {
  static readonly W = 256; static readonly H = 24; readonly texture: THREE.DataTexture; private node: any;
  constructor() {
    const { W, H } = SunTable, d = new Uint16Array(W * H * 4); for (let j = 0; j < H; j++) for (let i = 0; i < W; i++) { const y = j / (H - 1), x = i / (W - 1), alt = .1 + 15.9 * y * y, mu = 1.16 * x * x - .16, rp = (ER + alt) * Math.sqrt(1 - mu * mu), edge = mu < 0 ? smoothstep(ER - 2, ER + 4, rp) : 1, t = sunTransCPU(alt, mu).map(q => q * edge); for (let c = 0; c < 4; c++) d[(j * W + i) * 4 + c] = THREE.DataUtils.toHalfFloat(c < 3 ? t[c] : 1); }
    this.texture = new THREE.DataTexture(d, W, H, THREE.RGBAFormat, THREE.HalfFloatType); this.texture.minFilter = this.texture.magFilter = THREE.LinearFilter; this.texture.needsUpdate = true; this.node = texture(this.texture);
  }
  sample(alt: any, mu: any): any { const { W, H } = SunTable; return this.node.sample(vec2(sqrt(clamp(mu.add(.16).div(1.16), 0, 1)).mul(W - 1).add(.5).div(W), sqrt(clamp(alt.sub(.1).div(15.9), 0, 1)).mul(H - 1).add(.5).div(H))).level(0).rgb; }
}

const sq = (x: any) => x.mul(x);
const chap = Fn(([X, h, c]: any) => {
  const q = sqrt(X.add(h)).toVar(), r = float(0).toVar();
  If(c.greaterThanEqual(0), () => { r.assign(q.div(q.mul(c).add(1)).mul(exp(h.negate()))); })
    .Else(() => { const x0 = sqrt(max(0, float(1).sub(c.mul(c)))).mul(X.add(h)).toVar(); r.assign(sqrt(x0).mul(2).mul(exp(min(X.sub(x0), 40))).sub(q.div(float(1).sub(q.mul(c))).mul(exp(h.negate())))); });
  return r;
}).setLayout({ name: 'eaChap', type: 'float', inputs: [{ name: 'X', type: 'float' }, { name: 'h', type: 'float' }, { name: 'c', type: 'float' }] });
/** GPU version of sunTransCPU. */
export const sunTrans = Fn(([alt, mu]: any) => {
  const t = vec3(0).toVar(), r = alt.add(ER);
  If(mu.greaterThanEqual(0).or(r.mul(sqrt(max(0, float(1).sub(mu.mul(mu))))).greaterThanEqual(ER - 2)), () => {
    const a = chap(float(ER / HR), alt.div(HR), mu).mul(HR), b = chap(float(ER / HM), alt.div(HM), mu).mul(HM);
    const oz = float(15 * .55).div(max(.10, abs(mu).add(.06))).mul(mu.lessThan(0).select(1.7, 1)).mul(exp(sq(max(0, alt.sub(25)).div(14)).negate()));
    t.assign(exp(vec3(...BETA_R).mul(a).add(b.mul(BM + BMA)).add(vec3(...BETA_O).mul(oz)).negate()));
  });
  return t;
}).setLayout({ name: 'eaSunTrans', type: 'vec3', inputs: [{ name: 'alt', type: 'float' }, { name: 'mu', type: 'float' }] });
/** Henyey-Greenstein phase function. */
export const hg = (mu: any, g: number) => { const d = max(float(1 + g * g).sub(mu.mul(2 * g)), 1e-6); return float((1 - g * g) / (4 * PI)).div(d.mul(sqrt(d))); };

/** Air light for a sun irradiance of 1. Three tiles side by side in v: 0 rays ending on the ground, 1 rays ending on clouds, 2 rays past the limb. */
export class SkyTable {
  readonly W: number; readonly H: number; readonly target: THREE.RenderTarget;
  readonly uSun = uniform(new THREE.Vector3(0, 0, 1)); readonly uRo = uniform(ER + 420); readonly uRegion2 = uniform(0); readonly uMulti = uniform(.0175);
  private quad: THREE.QuadMesh; private key = '';
  constructor(W: number, H: number, steps: number) {
    this.W = W; this.H = H;
    this.target = new THREE.RenderTarget(W, H * 3, { type: THREE.HalfFloatType, format: THREE.RGBAFormat, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter, depthBuffer: false, generateMipmaps: false });
    const m = new THREE.NodeMaterial(); m.depthTest = m.depthWrite = false; m.fragmentNode = this.node(steps); this.quad = new THREE.QuadMesh(m);
  }
  private node(steps: number): any {
    const { W, H, uSun, uRo, uRegion2, uMulti } = this;
    return Fn(() => {
      const p = uv(), tile = floor(p.y.mul(3)).toVar(), v = clamp(fract(p.y.mul(3)).mul(H).sub(.5).div(H - 1), 0, 1).toVar(), u = clamp(p.x.mul(W).sub(.5).div(W - 1), 0, 1);
      const cosPhi = float(1).sub(u.mul(u).mul(2)), nv = v.mul(v).toVar(), miss = tile.greaterThan(1.5).toVar();
      const rp = miss.select(float(ER).add(nv.mul(ATM)), sqrt(max(0, float(1).sub(nv.mul(nv)))).mul(ER)).toVar(), rho = rp.div(uRo).toVar(), dz = sqrt(max(0, float(1).sub(rho.mul(rho)))).negate().toVar(), b = uRo.mul(dz).toVar();
      const half = sqrt(max(0, float(ER + ATM).sub(rp).mul(rp.add(ER + ATM)))), rEnd = tile.greaterThan(.5).select(float(ER + CLOUD_END), float(ER));
      const t0 = max(0, b.negate().sub(half)).toVar(), te = miss.select(b.negate().add(half), b.negate().sub(sqrt(max(0, rEnd.sub(rp).mul(rEnd.add(rp)))))).toVar();
      const mu = dz.mul(uSun.z).add(rho.mul(sqrt(max(0, float(1).sub(uSun.z.mul(uSun.z))))).mul(cosPhi)).toVar();
      const pr = mu.mul(mu).add(1).mul(3 / (16 * PI)).mul(1).toVar(), pm = hg(mu, .78).mul(.85).add(hg(mu, .2).mul(.15)).toVar();
      const w = 160, tp = clamp(b.negate(), t0, te).toVar(), ua = log(float(1).sub(t0.sub(tp).div(w))).negate().toVar(), ub = log(te.sub(tp).div(w).add(1)).toVar();
      const inv = (x: any) => tp.add(x.lessThan(0).select(exp(x.negate()).sub(1).mul(-w), exp(x).sub(1).mul(w)));
      const tau = vec3(0).toVar(), Li = vec3(0).toVar(), prev = t0.toVar(), bR = vec3(...BETA_R), bO = vec3(...BETA_O);
      Loop({ start: int(0), end: int(steps), type: 'int', condition: '<' }, ({ i }: any) => {
        const f = float(i), tn = f.greaterThan(steps - 1.5).select(te, inv(ua.add(ub.sub(ua).mul(f.add(1).div(steps))))).toVar(), t = inv(ua.add(ub.sub(ua).mul(f.add(.5).div(steps)))).toVar(), ds = max(0, tn.sub(prev)).toVar(); prev.assign(tn);
        const s = t.add(b), r = sqrt(rp.mul(rp).add(s.mul(s))).toVar(), h = max(0, rp.sub(ER).add(s.mul(s).div(r.add(rp)))).toVar();
        const dr = exp(h.div(-HR)).toVar(), dm = exp(h.div(-HM)).add(uRegion2.mul(exp(sq(h.sub(15.5).div(1.3)).negate()).mul(.030).add(exp(sq(h.sub(24).div(2.2)).negate()).mul(.009)))).toVar(), dzz = max(0, float(1).sub(abs(h.sub(25)).div(15)));
        const ext = bR.mul(dr).add(dm.mul(BM + BMA)).add(bO.mul(dzz)).toVar(), tm = tau.add(ext.mul(ds.mul(.5))); 
        const ms = uRo.mul(uSun.z).add(t.mul(mu)).div(r).toVar(), sT = sunTrans(h, ms);
        const sc = bR.mul(vec3(.97, 1.10, .94)).mul(dr.mul(pr)).add(dm.mul(pm).mul(BM)), multi = bR.mul(dr).add(dm.mul(BM)).mul(uMulti.mul(clamp(ms.mul(2.5).add(.35), 0, 1)));
        Li.addAssign(exp(tm.negate()).mul(sc.mul(sT).add(multi.mul(vec3(.78, 1, .98)).mul(clamp(ms.mul(3).add(.5), 0, 1)))).mul(ds)); tau.addAssign(ext.mul(ds));
      });
      return vec4(Li, 1);
    })();
  }
  /** Texture lookup. tile 0..2, v in 0..1, cosPhi = cosine of the azimuth between the ray and the sun. */
  sample(tile: number, v: any, cosPhi: any): any {
    const u = sqrt(max(0, float(1).sub(cosPhi).mul(.5)));
    return texture(this.target.texture, vec2(u.mul(this.W - 1).add(.5).div(this.W), clamp(v, 0, 1).mul(this.H - 1).add(.5).div(this.H).add(tile).div(3))).level(0).rgb;
  }
  /** Redraws the table if the sun, altitude or region changed. The caller has reset the renderer state. */
  update(renderer: THREE.WebGPURenderer, sun: THREE.Vector3, ro: number, region: number): boolean {
const key = `${ro.toFixed(2)},${region}`; if (key === this.key && sun.distanceTo(this.uSun.value) < 4e-4) return false; this.key = key;   // 0.02 degrees
    this.uSun.value.copy(sun); this.uRo.value = ro; this.uRegion2.value = region === 2 ? 1 : 0; this.uMulti.value = region === 0 ? .0175 : .024; renderer.setRenderTarget(this.target); this.quad.render(renderer); return true;
  }
  dispose(): void { this.target.dispose(); (this.quad.material as THREE.Material).dispose(); }
}
