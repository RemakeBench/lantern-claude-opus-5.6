// The film's star field (earth.h: stars). The same hashed cells are listed once on the CPU and drawn as small additive quads.
import * as THREE from 'three/webgpu';
import { TSL } from './tsl';
import { ER } from './atmosphere';
import { hash1, u01 } from './filmmath';
const { Fn, attribute, positionGeometry, float, vec2, vec3, vec4, exp, max, sqrt, dot, smoothstep, varying, uniform, cameraProjectionMatrix, cameraViewMatrix, viewportSize } = TSL;
const imul = Math.imul, rawHash3 = (x: number, y: number, z: number) => hash1(imul(x, 0x8da6b343) ^ imul(y, 0xd8163841) ^ imul(z, 0xcb1ab31f));

/** Returns the `count` strongest stars: direction (3), angular radius, colour (3). */
function starList(count: number): Float32Array {
  const all: number[][] = [];
  for (let l = 0; l < 2; l++) {
    const f = l ? 260 : 110, thr = l ? .35 : .12, k = l ? 5.2 : 9, reach = l ? .36 : .22, gain = l ? .5 : 1, R = Math.ceil(f) + 1;
    for (let x = -R; x < R; x++) for (let y = -R; y < R; y++) {
      const near = Math.hypot(Math.max(0, x < 0 ? -x - 1 : x), Math.max(0, y < 0 ? -y - 1 : y)); if (near > f + reach) continue; const far = Math.hypot(Math.max(Math.abs(x), Math.abs(x + 1)), Math.max(Math.abs(y), Math.abs(y + 1)));
      const z1 = Math.ceil(Math.sqrt(Math.max(0, (f + reach) ** 2 - near * near))), z0 = Math.max(0, Math.floor(Math.sqrt(Math.max(0, (f - reach) ** 2 - far * far))) - 1);
      for (const s of [1, -1]) for (let a = z0; a <= z1; a++) {
        const z = s > 0 ? a : -a - 1, h = rawHash3(x, y, z), m = u01(hash1(h)); if (m >= thr) continue;
        const px = x + (h & 1023) / 1023, py = y + ((h >>> 10) & 1023) / 1023, pz = z + ((h >>> 20) & 1023) / 1023, r = Math.hypot(px, py, pz), e = (r - f) * k; if (e * e > 3.5) continue;
        const b = ((m / thr) ** 6 + .03) * Math.exp(-e * e) * gain, w = 1 / (k * f); all.push([b * w * w, px / r, py / r, pz / r, w, b, u01(hash2(h, 3))]);
      }
    }
  }
  all.sort((p, q) => q[0] - p[0]); const n = Math.min(count, all.length), out = new Float32Array(n * 8);
  for (let i = 0; i < n; i++) { const [, x, y, z, w, b, t] = all[i]; out.set([x, y, z, w, b * (1 + (.72 - 1) * t), b * (.78 + (.84 - .78) * t), b * (.58 + (1 - .58) * t), 0], i * 8); }
  return out;
}
const hash2 = (a: number, b: number) => hash1(a ^ ((hash1(b) + 0x9e3779b9 + (a << 6) + (a >>> 2)) >>> 0));

export class Stars {
  readonly mesh: THREE.Mesh; readonly uGain = uniform(0); private uUp: any; private uRo: any;
  constructor(count: number, uUp: any, uRo: any, zFar: number) {
    this.uUp = uUp; this.uRo = uRo; const d = starList(count), g = new THREE.InstancedBufferGeometry(), b = new THREE.InstancedInterleavedBuffer(d, 8);
    g.setAttribute('position', new THREE.Float32BufferAttribute([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0], 3)); g.setIndex([0, 1, 2, 0, 2, 3]); g.setAttribute('sDir', new THREE.InterleavedBufferAttribute(b, 4, 0)); g.setAttribute('sCol', new THREE.InterleavedBufferAttribute(b, 4, 4)); g.instanceCount = d.length / 8;
    const m = new THREE.MeshBasicNodeMaterial(); m.transparent = true; m.blending = THREE.AdditiveBlending; m.depthWrite = false; m.fog = false; m.toneMapped = false; m.side = THREE.DoubleSide;
    const s = attribute('sDir', 'vec4'), col = attribute('sCol', 'vec4'), E = 2.2;
    const size = Fn(() => { const p = float(cameraProjectionMatrix.element(1).element(1)), px = s.w.mul(p).mul(viewportSize.y).mul(.5).toVar(), w = max(px, .62); return vec2(w, px.mul(px).div(w.mul(w))); })();
    const vS = size.toVar();
    m.vertexNode = Fn(() => {
      const c = cameraProjectionMatrix.mul(vec4(cameraViewMatrix.mul(vec4(s.xyz, 0)).xyz, 1)).toVar(), z = dot(s.xyz, this.uUp), hP = this.uRo.mul(sqrt(max(0, float(1).sub(z.mul(z))))).sub(ER), hide = z.lessThan(0).and(hP.lessThan(2));
      const o = positionGeometry.xy.mul(E).mul(vS.x).mul(2).div(viewportSize.xy); return hide.select(vec4(2, 2, 2, 1), vec4(c.xy.add(o.mul(c.w)), c.w.mul(zFar), c.w));
    })();
    const vTint = varying(Fn(() => { const z = dot(s.xyz, this.uUp), hP = this.uRo.mul(sqrt(max(0, float(1).sub(z.mul(z))))).sub(ER); return col.rgb.mul(vS.y).mul(z.lessThan(0).select(smoothstep(2, 45, hP), 1)); })()), vQ = varying(positionGeometry.xy.mul(E));
    m.colorNode = Fn(() => vec4(vTint.mul(exp(dot(vQ, vQ).negate())).mul(this.uGain), 1))();
    this.mesh = new THREE.Mesh(g, m); this.mesh.frustumCulled = false; this.mesh.renderOrder = -1000; this.mesh.name = 'earth_stars'; void vec3;
  }
  dispose(): void { this.mesh.geometry.dispose(); (this.mesh.material as THREE.Material).dispose(); }
}
