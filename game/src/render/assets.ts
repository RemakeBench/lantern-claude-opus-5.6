// Loads the game models and shared textures once.
import * as THREE from 'three/webgpu';
import { GLTFLoader } from 'three/examples/jsm/loaders/GLTFLoader.js'; import { KTX2Loader } from 'three/examples/jsm/loaders/KTX2Loader.js'; import { MeshoptDecoder } from 'three/examples/jsm/libs/meshopt_decoder.module.js';
export const MODELS = ['wall', 'wall_port', 'deck', 'ceiling', 'avionics', 'hatch_door', 'handwheel', 'recorder', 'tablet', 'console', 'plant_rack', 'lettuce', 'net', 'robot_arm', 'robot_body', 'core_module', 'ring_module', 'tug', 'dock'] as const;
export type ModelName = typeof MODELS[number] | 'suit' | string;
export class Assets {
  private gltf = new Map<string, THREE.Group>(); private tex = new Map<string, THREE.Texture>(); private loader = new GLTFLoader(); private ktx = new KTX2Loader();
  init(r: THREE.WebGPURenderer) { this.ktx.setTranscoderPath('./basis/').detectSupport(r as any); this.loader.setKTX2Loader(this.ktx).setMeshoptDecoder(MeshoptDecoder); }
  async load(models: readonly string[], textures: readonly string[], on: (v: number) => void) { let n = 0; const total = models.length + textures.length, tick = () => on(++n / total);
    await Promise.all([...models.map(async m => { const g = await this.loader.loadAsync(`./models/${m}.glb`); g.scene.traverse(o => { const q = o as THREE.Mesh; if (q.isMesh) { for (const k of ['map', 'normalMap', 'roughnessMap', 'metalnessMap'] as const) { const t = (q.material as THREE.MeshStandardMaterial)[k]; if (t) t.anisotropy = 8; } } }); this.gltf.set(m, g.scene); tick(); }), ...textures.map(async t => { const x = await this.ktx.loadAsync(`./textures/${t}.ktx2`); x.wrapS = x.wrapT = THREE.RepeatWrapping; x.anisotropy = 8; x.name = t; this.tex.set(t, x); tick(); })]); }
  has(n: string) { return this.gltf.has(n); }
  // The shared original: do not move or change it; use clone(), mesh() or its geometry.
  get(n: ModelName): THREE.Group { const g = this.gltf.get(n); if (!g) throw new Error('model not loaded: ' + n); return g; }
  clone(n: ModelName): THREE.Group { return this.get(n).clone(true); }
  mesh(n: ModelName, part = 'body'): THREE.Mesh { let f: THREE.Mesh | null = null; this.get(n).updateMatrixWorld(true); this.get(n).traverse(o => { const m = o as THREE.Mesh; if (m.isMesh && (o.name === part || o.parent?.name === part || !f)) if (!f || o.name === part) f = m; }); return f!; }
  texture(n: string): THREE.Texture { const t = this.tex.get(n); if (!t) throw new Error('texture not loaded: ' + n); return t; }
}
export const assets = new Assets();
