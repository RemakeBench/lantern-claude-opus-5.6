// Lights for the bake, in the film's units (radiance for areas, intensity for spots), taken from src/film/shots.cpp and moved to the game's layout.
// Group "a" is always on. Group "b" can be dimmed at run time: the red emergency strips in the bay, the sky and aurora in the greenhouse and cupola.
import { PORTS, PORT_Z } from './dress'; import { SUN } from '../render/fx';
type V = [number, number, number];
export interface BakeLight { type: 'rect' | 'sphere' | 'spot' | 'tube' | 'sun'; group: 'a' | 'b'; pos?: V; normal?: V; up?: V; w?: number; h?: number; radius?: number; a?: V; b?: V; dir?: V; inner?: number; outer?: number; L: V; direct?: boolean; angle?: number; }
export function bakeLights(extra: BakeLight[] = []): BakeLight[] {
  const L: BakeLight[] = []; for (const x of PORTS) L.push({ type: 'rect', group: 'a', pos: [x, 1.24, PORT_Z], normal: [0, -1, 0], up: [0, 0, 1], w: .42, h: .42, L: [7.6, 7.6, 7.7] });
  L.push({ type: 'sun', group: 'a', dir: [SUN.x, SUN.y, SUN.z], L: [33, 30.6, 26.4], angle: .27, direct: false });
  L.push({ type: 'rect', group: 'a', pos: [-.95, 0, 1.90], normal: [0, 0, -1], up: [1, 0, 0], w: .34, h: .20, L: [7.5, 7.0, 6.2] });
  L.push({ type: 'spot', group: 'a', pos: [8.86, 0, 1.97], dir: [-1, -.02, -.40], radius: .05, inner: 24, outer: 48, L: [6.4, 7.1, 8.0] }, { type: 'rect', group: 'a', pos: [8.90, 0, 1.972], normal: [-.3, 0, -1], up: [0, 1, 0], w: .012, h: .28, L: [30, 33, 37] });
  // emergency strips: the six vertical tubes, and a faint red from the ceiling line
  for (const x of [10.43, 12.39, 14.35]) for (const s of [-1, 1]) L.push({ type: 'tube', group: 'b', a: [x, s * .655, .80], b: [x, s * .655, 1.84], radius: .008, L: [54, 3.8, 1.7] }); for (const x of [10.6, 13.4]) L.push({ type: 'rect', group: 'b', pos: [x, 0, 2.02], normal: [0, 0, -1], up: [0, 1, 0], w: .10, h: .30, L: [22, 1.7, .8] });
  // recorder slot lamp and the monitor's own glow
  L.push({ type: 'rect', group: 'a', pos: [12.06, -.585, 1.475], normal: [0, 0, -1], up: [1, 0, 0], w: .012, h: .20, L: [26, 19, 11.5] }, { type: 'rect', group: 'a', pos: [13.55, .485, 1.45], normal: [0, -1, 0], up: [0, 0, 1], w: .28, h: .21, L: [1.0, 1.35, .85] });
  return [...L, ...extra];
}
export function probeSpots() { return [{ name: 'corridor', pos: [4.6, 0, 1.15] }, { name: 'bay', pos: [12.0, 0, 1.2] }, { name: 'green', pos: [20.2, 0, 1.35] }, { name: 'cupola', pos: [24.4, 0, 1.4] }]; }
