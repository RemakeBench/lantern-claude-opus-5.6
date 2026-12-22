// Earth, sky, stars, aurora and sun as seen from orbit: a real-time version of the film's skyEarth() (src/render/earth.h).
// Usage: const e = new Earth(renderer, 'high'); await e.load(p => ...); scene.add(e.object); each frame before rendering: e.update({ time, offsetKm }, camera).
// The world is Z up, `up` points away from the Earth, `east` along the ground track. Output is linear scene-referred radiance in film units.
import * as THREE from 'three/webgpu';
import { TSL } from './tsl';
import { ATM, BETA_R, CLOUD_END, ER, SkyTable, SunTable, TT_N, TT_ROWS, hg, limbTransCPU, sunTransCPU, viewTransTable } from './atmosphere';
import { Aurora } from './aurora';
import { Flare } from './flare';
import { CloudLight, FOLD, RegionMaps, TOP, blankMaps, foldSign, loadRegion, uvFromKm, uvPerKm } from './maps';
import { Stars } from './stars';
import { saturate as sat1, smoothstep as sstep } from './filmmath';
const { Fn, If, Loop, Break, positionGeometry, float, int, vec2, vec3, vec4, exp, log, log2, sqrt, abs, max, min, clamp, dot, length, normalize, atan, pow, mix, smoothstep, varying, uniform, texture, dFdx, cameraProjectionMatrixInverse, cameraWorldMatrix } = TSL;
const PI = Math.PI;

export type EarthQuality = 'low' | 'medium' | 'high';
export interface EarthState {
  /** 0 day side with the cyclone, 1 night side with cities, 2 sunrise. */ region: 0 | 1 | 2;
  /** World direction away from the Earth. */ up: THREE.Vector3;
  /** World direction of local east; the ground track runs this way. */ east: THREE.Vector3;
  /** Point of the regional map below the station, km east and north. Sharp within about 450 km of the centre. */ offsetKm: [number, number];
  /** World direction towards the sun. */ sunDir: THREE.Vector3;
  /** Sun irradiance in film units (red channel). 0 switches the sun off. */ sunRadiance: number;
  /** City light gain; 0 on the day side. */ night: number;
  aurora: number; stars: number;
  /** The exposure the game will apply afterwards. Only used to fade stars, to scale the glare and to keep the sun disc in range. */ exposure: number;
  /** Seconds; animates the aurora. */ time: number;
  /** 0..1 glare and starburst around the sun. */ flare: number;
  // optional extras
  /** Sun colour relative to its red channel. Default: the film's (1, .98, .95). */ sunTint: THREE.Vector3;
  /** Station altitude. The film renders from 420 km although its tablet reads 312 KM; the framing of the sunrise needs 420. */ altitudeKm: number;
  /** 0..1 how much of the sun disc is not hidden by scene geometry (raycast it); fades the glare. */ sunVisible: number;
}

interface Preset { size: number; relief: number; aniso: number; limb: number; veil: boolean; light: number; sky: [number, number, number]; aurora: [number, number, number, number, [number, number], number, number, number]; stars: number; }
const PRESETS: Record<EarthQuality, Preset> = {
  high: { size: 4096, relief: 8, aniso: 4, limb: 8, veil: true, light: 2048, sky: [160, 128, 32], aurora: [4096, 256, 1536, 288, [48, 72], 8, 16, 1], stars: 16000 },
  medium: { size: 4096, relief: 4, aniso: 2, limb: 5, veil: true, light: 1024, sky: [128, 96, 24], aurora: [3072, 192, 1024, 224, [40, 60], 8, 16, 1], stars: 9000 },
  low: { size: 2048, relief: 2, aniso: 1, limb: 0, veil: false, light: 1024, sky: [96, 64, 20], aurora: [2048, 128, 768, 160, [32, 48], 12, 24, 2], stars: 4000 },
};
const v3 = (a: number[]) => vec3(a[0], a[1], a[2]);
const sat = (x: any) => clamp(x, 0, 1), sq = (x: any) => x.mul(x);
const SUN_R = .27 * PI / 180, SUN_OMEGA = 2 * PI * (1 - Math.cos(SUN_R));

