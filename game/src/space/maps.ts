// Loads the film's Earth maps (public/earth, see index.json for the encodings) and derives two maps on the GPU:
// linear city lights with energy-preserving mipmaps, and cloud light (sun visibility, ground shadow, tint) for the current sun.
import * as THREE from 'three/webgpu';
import { TSL, gnoise } from './tsl';
import { ER } from './atmosphere';
const { Fn, If, float, vec2, vec3, vec4, exp, log, sqrt, max, min, clamp, dot, length, sin, cos, pow, abs, floor, mod, sign, mix, smoothstep, uniform, uv, texture, textureLoad, ivec2, int } = TSL;

export const HALF = 2700, FOLD = 2686, TOP = 13;
const S1 = Math.sqrt(.32 / .68 / 3), S3 = S1 ** 3;
/** km -> texture coordinates (row 0 is north). Beyond the edge the map repeats mirrored, so long drifts stay continuous. */
export const foldKm = (km: any) => float(FOLD).sub(abs(mod(km.add(FOLD), 4 * FOLD).sub(2 * FOLD)));
export const foldSign = (km: any) => sign(float(2 * FOLD).sub(mod(km.add(FOLD), 4 * FOLD)));
export const uvFromKm = Fn(([k]: any) => {
  const a = foldKm(k).div(.68 * HALF * 2 * S3).toVar(), e = pow(abs(a).add(sqrt(a.mul(a).add(1))), vec2(1 / 3)).toVar(), w = e.sub(vec2(1).div(e)).mul(sign(a)).mul(S1);
  return vec2(w.x, w.y.negate()).mul(.5).add(.5);
}).setLayout({ name: 'eaUvFromKm', type: 'vec2', inputs: [{ name: 'k', type: 'vec2' }] });
/** d(uv)/d(km) per axis at texture coordinates `t`. */
export const uvPerKm = (t: any) => { const w = t.mul(2).sub(1); return vec2(.5 / HALF).div(w.mul(w).mul(2.04).add(.32)); };
const kmFromUv = (t: any) => { const w = vec2(t.x.mul(2).sub(1), float(1).sub(t.y.mul(2))); return w.mul(w.mul(w).mul(.68).add(.32)).mul(HALF); };

export interface RegionMaps { region: number; cloud: THREE.Texture; cloudn: THREE.Texture; surface: THREE.Texture; ground: THREE.Texture; lights: THREE.Texture; dispose(): void; }

function solid(r: number, g: number, b: number, a = 255): THREE.DataTexture { const t = new THREE.DataTexture(new Uint8Array([r, g, b, a]), 1, 1); t.magFilter = t.minFilter = THREE.LinearFilter; t.needsUpdate = true; return t; }
/** Open ocean without clouds, used until a region has loaded. */
export function blankMaps(): RegionMaps {
  const m = { region: -1, cloud: solid(0, 0, 0), cloudn: solid(128, 128, 255), surface: solid(20, 46, 86), ground: solid(0, 0, 36), lights: solid(0, 0, 0) };
  return { ...m, dispose() { for (const t of [m.cloud, m.cloudn, m.surface, m.ground, m.lights]) t.dispose(); } };
}

