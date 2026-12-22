// The film's two folded aurora curtains. Two amortised passes: the curtains' footprint on the ground plan (noise), then a view panorama
// (azimuth x elevation around local north) that integrates the light along each ray. The Earth shader only looks up the panorama.
import * as THREE from 'three/webgpu';
import { TSL, gnoise } from './tsl';
import { ER } from './atmosphere';
const { Fn, If, Loop, float, int, vec2, vec3, vec4, exp, sqrt, abs, max, min, clamp, sin, cos, asin, pow, floor, fract, mix, smoothstep, uniform, uv, texture, atan } = TSL;

const FX = 3200, WIN = [[-290, 290], [-160, 780]];           // footprint: x around the station, y relative to the auroral oval, km
export const AZ = 1.4, EL0 = -.60, EL1 = .03;                 // panorama range, radians
const sat = (x: any) => clamp(x, 0, 1), sq = (x: any) => x.mul(x), yc = (x: any) => float(1130).sub(sq(x.div(1000)).mul(72));

export class Aurora {
  readonly mixNode: any; private foot: THREE.RenderTarget; private pano: THREE.RenderTarget[]; private qF: THREE.QuadMesh; private qP: THREE.QuadMesh;
  private uT = uniform(0); private uOff = uniform(new THREE.Vector2()); private uRo = uniform(ER + 420); private uSlice = uniform(new THREE.Vector2(0, 1)); private uMix = uniform(0);
  private tA: any; private tB: any; private a = 0; private b = 1; private c = 2; private job = 0; private ready = false; private tick = 0; private lastT = -1e9;
  constructor(private FW: number, private FH: number, private PW: number, private PH: number, steps: [number, number], private JF = 8, private JP = 16, private every = 1) {
    const o = { type: THREE.HalfFloatType, format: THREE.RGBAFormat, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter, depthBuffer: false, generateMipmaps: false } as const;
    this.foot = new THREE.RenderTarget(FW, FH * 2, o); this.pano = [0, 1, 2].map(() => new THREE.RenderTarget(PW, PH, o)); this.tA = texture(this.pano[0].texture); this.tB = texture(this.pano[1].texture);
    const mat = (n: any) => { const m = new THREE.NodeMaterial(); m.depthTest = m.depthWrite = false; m.fragmentNode = n; return new THREE.QuadMesh(m); };
    this.qF = mat(this.footNode()); this.qP = mat(this.panoNode(steps));
    // lookup by local direction; az is the horizontal unit vector
    this.mixNode = (dl: any, az: any) => {
      const a = atan(az.x, az.y), e = asin(clamp(dl.z, -1, 1)), p = vec2(a.div(2 * AZ).add(.5), float(EL1).sub(e).div(EL1 - EL0)).toVar();
      const edge = smoothstep(0, .08, p.x).mul(smoothstep(1, .92, p.x)).mul(smoothstep(0, .05, p.y)).mul(smoothstep(1, .97, p.y));
      return mix(this.tA.sample(p).level(0).rgb, this.tB.sample(p).level(0).rgb, this.uMix).mul(edge);
    };
  }
  private suv(): any { return vec2(this.uSlice.x.add(uv().x.mul(this.uSlice.y)), uv().y); }
  private footNode(): any {
    const T = this.uT, FH = this.FH;
    return Fn(() => {
      const p = this.suv().toVar(), k = floor(p.y.mul(2)).toVar(), k1 = k.greaterThan(.5).toVar(), v = clamp(fract(p.y.mul(2)).mul(FH).sub(.5).div(FH - 1), 0, 1);
      const x = this.uOff.x.add(p.x.mul(2).sub(1).mul(FX)).toVar(), yr = mix(k1.select(WIN[1][0], WIN[0][0]), k1.select(WIN[1][1], WIN[0][1]), v), y = yc(x).add(yr).toVar();
      const s = x.div(1000).toVar(), yy = y.div(1000).toVar(), n = (a: any, b: any, c: any) => gnoise(vec3(a, b, c));
      const c = k1.select(n(s.mul(.8), 2, 6).mul(240).add(310), float(0));
      const dy = yr.sub(c).add(n(s.mul(1.9), yy.mul(1.5), T.mul(.010).add(k.mul(7)).add(3)).mul(205)).add(n(s.mul(7.3), yy.mul(5), T.mul(.022).add(k).add(8)).mul(70)).add(n(s.mul(27), yy.mul(16), T.mul(.05).add(k).add(1)).mul(18)).toVar();
      const wd = k.mul(8).add(15), o = vec4(0).toVar();
      s.addAssign(yy.mul(.35));
      const edge = n(s.mul(4), k.add(4), T.mul(.03)).mul(44).add(n(s.mul(19), k.add(6), T.mul(.06)).mul(15)).add(n(s.mul(70), k.add(9), T.mul(.12)).mul(7));
      const ray = max(0, n(s.mul(62), T.mul(.22), k.add(5))).mul(.7).add(max(0, n(s.mul(190), T.mul(.3), 2)).mul(.26).add(.10)).add(.5);   // finest rays: a view ray crosses about two of them inside a curtain, so most of their contrast averages out
      const br = pow(sat(n(s.mul(2.6), T.mul(.05), k.add(11)).mul(1.7).add(n(s.mul(9), T.mul(.08), k.add(21)).mul(.75)).add(.42)), 1.35).mul(1.75).add(.10);
      const rd = max(0, n(s.mul(11), T.mul(.05), k.add(9)).add(.4));
      o.assign(vec4(exp(sq(dy.div(wd)).negate()).mul(br).mul(k1.select(.45, 1)), edge, ray, rd));
      return o;
    })();
  }
  private panoNode(steps: [number, number]): any {
    const { uOff, uRo, FH } = this, tF = texture(this.foot.texture);
    return Fn(() => {
      const p = this.suv(), az = p.x.sub(.5).mul(2 * AZ).toVar(), el = mix(float(EL1), float(EL0), p.y).toVar(), sn = sin(az).toVar(), cs = cos(az).toVar(), z = float(Math.PI / 2).sub(el).toVar(), rp = uRo.mul(sin(z)).toVar();
      const L = vec3(0).toVar(), thP = z.sub(Math.PI / 2).toVar(), ground = rp.lessThan(ER).and(el.lessThan(0)).toVar();
      const thMax = ground.select(thP, z.sub(asin(min(rp.div(ER + 420), 1)))).toVar();   // ground, or leaving the shell on the far side
      for (let k = 0; k < 2; k++) {
        const N = steps[k], A = sq(sn).mul(72e-6), B = cs.add(uOff.x.mul(sn).mul(144e-6)).toVar(), C0 = uOff.y.sub(1130).add(sq(uOff.x).mul(72e-6));
        const S = (tgt: number) => { const C = C0.sub(tgt).toVar(); return C.mul(-2).div(max(B.add(sqrt(max(0, B.mul(B).sub(A.mul(C).mul(4))))), .02)); };
        const a = clamp(S(WIN[k][0]), 0, ER).div(ER).toVar(), b = min(clamp(S(WIN[k][1]), 0, ER).div(ER), thMax).toVar();
        If(b.greaterThan(a).and(B.greaterThan(.05)), () => {
          const dth = b.sub(a).div(N).toVar();
          Loop({ start: int(0), end: int(N), type: 'int', condition: '<' }, ({ i }: any) => {
            const th = a.add(float(i).add(.5).mul(dth)).toVar(), sg = max(sin(z.sub(th)), 1e-4).toVar(), alt = rp.div(sg).sub(ER).toVar();
            If(alt.greaterThan(88).and(alt.lessThan(420)), () => {
              const gx = uOff.x.add(sn.mul(th).mul(ER)), gy = uOff.y.add(cs.mul(th).mul(ER)), v = gy.sub(yc(gx)).sub(WIN[k][0]).div(WIN[k][1] - WIN[k][0]);
              const f = tF.sample(vec2(gx.sub(uOff.x).div(2 * FX).add(.5), clamp(v, 0, 1).mul(FH - 1).add(.5).div(FH).add(k).mul(.5))).level(0).toVar();
              If(f.x.greaterThan(.004), () => {
                const h = alt.sub(f.y).toVar(), ray = f.z, lo = smoothstep(76, 146, h), gr = lo.mul(exp(h.sub(100).negate().div(ray.mul(ray).mul(44).add(13))));
                const rd = smoothstep(112, 225, h).mul(exp(max(0, h.sub(210)).negate().div(f.w.mul(46).add(38)))).mul(float(1).sub(smoothstep(300, 415, h))), pk = exp(sq(h.sub(96).div(5)).negate());
                const col = mix(vec3(.16, 1, .40), vec3(.42, 1, .62), sat(ray.sub(.9))).mul(gr.mul(ray)).add(vec3(.60, .16, .22).mul(rd.mul(.115).mul(ray.mul(.5).add(.5)))).add(vec3(.42, .85, .30).mul(smoothstep(95, 135, h).mul(exp(max(0, h.sub(130)).div(-34))).mul(.16).mul(ray))).add(vec3(.55, .15, .6).mul(pk.mul(.12)));
                L.addAssign(col.mul(f.x.mul(rp.div(sg.mul(sg))).mul(dth).mul(.0112 * .82)));
              });
            });
          });
        });
      }
      return vec4(L, 1);
    })();
  }
  private slice(r: THREE.WebGPURenderer, q: THREE.QuadMesh, t: THREE.RenderTarget, i: number, n: number): void {
    const x0 = Math.floor(t.width * i / n), x1 = Math.floor(t.width * (i + 1) / n); t.viewport.set(x0, 0, x1 - x0, t.height); this.uSlice.value.set(x0 / t.width, (x1 - x0) / t.width); r.setRenderTarget(t); q.render(r);
  }
  private step(r: THREE.WebGPURenderer, i: number): void { if (i < this.JF) this.slice(r, this.qF, this.foot, i, this.JF); else this.slice(r, this.qP, this.pano[this.c], i - this.JF, this.JP); }
  private bind(): void { this.tA.value = this.pano[this.a].texture; this.tB.value = this.pano[this.b].texture; }
  /** One slice every `every` frames. Two finished panoramas are cross-faded while the third is being drawn. The caller has reset the renderer state. */
  update(r: THREE.WebGPURenderer, time: number, off: THREE.Vector2, ro: number): void {
    r.autoClear = false; const JOBS_F = this.JF, JOBS = this.JF + this.JP;
    if (!this.ready || Math.abs(time - this.lastT) > 5 || off.distanceTo(this.uOff.value) > 80) {
      this.uT.value = time; this.uOff.value.copy(off); this.uRo.value = ro; for (let i = 0; i < JOBS_F; i++) this.step(r, i);
      this.c = this.a; for (let i = JOBS_F; i < JOBS; i++) this.step(r, i); this.b = this.a; this.c = (this.a + 1) % 3; this.job = 0; this.uMix.value = 0; this.ready = true; this.lastT = time; this.bind(); return;
    }
    if (time === this.lastT) return;
    if (++this.tick % this.every) { this.uMix.value = (this.job + (this.tick % this.every) / this.every) / JOBS; this.lastT = time; return; }
    if (this.job === 0) { this.uT.value = time + (time - this.lastT > 0 ? .4 : 0); this.uOff.value.copy(off); this.uRo.value = ro; }
    this.lastT = time; this.step(r, this.job++); this.uMix.value = this.job / JOBS;
    if (this.job === JOBS) { const free = this.a === this.b ? [0, 1, 2].find(i => i !== this.b && i !== this.c)! : this.a; this.a = this.b; this.b = this.c; this.c = free; this.job = 0; this.uMix.value = 0; this.bind(); }
  }
  dispose(): void { this.foot.dispose(); this.pano.forEach(p => p.dispose()); (this.qF.material as THREE.Material).dispose(); (this.qP.material as THREE.Material).dispose(); }
}
