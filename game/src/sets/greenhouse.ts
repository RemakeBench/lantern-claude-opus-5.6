// The greenhouse: x 15.24 to 25.24 in the interior frame, with its racks, plants, water and the cupola. Everything hangs under `object`.
// Load GREEN_MODELS and GREEN_TEXTURES through render/assets.ts before calling the constructor.
import * as THREE from 'three/webgpu';
import { Garden, type Quality } from './green/garden'; import { dropPlaceholder, U, withAtlas, withLightmap } from './green/light'; import { buildStructure, type Structure } from './green/structure'; import { Water } from './green/water'; import { Meter, trimRing } from './green/meter'; import { buildSign, buildTools } from './green/entrance'; import { Valve } from './green/valve'; import { buildCollar } from './green/collar';
export const GREEN_MODELS = ['plant_rack', 'lettuce', 'green_lod', 'wall', 'deck', 'ceiling'] as const, GREEN_TEXTURES = ['leaves', 'leaves_n', 'tile_cream', 'tile_cream_n', 'tile_sage', 'decals'] as const;
export interface Mist { pos: THREE.Vector3; dir: THREE.Vector3; on: number; }
export class Greenhouse {
  readonly object = new THREE.Group(); readonly lights: THREE.Light[] = []; readonly garden: Garden; readonly structure: Structure; readonly water: Water; readonly meter = new Meter(25.31, -.25, .595); readonly valve = new Valve(25.185, -1.36, .84); private spots: THREE.SpotLight[] = []; private cam: THREE.Camera | null = null; private who = new THREE.Vector3(0, 0, -99); private base: number[] = []; private grow = 1; private lit: THREE.MeshStandardNodeMaterial[] = []; private litBase = 1;
  constructor(quality: Quality) {
    this.object.name = 'greenhouse'; this.structure = buildStructure(); this.garden = new Garden(quality); this.water = new Water(); this.water.setQuality(quality); { const t = buildTools(); t.position.set(15.94, -.735, 1.42); this.object.add(buildSign(), t); } this.object.add(this.valve.root, this.meter.root, trimRing(25.125, 1.35), buildCollar(), this.structure.group, this.garden.object, this.water.object);
    // the camera of the running frame, used one frame later to leave out plants behind the visitor
    this.structure.deck.onBeforeRender = (_r, _s, c) => { this.cam = c; };
    // placeholder lights for the fixed parts until baked light is in; plants light themselves
    for (const x of [17.6, 20.4, 23.2]) { const l = new THREE.PointLight(0xffe6c4, .9, 5, 2); l.position.set(x, 0, 1.85); this.lights.push(l); this.base.push(l.intensity); } const h = new THREE.HemisphereLight(0xd8d2c0, 0x4a5240, .10); this.lights.push(h); this.base.push(h.intensity); this.object.add(...this.lights);
  }
  // Suit lamp and robot headlamps (at most three): the plants take their light and shadow side from these.
  follow(...lights: THREE.SpotLight[]) { this.spots = lights.slice(0, 3); }
  // Baked light is in: removes the lights above and the analytic lamp light on the fixed parts. Their reflections stay.
  dropPlaceholderLight() { this.object.remove(...this.lights); this.lights.length = 0; this.base.length = 0; dropPlaceholder(); }
  // Fixed meshes to bake: each has userData.bake.size, unique uv and its own name. `bars` in `structure` lists every lamp bar (centre, size, level).
  bakeMeshes(): THREE.Mesh[] { const o: THREE.Mesh[] = []; this.structure.group.traverse(q => { if (q.userData.bake) o.push(q as THREE.Mesh); }); return o; }
  // Puts baked maps on by mesh name and removes the placeholder light. The maps follow setGrow().
  applyLightmaps(maps: Record<string, THREE.Texture>, intensity = 1) { for (const m of this.bakeMeshes()) { const t = maps[m.name]; if (!t) continue; const c = withLightmap(m.material as THREE.MeshStandardNodeMaterial, t, intensity * this.grow); m.material = c; this.lit.push(c); } this.litBase = intensity; this.dropPlaceholderLight(); }
  // Same with the game's shared atlas: rects by 'green:<mesh name>'.
  applyAtlas(rects: Record<string, [number, number, number]>) { let n = 0; for (const m of this.bakeMeshes()) { const r = rects['green:' + m.name]; if (!r) continue; m.material = withAtlas(m.material as THREE.MeshStandardNodeMaterial, r); n++; } if (n) this.dropPlaceholderLight(); return n; }
  get plantCount() { return this.garden.count; }
  setGrow(level: number) { this.grow = U.grow.value = Math.min(1, Math.max(0, level)); this.lights.forEach((l, i) => { l.intensity = this.base[i] * this.grow; }); for (const m of this.lit) m.lightMapIntensity = this.litBase * this.grow; }
  setQuality(q: Quality) { this.garden.setQuality(q); this.water.setQuality(q); }
  update(dt: number, time: number, playerPos: THREE.Vector3, mist: Mist) { this.meter.update(dt); this.valve.update(dt);
    U.time.value = time % 3600; if (this.who.z < -50 || this.who.distanceTo(playerPos) > 2) this.who.copy(playerPos); else this.who.lerp(playerPos, 1 - Math.exp(-dt * 7)); U.player.value.copy(this.who); U.mistPos.value.copy(mist.pos); U.mistDir.value.copy(mist.dir).normalize(); U.mistOn.value = mist.on; this.water.update(mist.on);
    const P = U.spotPos.array as THREE.Vector4[], D = U.spotDir.array as THREE.Vector4[], C = U.spotCol.array as THREE.Vector4[], a = new THREE.Vector3(), b = new THREE.Vector3(); for (let i = 0; i < 3; i++) { const l = this.spots[i]; if (!l || l.intensity <= 0 || !l.visible) { C[i].set(0, 0, 0, .9); continue; } l.getWorldPosition(a); l.target.getWorldPosition(b); b.sub(a).normalize(); P[i].set(a.x, a.y, a.z, l.distance || 30); D[i].set(b.x, b.y, b.z, Math.cos(l.angle)); C[i].set(l.color.r * l.intensity, l.color.g * l.intensity, l.color.b * l.intensity, Math.cos(l.angle * (1 - l.penumbra))); }
    this.garden.select(playerPos, this.cam);
  }
}
