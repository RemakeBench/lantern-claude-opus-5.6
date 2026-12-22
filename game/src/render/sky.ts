// Which Earth hangs outside in each beat, with the values of the matching film shot.
import * as THREE from 'three/webgpu';
import { Earth } from '../space/earth'; import { settings, onSettings } from '../core/settings'; import type { Game } from '../game/game';
const V = (x: number, y: number, z: number) => new THREE.Vector3(x, y, z);
export class Sky {
  earth: Earth; private drift = 0; private region = -1; sunDir = V(0, 0, 1); private ray = new THREE.Raycaster(); private vis = 1; private visT = 0;
  constructor(r: THREE.WebGPURenderer) { this.earth = new Earth(r, settings.quality); onSettings(() => this.earth.setQuality(settings.quality)); }
  load(p?: (v: number) => void) { return this.earth.load(p); }
  prepare(region: 0 | 1 | 2) { this.earth.prepare(region); }
  update(g: Game, dt: number) {
    const e = this.earth, b = g.beat; if (e.object.parent !== g.scene) g.scene.add(e.object); this.drift += dt; const t = g.time; const set = (region: 0 | 1 | 2, s: any) => { if (region !== this.region) { this.region = region; this.drift = 0; } this.last = { region, time: t, flare: 0, aurora: 0, stars: 0, night: 0, sunVisible: 1, ...s }; e.update(this.last, g.cam); this.sunDir.copy(s.sunDir); g.sunDir.copy(s.sunDir); };
    const run = (km: number, lo: number, hi: number, slow = 1) => lo + ((this.drift * 7.6 * slow + km - lo) % (hi - lo)); const day = V(1, .944, .859);
    if (b === 'title') set(0, { up: V(0, 0, 1), east: V(.1, 1, 0), sunDir: V(-.22, -.8, .5).normalize(), sunRadiance: 142, sunTint: day, offsetKm: [Math.min(60, -40 + this.drift * 1.6), 0], exposure: .047 });
    else if (b === 'dock') set(0, { up: V(0, 0, 1), east: V(-.7, .7, 0), sunDir: V(.62, -.42, .58).normalize(), sunRadiance: 100, offsetKm: [run(-120, -300, 440, .3), 0], exposure: .055 });
    else if (['corridor', 'bay', 'seam'].includes(b) && g.player.pos.x < 14) set(0, { up: V(-.75, .10, .65).normalize(), east: V(0, 1, 0), sunDir: V(.36, .78, .52).normalize(), sunRadiance: 46, offsetKm: [run(-200, -400, 440, .35), 0], exposure: .11 });
    else if (b === 'end_abort' || b === 'credits') { const k = THREE.MathUtils.clamp(g.bt / 15, 0, 1), el = THREE.MathUtils.lerp(-20.35, -17.7, k) * Math.PI / 180, h = V(-.76, .65, 0).normalize(); this.occlusion(g, dt); set(2, { up: V(0, 0, 1), east: V(-1, .2, 0), sunDir: V(h.x * Math.cos(el), h.y * Math.cos(el), Math.sin(el)), sunRadiance: 100, offsetKm: [7.6 * g.bt, 0], night: 14, exposure: .30 - .10 * Math.min(1, g.bt / 6), flare: 1, sunVisible: this.vis }); }
    else if (b === 'end_deorbit') { const el = THREE.MathUtils.lerp(-19.0, -17.0, THREE.MathUtils.clamp(g.bt / 40, 0, 1)) * Math.PI / 180, h = V(-.2588, -.9659, 0); this.occlusion(g, dt); set(2, { up: V(0, 0, 1), east: V(-1, .2, 0), sunDir: V(h.x * Math.cos(el), h.y * Math.cos(el), Math.sin(el)), sunRadiance: 100, offsetKm: [7.6 * g.bt, 0], night: 14, exposure: .20, flare: .9, sunVisible: this.vis }); }
    else { const d = g.dusk, el = THREE.MathUtils.lerp(-.12, -.40, d); set(1, { up: V(-.18, 0, 1).normalize(), east: V(0, -1, 0), sunDir: V(-.72, .60, el).normalize(), sunRadiance: 17 + 60 * d, sunTint: V(1, .647 + .3 * d, .318 + .6 * d), offsetKm: [run(-40, -420, 430, .8), -500], night: 3 + 4.6 * d, aurora: .6 + 2.4 * d, stars: .38 * d, exposure: 1.5 - .5 * d }); }
  }
  private last: any = {};
  // The real Earth in the mirror and the metal, taken once when an outside beat starts.
  capture(g: Game, r: THREE.WebGPURenderer) { const k = g.beat === 'title' || g.beat === 'dock' ? 'day' : g.beat === 'end_deorbit' ? 'dusk' : 'dawn'; g.ext.captureEnvironment(r, k, this.earth.object, 512, (c: any) => this.earth.update({ ...this.last, flare: 0 }, c)); this.earth.update(this.last, g.cam); }
  // The glare must not shine through the station: test a few rays towards the sun, a few times a second.
  private occlusion(g: Game, dt: number) { this.visT -= dt; if (this.visT <= 0) { this.visT = .1; let n = 0; for (const [x, y] of [[0, 0], [.003, 0], [-.003, 0], [0, .003], [0, -.003]]) { const d = this.sunDir.clone().add(V(x, y, 0)).normalize(); this.ray.set(g.cam.position, d); this.ray.far = 400; const roots: THREE.Object3D[] = [g.ext.station, ...(g.ext.tugBody.visible ? [g.ext.tugBody] : [])]; if (!this.ray.intersectObjects(roots, true).length) n++; } (this as any).goal = n / 5; } this.vis += (((this as any).goal ?? 1) - this.vis) * Math.min(1, dt * 9); }
}