export class Earth {
  readonly object = new THREE.Group();
  /** Colour of direct sunlight at the station after the atmosphere, 0..1; use it to tint and fade the game's sun light. */
  readonly sunTransmittance = new THREE.Color(1, 1, 1);
  readonly state: EarthState = { region: 0, up: new THREE.Vector3(0, 0, 1), east: new THREE.Vector3(0, 1, 0), offsetKm: [0, 0], sunDir: new THREE.Vector3(-.2272, -.8263, .5164), sunRadiance: 100, night: 0, aurora: 0, stars: 0, exposure: .05, time: 0, flare: 0, sunTint: new THREE.Vector3(1, .98, .95), altitudeKm: 420, sunVisible: 1 };
  private q: EarthQuality; private maps = new Map<number, Promise<RegionMaps>>(); private ready = new Map<number, RegionMaps>(); private blank = blankMaps(); private cur: RegionMaps = this.blank; private stale = new Set<RegionMaps>(); private auto = true; private dead = false;
  private sky!: SkyTable; private light!: CloudLight; private aur!: Aurora; private stars!: Stars; private flare: Flare; private mesh!: THREE.Mesh; private rs: any = undefined; private zFar: number;
  private ttData = new Uint16Array(TT_N * TT_ROWS * 4); private tt: THREE.DataTexture; private ttKey = ''; private sun = new SunTable();
  private uE = uniform(new THREE.Vector3(1, 0, 0)); private uN = uniform(new THREE.Vector3(0, 1, 0)); private uU = uniform(new THREE.Vector3(0, 0, 1)); private uRo = uniform(ER + 420); private uOff = uniform(new THREE.Vector2()); private uS = uniform(new THREE.Vector3(0, 0, 1)); private uSunW = uniform(new THREE.Vector3(0, 0, 1)); private uSH = uniform(new THREE.Vector3(1, 0, 0));
  private uEL = uniform(new THREE.Vector3(100, 98, 95)); private uNight = uniform(0); private uAur = uniform(0); private uGlint = uniform(1.25); private uMoon = uniform(1); private uDisc = uniform(new THREE.Vector3()); private uAir = uniform(new THREE.Vector3());
  private tC = texture(this.blank.cloud); private tN = texture(this.blank.cloudn); private tS = texture(this.blank.surface); private tG = texture(this.blank.ground); private tL = texture(this.blank.lights); private tT: any;
  private sunL = new THREE.Vector3(); private off = new THREE.Vector2(); private n = new THREE.Vector3(); private e = new THREE.Vector3();

  constructor(private renderer: THREE.WebGPURenderer, quality: EarthQuality = 'high', private base = 'earth/') {
    this.q = quality; this.zFar = renderer.reversedDepthBuffer ? 0 : 1; this.object.name = 'earth';
    this.tt = new THREE.DataTexture(this.ttData, TT_N, TT_ROWS, THREE.RGBAFormat, THREE.HalfFloatType); this.tt.minFilter = this.tt.magFilter = THREE.LinearFilter; this.tT = texture(this.tt);
    this.flare = new Flare(this.zFar); this.object.add(this.flare.mesh); this.build();
  }
  get quality(): EarthQuality { return this.q; }

  /** Loads the maps of the current region. */
  async load(onProgress?: (f: number) => void): Promise<void> { await this.prepare(this.state.region, onProgress); this.use(this.state.region); }
  /** Loads another region in the background, so that a later update({ region }) switches at once. */
  prepare(region: 0 | 1 | 2, onProgress?: (f: number) => void): Promise<void> {
    let p = this.maps.get(region); if (!p) { const s = PRESETS[this.q]; p = loadRegion(this.renderer, this.base, region, s.size, s.aniso, onProgress); this.maps.set(region, p); const mine = p; p.then(m => { if (this.maps.get(region) === mine) this.ready.set(region, m); else m.dispose(); }, () => { if (this.maps.get(region) === mine) this.maps.delete(region); }); } else onProgress?.(1);
    return p.then(() => undefined);
  }
  /** Frees the maps of a region that is not on screen. */
  release(region: 0 | 1 | 2): void { if (this.cur.region === region) return; this.ready.get(region)?.dispose(); this.ready.delete(region); this.maps.delete(region); }
  /** Puts a loaded region on screen at once; a region that is still loading appears when update() finds it ready. */
  private use(region: number): boolean {
    const m = this.ready.get(region); if (!m || this.dead) return false; if (m === this.cur) return true; const old = this.cur; this.cur = m;
    this.tC.value = m.cloud; this.tN.value = m.cloudn; this.tS.value = m.surface; this.tG.value = m.ground; this.tL.value = m.lights; if (this.stale.delete(old)) old.dispose(); return true;
  }

