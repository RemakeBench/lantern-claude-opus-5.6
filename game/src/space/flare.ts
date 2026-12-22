// Sun glare fitted to the film's bloom and starburst (src/render/post.h run on a lone sun disc at 3840 x 2160): a power-law halo and twelve
// unequal rays. Drawn over the scene, in exposed units, then divided by the exposure so that the output stays scene-linear.
import * as THREE from 'three/webgpu';
import { TSL } from './tsl';
const { Fn, positionGeometry, float, vec2, vec3, vec4, exp, max, min, pow, dot, length, smoothstep, varying, uniform, cameraProjectionMatrix, cameraViewMatrix, viewportSize } = TSL;
// [angle in degrees, length as a fraction of a 16:9 frame width, gain]
const ARMS = [[11, .0638, .681], [41, .0189, .352], [71, .046, .981], [101, .0294, .247], [131, .0508, .58], [161, .0203, .457], [191, .078, .505], [221, .0272, .484], [251, .0483, .866], [281, .0205, .432], [311, .0754, .894], [341, .0306, .482]];

export class Flare {
  readonly mesh: THREE.Mesh; readonly uSunDir = uniform(new THREE.Vector3(0, 0, 1)); readonly uGlow = uniform(new THREE.Vector3()); readonly uRays = uniform(new THREE.Vector3());
  constructor(zFar: number) {
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute([-1, 3, 0, -1, -1, 0, 3, -1, 0], 3));
    const m = new THREE.MeshBasicNodeMaterial(); m.transparent = true; m.blending = THREE.AdditiveBlending; m.depthWrite = m.depthTest = false; m.fog = false; m.toneMapped = false; m.side = THREE.DoubleSide;
    const c = cameraProjectionMatrix.mul(vec4(cameraViewMatrix.mul(vec4(this.uSunDir, 0)).xyz, 1)).toVar(), asp = viewportSize.x.div(viewportSize.y);
    m.vertexNode = Fn(() => { const n = c.xy.div(max(c.w, 1e-4)).abs(); return c.w.greaterThan(1e-4).and(max(n.x, n.y).lessThan(1.25)).select(vec4(positionGeometry.xy, zFar, 1), vec4(2, 2, 2, 1)); })();   // nothing is drawn while the sun is out of frame
    const q = varying(positionGeometry.xy.sub(c.xy.div(max(c.w, 1e-4))).mul(vec2(asp, 1)).mul(.5 * 9 / 16)), on = varying(Fn(() => { const n = c.xy.div(max(c.w, 1e-4)).abs(); return smoothstep(1.25, .98, max(n.x, n.y)); })());
    m.colorNode = Fn(() => {
      const r = length(q).toVar(), core = r.mul(r).add(.0013 * .0013), glow = pow(core.div(.0234 * .0234), -1.23).mul(2.7).mul(exp(r.mul(r).mul(-4))).toVar(), rays = float(0).toVar();
      for (const [deg, len, gain] of ARMS) { const a = deg * Math.PI / 180, u = vec2(-Math.cos(a), Math.sin(a)), al = dot(q, u).toVar(), ac = q.x.mul(u.y).sub(q.y.mul(u.x)); rays.addAssign(exp(max(al, 0).div(-len).sub(ac.mul(ac).div(.0017 * .0017)).sub(min(al, 0).mul(min(al, 0)).div(.0017 * .0017))).mul(.0095 * gain / len)); }
      return vec4(this.uGlow.mul(min(glow, 400)).add(this.uRays.mul(rays)).mul(on), 1); void vec3;
    })();
    this.mesh = new THREE.Mesh(g, m); this.mesh.frustumCulled = false; this.mesh.renderOrder = 100000; this.mesh.name = 'earth_flare'; this.mesh.visible = false;
  }
  dispose(): void { this.mesh.geometry.dispose(); (this.mesh.material as THREE.Material).dispose(); }
}