export async function loadRegion(renderer: THREE.WebGPURenderer, base: string, region: number, maxSize: number, anisotropy: number, onProgress?: (f: number) => void): Promise<RegionMaps> {
  const ir = await fetch(base + 'index.json'); if (!ir.ok) throw new Error(`Earth maps: ${base}index.json returned ${ir.status}`);
  const index = await ir.json().catch(() => { throw new Error(`Earth maps: ${base}index.json is missing or not JSON`); }), entry = index.regions[String(region)]; if (!entry) throw new Error(`Earth maps: region ${region} is not in index.json`);
  const names = Object.keys(entry.maps), total = names.reduce((s, n) => s + (entry.maps[n].bytes ?? 1), 0); let got = 0;
  const one = async (name: string): Promise<[string, THREE.Texture]> => {
    const f = entry.maps[name], res = await fetch(base + f.file); if (!res.ok || !res.body) throw new Error(`Earth maps: ${f.file} returned ${res.status}`);
    const parts: BlobPart[] = [], rd = res.body.getReader(); for (;;) { const { done, value } = await rd.read(); if (done) break; parts.push(value as BlobPart); got += value.length; onProgress?.(Math.min(1, got / total) * .9); }
    const n = Math.min(f.size, maxSize), opt: ImageBitmapOptions = { colorSpaceConversion: 'none', premultiplyAlpha: 'none' }; if (n < f.size && name !== 'lights') { opt.resizeWidth = opt.resizeHeight = n; opt.resizeQuality = 'high'; }
    const t = new THREE.Texture(await createImageBitmap(new Blob(parts), opt)); t.flipY = false; t.colorSpace = THREE.NoColorSpace; t.magFilter = THREE.LinearFilter; const mip = name !== 'lights';
    t.minFilter = mip ? THREE.LinearMipmapLinearFilter : THREE.NearestFilter; t.generateMipmaps = mip; if (!mip) t.magFilter = THREE.NearestFilter; t.anisotropy = mip ? anisotropy : 1; t.needsUpdate = true; return [name, t];
  };
  const m = Object.fromEntries(await Promise.all(names.map(one))) as Record<string, THREE.Texture>;
  for (const k of ['cloud', 'cloudn', 'surface', 'ground']) { renderer.initTexture(m[k]); await new Promise(r => setTimeout(r)); }
  let rt: THREE.RenderTarget | null = null, lights: THREE.Texture = solid(0, 0, 0);
  if (m.lights) {
    const full = entry.maps.lights.size, n = Math.min(full, maxSize), k = full / n; rt = new THREE.RenderTarget(n, n, { type: THREE.HalfFloatType, format: THREE.RGBAFormat, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, generateMipmaps: true, depthBuffer: false, anisotropy });
    const mat = new THREE.NodeMaterial(); mat.depthTest = mat.depthWrite = false;
    // the image format stores colour at half resolution, so small lamps lose their hue: keep the brightness of each texel, take the hue from its neighbourhood
    const at = (x: any, y: any) => pow(textureLoad(m.lights, ivec2(int(clamp(x, 0, full - 1)), int(clamp(y, 0, full - 1)))).rgb, vec3(2.2)), Y = vec3(.2126, .7152, .0722);
    mat.fragmentNode = Fn(() => {
      const p = floor(uv().mul(n)).mul(k).toVar(), s = float(0).toVar(), c = vec3(1e-7).toVar(); for (let j = 0; j < k; j++) for (let i = 0; i < k; i++) s.addAssign(dot(at(p.x.add(i), p.y.add(j)), Y));
      for (let j = -2; j <= 2; j++) for (let i = -2; i <= 2; i++) c.addAssign(at(p.x.add(i), p.y.add(j)).mul(Math.exp(-(i * i + j * j) / 4)));
      const x = c.b.div(max(c.r, 1e-7)), g = mix(.46, .74, clamp(x.sub(.13).div(.29), 0, 1)).add(clamp(x.sub(.42).div(.83), 0, 1).mul(.41)); c.assign(vec3(c.r, c.r.mul(g), c.b));   // back onto the film's sodium-to-white hue line
      return vec4(c.div(dot(c, Y)).mul(s).mul(24 / (k * k)), 1);
    })();
    const st = THREE.RendererUtils.resetRendererState(renderer, undefined as any); renderer.setRenderTarget(rt); const q = new THREE.QuadMesh(mat); q.render(renderer); THREE.RendererUtils.restoreRendererState(renderer, st);
    lights = rt.texture; mat.dispose(); m.lights.dispose(); (m.lights.image as ImageBitmap).close?.();
  }
  onProgress?.(1);
  return { region, cloud: m.cloud, cloudn: m.cloudn, surface: m.surface, ground: m.ground, lights, dispose() { for (const t of [m.cloud, m.cloudn, m.surface, m.ground]) { t.dispose(); (t.image as ImageBitmap)?.close?.(); } if (rt) rt.dispose(); else lights.dispose(); } };
}