  setQuality(q: EarthQuality): void {
    if (q === this.q) return; const old = PRESETS[this.q], s = PRESETS[q]; this.q = q; this.teardown(); this.build();
    if (old.size !== s.size || old.aniso !== s.aniso) {   // other map sizes: keep the current region on screen until its replacement has loaded, drop the rest
      for (const m of this.ready.values()) if (m === this.cur) this.stale.add(m); else m.dispose();
      this.ready.clear(); this.maps.clear(); void this.prepare(this.state.region).catch(() => undefined);
    }
  }
  private build(): void {
    const s = PRESETS[this.q]; this.sky = new SkyTable(...s.sky); this.light = new CloudLight(s.light, s.aniso); this.aur = new Aurora(...s.aurora); this.stars = new Stars(s.stars, this.uU, this.uRo, this.zFar);
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute([-1, 3, 0, -1, -1, 0, 3, -1, 0], 3));
    const m = new THREE.MeshBasicNodeMaterial(); m.depthWrite = false; m.depthTest = true; m.fog = false; m.toneMapped = false; m.side = THREE.DoubleSide; m.vertexNode = vec4(positionGeometry.xy, this.zFar, 1); m.colorNode = this.shade(s);
    if (this.renderer.logarithmicDepthBuffer) m.depthNode = float(1);
    // opaque and last in its list: the depth test rejects every pixel that the scene already covers
    this.mesh = new THREE.Mesh(g, m); this.mesh.frustumCulled = false; this.mesh.renderOrder = 100000; this.mesh.name = 'earth_sky'; this.object.add(this.mesh, this.stars.mesh);
  }
  private teardown(): void { this.object.remove(this.mesh, this.stars.mesh); this.mesh.geometry.dispose(); (this.mesh.material as THREE.Material).dispose(); this.sky.dispose(); this.light.dispose(); this.aur.dispose(); this.stars.dispose(); this.ttKey = ''; }
  dispose(): void { this.dead = true; this.teardown(); this.object.remove(this.flare.mesh); this.flare.dispose(); this.tt.dispose(); this.sun.texture.dispose(); this.blank.dispose(); for (const m of this.ready.values()) m.dispose(); for (const m of this.stale) m.dispose(); this.ready.clear(); this.stale.clear(); this.maps.clear(); this.object.removeFromParent(); }

  /** Call once per frame before rendering. Runs the small table passes and sets the uniforms. The camera itself is read when the scene is rendered. */
  update(patch: Partial<EarthState>, _camera?: THREE.Camera): void {
    const s = this.state, { up, east, sunDir, sunTint, ...rest } = patch; Object.assign(s, rest); if (up) s.up.copy(up); if (east) s.east.copy(east); if (sunDir) s.sunDir.copy(sunDir); if (sunTint) s.sunTint.copy(sunTint);
    if (!this.use(s.region) && this.auto && !this.maps.has(s.region)) this.prepare(s.region).catch(e => { this.auto = false; console.error(e); });
    const U = this.uU.value.copy(s.up).normalize(), E = this.uE.value.copy(s.east).addScaledVector(U, -s.east.dot(U)).normalize(), N = this.uN.value.crossVectors(U, E), W = this.uSunW.value.copy(s.sunDir).normalize(), S = this.uS.value.set(W.dot(E), W.dot(N), W.dot(U));
    const h = Math.hypot(S.x, S.y); this.uSH.value.set(h > 1e-5 ? S.x / h : 1, h > 1e-5 ? S.y / h : 0, h); this.uRo.value = ER + s.altitudeKm; this.uOff.value.set(s.offsetKm[0], s.offsetKm[1]); this.off.copy(this.uOff.value);
    const L = this.uEL.value.copy(s.sunTint).multiplyScalar(s.sunRadiance), lum = Math.max(1e-3, .2126 * L.x + .7152 * L.y + .0722 * L.z); this.uNight.value = s.night; this.uAur.value = s.aurora; this.uGlint.value = s.region === 2 ? .015 : 1.25; this.uMoon.value = s.region === 2 ? .16 : 1;
    this.uAir.value.set(.30, .62, .22).multiply(L).multiplyScalar(2.6e-6 * s.night / lum);
    // sun: share of the disc above the ground, its colour through the air, disc radiance kept within the range of half floats and bloom
    const el = Math.asin(Math.min(1, Math.max(-1, S.z))), T = [0, 0, 0]; for (let i = 0; i < 7; i++) { const t = limbTransCPU(s.altitudeKm, Math.sin(el + (i - 3) / 3 * .9 * SUN_R)); for (let c = 0; c < 3; c++) T[c] += t[c] / 7; }
    this.sunTransmittance.setRGB(T[0], T[1], T[2]); const ex = Math.max(1e-5, s.exposure), cap = Math.min(1 / SUN_OMEGA, 90 / ex / Math.max(1e-3, s.sunRadiance)); this.uDisc.value.copy(L).multiplyScalar(cap);
    const fl = s.flare * sat1(s.sunVisible) * (s.sunRadiance > 0 ? 1 : 0), vis = Math.max(T[0], T[1]); this.flare.mesh.visible = fl > 1e-3 && vis > 1e-4; if (this.flare.mesh.visible) { this.flare.uSunDir.value.copy(W); const k = fl * L.x / 100 / .2; this.flare.uGlow.value.set(1.10 * T[0], .88 * T[1] * s.sunTint.y, .62 * T[2] * s.sunTint.z).multiplyScalar(k); this.flare.uRays.value.set(1.10, .72, .36).multiplyScalar(fl * Math.min(1, vis * 3) / ex); }
    this.stars.uGain.value = s.stars * sstep(.10, .45, ex); this.stars.mesh.visible = this.stars.uGain.value > 1e-3;
    const tk = `${s.altitudeKm},${s.region}`; if (tk !== this.ttKey) { this.ttKey = tk; viewTransTable(s.altitudeKm, s.region, this.ttData); this.tt.needsUpdate = true; }
    const r = this.renderer; this.rs = THREE.RendererUtils.resetRendererState(r, this.rs);
    try { this.sky.update(r, S, this.uRo.value, s.region); if (S.z > -.45) this.light.update(r, this.cur, S, this.off); r.autoClear = true; if (s.aurora > 0) this.aur.update(r, s.time, this.off, this.uRo.value); }
    finally { THREE.RendererUtils.restoreRendererState(r, this.rs); }
  }

  /** View transmittance. row 0: rays past the limb by sqrt(perigee / 100 km), row 1 (ground) to 2 (clouds) by sqrt(nv), blended by the filter. */
  private trans(row: any, v: any): any { return this.tT.sample(vec2(sat(v).mul(TT_N - 1).add(.5).div(TT_N), float(row).add(.5).div(TT_ROWS))).level(0); }

  private shade(cfg: Preset): any {
    const { uE, uN, uU, uRo, uOff, uS, uSunW, uSH, uEL, uNight, uAur, uGlint, uMoon, uDisc, uAir, tC, tN, tS, tG, tL } = this;
    const view = cameraProjectionMatrixInverse.mul(vec4(positionGeometry.xy, .5, 1)), ray = varying(cameraWorldMatrix.mul(vec4(view.xyz.div(view.w.mul(view.z.div(view.w).negate())), 0)).xyz, 'vEarthRay'), HT = 9.5;
    return Fn(() => {
      const d = normalize(ray).toVar(), dl = vec3(dot(d, uE), dot(d, uN), dot(d, uU)).toVar(), rho = max(length(dl.xy), 1e-6).toVar(), az = dl.xy.div(rho).toVar(), rp = uRo.mul(rho).toVar(), hP = rp.sub(ER).toVar(), b = uRo.mul(dl.z).toVar();
      const D = max(0, float(ER).sub(rp).mul(rp.add(ER))).toVar(), cosPhi = dot(az, uSH.xy), mu = dot(dl, uS).toVar(), L = vec3(0).toVar(), solid = float(0).toVar();
      const tG0 = b.negate().sub(sqrt(D)).toVar(), kmAt = (t: any) => az.mul(atan(t.mul(rho), uRo.add(t.mul(dl.z))).mul(ER)).add(uOff);   // the ray's ground track is a straight line on the map
      const km0 = kmAt(tG0).toVar();
      const el4 = uEL.toVar(), night = uNight, pix = max(length(dFdx(d)), 1e-6).toVar();   // radians per pixel
      // cloud and ground colours shared by both branches
      const cloudColor = (n: any, mus: any, nn: any, vl: any, alt: any, city: any, veil?: any) => {
        const sl = uS.sub(n.mul(mus)), raw = dot(vec3(nn.xy, nn.z.mul(max(mus, .03))), vec3(sl.xy, 1)).div(max(mus, .12)).toVar();
        // the film clamps the slope term to 0.12..1.75. With the sun near the horizon almost every slope hits one of the limits, which reads as contour lines
        // without the film's averaging over depth, so there an S-curve between the same limits replaces the clamp
        const x = raw.sub(.935).toVar(), slope = mix(clamp(raw, .12, 1.75), x.div(sqrt(x.mul(x).add(4))).mul(.815).add(.935), smoothstep(.30, .10, mus)).toVar(), dep = .16;
        const vis = vl.r, fw = hg(mu, .72).mul(3).add(.8), sT = this.sun.sample(alt.add(2.5), mus);
        const full = el4.mul(sT).mul(sat(mus).mul(.29).add(.08).mul(1 - .38 * dep).mul(mix(1, fw, .25))).toVar(), sun = full.mul(vis.mul(.87).add(.13).mul(mix(1, slope, .92)));
        const amb = el4.mul(vec3(.030, .050, .088)).mul(sat(mus.mul(6).add(.15)).mul(1 - .55 * dep).mul(sat(mus.add(.12)))).toVar(), c = sun.add(amb).mul(vl.b.mul(1.4)).toVar();
        if (veil) veil.assign(full.add(amb).mul(vl.b.mul(1.4)).add(vec3(.0300, .0375, .0490).mul(uMoon.mul(night).mul(.36))));
        If(night.greaterThan(0), () => { c.addAssign(vec3(1, .62, .30).mul(city.mul(night).mul(.10).mul(sat(float(.25).sub(mus.mul(3)))))); c.addAssign(vec3(.0300, .0375, .0490).mul(uMoon.mul(night).mul(.35 + .65 * dep).mul(mix(1, slope, .30)).mul(.8))); });
        return c;
      };
      const normalOf = (s: any) => { const xy = s.rg.mul(2).sub(1), f = vec2(foldSign(km0.x), foldSign(km0.y)); return vec3(xy.mul(f), sqrt(max(0, float(1).sub(dot(xy, xy))))); };
      // vertical optical thickness of cloud and cirrus: the film's density profile integrated over height (thin low cloud is eroded, tall cloud is solid)
      const optical = (c: any) => {
        const tau = log(max(float(1).sub(max(c.r.sub(1.2 / 255), 0)), 1 / 512)).mul(-6).toVar(), top = c.g.mul(TOP).toVar(), base = min(.7, top.mul(.4)).toVar();
        return vec2(tau.mul(top.sub(base.mul(.65)).sub(max(.5, top.mul(.35)).mul(.175)).div(max(1, top.sub(base)))).mul(sat(tau.mul(.09).add(.62))), log(max(float(1).sub(max(c.b.sub(1.2 / 255), 0)), 1 / 512)).mul(-.16));
      };

      If(dl.z.lessThan(0).and(hP.lessThan(0)), () => {
        solid.assign(1);
        // pixel footprint on the map: long axis along the view, short axis across it
        const nv = sqrt(D).div(ER).toVar(), uv0 = uvFromKm(km0).toVar(), per = uvPerKm(uv0).toVar(), foot = tG0.mul(pix).toVar(), gx = az.mul(foot.mul(1.5).div(max(nv, .035))).mul(per).toVar(), gy = vec2(az.y.negate(), az.x).mul(foot.mul(1.15)).mul(per).toVar(), lod = log2(max(length(gx).mul(.5).max(length(gy)).mul(cfg.size), 1)).toVar();   // in texels of the largest map
        const get = (t: any, p: any) => cfg.aniso > 1 ? t.sample(p).grad(gx, gy) : t.sample(p).level(lod), s2 = (h: any) => b.negate().sub(sqrt(D.add(h.mul(h.add(2 * ER))))), tTop = s2(float(HT)).toVar(), uv1 = uvFromKm(kmAt(tTop)).toVar(), span = tG0.sub(tTop).toVar(), at = (h: any) => mix(uv0, uv1, tG0.sub(s2(h)).div(span));
        // relief: walk down through the height field until the ray is below the cloud tops
        const hA = float(HT).toVar(), gA = float(HT).toVar(), hHit = float(0).toVar(), top = (h: any, l: any) => tC.sample(at(h)).level(l).g.mul(TOP), graze = smoothstep(.30, .14, nv).toVar();
        If(graze.lessThan(1), () => { Loop({ start: int(1), end: int(cfg.relief), type: 'int', condition: '<=' }, ({ i }: any) => {
          const h = pow(float(1).sub(float(i).div(cfg.relief)), 1.5).mul(HT).toVar(), gap = h.sub(top(h, lod.add(1.2))).toVar();
          If(gap.lessThanEqual(0), () => { hHit.assign(mix(hA, h, gA.div(max(gA.sub(gap), 1e-4)))); Break(); }); hA.assign(h); gA.assign(gap);
        }); });
        If(graze.greaterThan(0), () => { const l = lod.add(2.5), h = top(top(float(1.5), l), l); hHit.assign(mix(hHit, h, graze)); });   // near the horizon the search would step over whole clouds
        const uvC = at(hHit).toVar(), tCl = s2(hHit).toVar(), c = get(tC, uvC).toVar(), od = optical(c).toVar(), A = float(1).sub(exp(od.x.negate().div(max(nv, .1)))).toVar();
        // cirrus is a separate sheet at 11 km, in the sun even where the deck below lies in shadow
        const cir = cfg.veil ? optical(get(tC, at(float(11)))).y : od.y, Ac = float(1).sub(exp(cir.negate().div(max(nv, .1)))).toVar(), veil = vec3(0).toVar();
        const nn = normalOf(get(tN, uvC)).toVar(), vl = get(this.light.node, uvC).toVar(), city = vec3(0).toVar(); If(night.greaterThan(0), () => { city.assign(get(tL, uv0).rgb); });
        const nC = vec3(dl.xy.mul(tCl), uRo.add(dl.z.mul(tCl))).div(hHit.add(ER)).toVar(), cl = cloudColor(nC, dot(nC, uS).toVar(), nn, vl, hHit, dot(city, vec3(.2126, .7152, .0722)), veil).toVar();
        const n = vec3(dl.xy.mul(tG0), uRo.add(dl.z.mul(tG0))).div(ER).toVar(), mus = dot(n, uS).toVar(), surf = vec3(0).toVar();
        If(A.lessThan(.995), () => {
          const g = get(tG, uv0).toVar(), alb = pow(get(tS, uv0).rgb, vec3(2.2)).mul(mix(.25, 1, g.r)), sT = this.sun.sample(float(.1), mus).toVar(), sh = get(this.light.node, uv0).g.toVar();
          surf.assign(alb.mul(el4.mul(sT).mul(sat(mus).mul(sh)).add(el4.mul(vec3(.040, .075, .145)).mul(sat(mus.mul(1.2).add(.08))))).div(PI));
          const sea = float(1).sub(g.r).toVar();
          If(sea.greaterThan(.01).and(mus.greaterThan(-.03)), () => {   // glint on a wind-roughened sea, sky reflection by Fresnel
            const h = normalize(uS.sub(dl)).toVar(), ch = max(1e-3, dot(h, n)), c2 = ch.mul(ch).toVar(), sl2 = .003 + .00512 * 5.5, pd = exp(float(1).sub(c2).div(c2).div(-sl2)).div(c2.mul(c2).mul(PI * sl2)), F = pow(float(1).sub(sat(dot(h, uS))), 5).mul(.98).add(.02);
            surf.addAssign(el4.mul(sT).mul(sea.mul(mus.greaterThan(0).select(1, 0)).mul(sh).mul(F).mul(pd).div(max(nv, .02).mul(4)).mul(uGlint)));
            surf.addAssign(el4.mul(vec3(.030, .050, .085)).mul(sea.mul(pow(float(1).sub(nv), 5).mul(.98).add(.02)).mul(sat(mus.mul(1.5).add(.05)))));
          });
          If(night.greaterThan(0), () => { const nt = sat(float(.10).sub(mus.mul(7))).mul(night).toVar(); surf.addAssign(city.mul(nt)); surf.addAssign(vec3(.0080, .0100, .0135).mul(nt.mul(g.b.mul(g.b).mul(8)))); });
        });
        const v = sqrt(nv).toVar(), lift = max(A.mul(sat(hHit.div(CLOUD_END))), Ac).toVar(), T = this.trans(lift.add(1), v).toVar(), back = mix(mix(surf, cl, A), veil, Ac);
        L.assign(back.mul(T.rgb).add(mix(this.sky.sample(0, v, cosPhi), this.sky.sample(1, v, cosPhi), lift).mul(el4)).add(uAir.mul(T.a)));
      }).ElseIf(dl.z.lessThan(0).and(hP.lessThan(ATM)), () => {
        const v = sqrt(hP.div(ATM)).toVar(), T = this.trans(0, v).toVar(), back = vec3(0).toVar(), limbLift = float(0).toVar();
        if (cfg.limb > 0) If(hP.lessThan(12), () => {   // clouds that stand above the horizon
          const sM = sqrt(float(12).sub(hP).mul(2 * ER)).toVar(), dt = sM.mul(2 / cfg.limb).toVar(), od = float(0).toVar(), tw = float(0).toVar(), ta = float(0).toVar();
          Loop({ start: int(0), end: int(cfg.limb), type: 'int', condition: '<' }, ({ i }: any) => {
            const x = float(i).add(.5).mul(dt).sub(sM).toVar(), alt = hP.add(x.mul(x).div(rp.mul(2))), km = kmAt(x.sub(b)), c = tC.sample(uvFromKm(km)).level(1.5).toVar(), top = c.g.mul(TOP).toVar();
            const o = log(max(float(1).sub(c.rb), 1 / 512)).mul(vec2(-6, -.10)).mul(vec2(smoothstep(0, .6, top.sub(alt)).div(max(top.mul(.7), 1)), exp(sq(alt.sub(11).div(.9)).negate()))), k = o.x.add(o.y).mul(dt).mul(max(abs(km.x), abs(km.y)).lessThan(2 * FOLD).select(1, 0)).toVar();
            const w = float(1).sub(exp(k.negate())).mul(exp(od.negate())); tw.addAssign(w.mul(x)); ta.addAssign(w.mul(alt)); od.addAssign(k);
          });
          const A = float(1).sub(exp(od.negate())).toVar(); If(A.greaterThan(.003), () => { const t = tw.div(A).sub(b).toVar(), nC = normalize(vec3(dl.xy.mul(t), uRo.add(dl.z.mul(t)))).toVar(); back.assign(cloudColor(nC, dot(nC, uS).toVar(), vec3(0, 0, 1), vec3(.45, 1, .60), hP.max(1), float(0)).mul(A)); solid.assign(A); limbLift.assign(sat(ta.div(A).div(CLOUD_END))); });
        });
        // a cloud on the limb is met on the near side, so only the air in front of it counts
        const Li = this.sky.sample(2, v, cosPhi).toVar(); If(solid.greaterThan(.003), () => { Li.assign(mix(Li, mix(this.sky.sample(0, float(0), cosPhi), this.sky.sample(1, float(0), cosPhi), limbLift), solid.mul(.8))); T.assign(vec4(this.trans(limbLift.add(1), float(0)).rgb, T.a)); });
        L.assign(back.mul(T.rgb).add(Li.mul(el4)).add(uAir.mul(T.a)));
      });
      If(uAur.greaterThan(0).and(dl.z.lessThan(.03)).and(dl.z.greaterThan(-.57)), () => { L.addAssign(this.aur.mixNode(dl, az).mul(uAur)); });
      // sun disc
      const off = length(d.sub(uSunW)).toVar(); If(off.lessThan(SUN_R * 1.6).and(dl.z.greaterThan(0).or(hP.greaterThan(0))), () => {
        const w = pix.mul(.7), T = dl.z.lessThan(0).select(pow(this.trans(0, sqrt(sat(hP.div(ATM)))).rgb, vec3(1 / .7)), vec3(1)); L.addAssign(uDisc.mul(T).mul(smoothstep(float(SUN_R).add(w), float(SUN_R).sub(w), off)).mul(float(1).sub(solid)));
      });
      return vec4(L, 1);
    })();
  }
}
export { sunTransCPU, limbTransCPU, BETA_R };