const SLICES = 12;
/** r: sun visibility of the cloud tops, g: sunlight reaching the ground through the clouds, b: tint / 1.4. Redrawn in slices when the sun or the ground track moved. */
export class CloudLight {
  readonly node: any; private rt: THREE.RenderTarget[]; private quad: THREE.QuadMesh; private tex: any; private front = 0; private job = -1; private key = { sun: new THREE.Vector3(9, 9, 9), off: new THREE.Vector2(1e9, 0), region: -2 };
  private uSun = uniform(new THREE.Vector3()); private uOff = uniform(new THREE.Vector2()); private uSlice = uniform(new THREE.Vector2(0, 1));
  constructor(private size: number, anisotropy: number) {
    this.rt = [0, 1].map(() => new THREE.RenderTarget(size, size, { type: THREE.UnsignedByteType, format: THREE.RGBAFormat, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, generateMipmaps: true, mipmapsAutoUpdate: false, depthBuffer: false, anisotropy } as any));
    this.node = texture(this.rt[0].texture); this.tex = texture(solid(0, 0, 0));
    const { uSun, uOff, uSlice, tex } = this, mat = new THREE.NodeMaterial(); mat.depthTest = mat.depthWrite = false;
    const cloud = (km: any) => { const c = tex.sample(uvFromKm(km)).level(0); return vec2(log(max(float(1).sub(c.r), 1 / 512)).mul(-6), c.g.mul(TOP)); };
    mat.fragmentNode = Fn(() => {
      const t = vec2(uSlice.x.add(uv().x.mul(uSlice.y)), uv().y), km = kmFromUv(t).toVar(), rel = km.sub(uOff).toVar(), len = max(length(rel), 1e-3).toVar(), th = len.div(ER).toVar();
      const up = vec3(rel.div(len).mul(sin(th)), cos(th)).toVar(), mus = dot(up, uSun).toVar(), hs = uSun.sub(up.mul(mus)).toVar(), hl = length(hs).toVar(), sd = hs.xy.div(max(length(hs.xy), 1e-3)).toVar();
      const m = cloud(km).toVar(), tn = max(mus, .02).div(max(hl, .05)).toVar(), lit = float(0).toVar();
      // depth below the top at which a ray through the film's density profile has met half an optical thickness; the light is averaged above and below it
      const ramp = max(.5, m.y.mul(.35)).mul(.35).toVar(), dens = max(m.x, .05).div(max(1, m.y.sub(min(.7, m.y.mul(.4))))), seen = min(pow(ramp.mul(ramp).mul(.5).div(dens), 1 / 3), m.y.mul(.55)).toVar();
      for (const [f, share] of [[.55, .55], [1.5, .45]]) { const alt = m.y.sub(seen.mul(f)).toVar(), occ = float(0).toVar(); for (const [s, w] of [[.7, .5], [1.8, .75], [4.5, .75], [11, .75], [26, .75]]) { const hz = alt.add(tn.mul(s)).toVar(), q = cloud(km.add(sd.mul(s))).toVar(); occ.addAssign(smoothstep(-.4, 1.6, q.y.sub(hz)).mul(clamp(q.x.mul(.1), 0, 1)).mul(w).mul(hz.lessThan(16).select(1, 0))); } lit.addAssign(exp(occ.mul(-1.9)).mul(share)); }
      const od = float(0).toVar(); If(mus.greaterThan(.02), () => { for (const z of [1.2, 3.5, 8]) { const q = cloud(km.add(sd.mul(hl.mul(z).div(mus)))).toVar(); od.addAssign(q.x.mul(.12).mul(smoothstep(z - .25, z + .25, q.y))); } });
      const tint = mix(.64, 1.04, clamp(m.x.mul(.1), 0, 1)).mul(gnoise(vec3(km.div(85), 4)).mul(.16).add(gnoise(vec3(km.div(27), 6)).mul(.10)).add(1));
      return vec4(lit, exp(od.negate()), min(tint.div(1.4), 1), 1);
    })();
    this.quad = new THREE.QuadMesh(mat);
  }
  /** Runs at most one slice per frame, or everything at once with `now`. The caller has reset the renderer state. */
  update(renderer: THREE.WebGPURenderer, maps: RegionMaps, sun: THREE.Vector3, off: THREE.Vector2, now = false): void {
    const k = this.key; if (maps.region !== k.region || sun.angleTo(k.sun) > .1 || off.distanceTo(k.off) > 300) now = true;   // a cut in the scene: no time to do it in slices
    if (this.job < 0) { if (!now && sun.angleTo(k.sun) < .006 && off.distanceTo(k.off) < 60) return; k.sun.copy(sun); k.off.copy(off); k.region = maps.region; this.uSun.value.copy(sun); this.uOff.value.copy(off); this.tex.value = maps.cloud; this.job = 0; }
    else if (now) { k.sun.copy(sun); k.off.copy(off); k.region = maps.region; this.uSun.value.copy(sun); this.uOff.value.copy(off); this.tex.value = maps.cloud; this.job = 0; }
    const back = this.rt[1 - this.front], n = this.size; renderer.autoClear = false; renderer.setRenderTarget(back);
    do { const x0 = Math.floor(n * this.job / SLICES), x1 = Math.floor(n * (this.job + 1) / SLICES), a = now ? 0 : x0, b = now ? n : x1; back.viewport.set(a, 0, b - a, n); this.uSlice.value.set(a / n, (b - a) / n); this.quad.render(renderer); this.job = now ? SLICES : this.job + 1; } while (now && this.job < SLICES);
    if (this.job >= SLICES) { (renderer as any).backend.generateMipmaps(back.texture); this.front = 1 - this.front; this.node.value = back.texture; this.job = -1; }
  }
  dispose(): void { this.rt.forEach(r => r.dispose()); (this.quad.material as THREE.Material).dispose(); }
}
