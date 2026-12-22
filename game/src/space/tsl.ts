// Untyped view of TSL (the node types are too narrow for swizzles and loops) and the noise used by the Earth shaders.
import * as TSLTyped from 'three/tsl';
export const TSL: any = TSLTyped;
const { Fn, float, int, uint, vec3, mix, floor } = TSL;

export const hash3 = Fn(([x, y, z]: any) => {
  const h = uint(x).mul(uint(0x8da6b343)).bitXor(uint(y).mul(uint(0xd8163841))).bitXor(uint(z).mul(uint(0xcb1ab31f))).toVar();
  h.bitXorAssign(h.shiftRight(uint(16))); h.mulAssign(uint(0x7feb352d)); h.bitXorAssign(h.shiftRight(uint(15))); h.mulAssign(uint(0x846ca68b)); h.bitXorAssign(h.shiftRight(uint(16)));
  return h;
}).setLayout({ name: 'eaHash3', type: 'uint', inputs: [{ name: 'x', type: 'int' }, { name: 'y', type: 'int' }, { name: 'z', type: 'int' }] });

const corner = Fn(([h, x, y, z]: any) => {
  const k = 2 / 1023, g = vec3(float(h.bitAnd(uint(1023))), float(h.shiftRight(uint(10)).bitAnd(uint(1023))), float(h.shiftRight(uint(20)).bitAnd(uint(1023)))).mul(k).sub(1);
  return g.dot(vec3(x, y, z));
}).setLayout({ name: 'eaCorner', type: 'float', inputs: [{ name: 'h', type: 'uint' }, { name: 'x', type: 'float' }, { name: 'y', type: 'float' }, { name: 'z', type: 'float' }] });

/** The film's gradient noise, about [-1, 1]. */
export const gnoise = Fn(([p]: any) => {
  const f = floor(p).toVar(), q = p.sub(f).toVar(), ix = int(f.x).toVar(), iy = int(f.y).toVar(), iz = int(f.z).toVar();
  const s = q.mul(q).mul(q).mul(q.mul(q.mul(6).sub(15)).add(10)).toVar();
  const g = (i: number, j: number, k: number) => corner(hash3(ix.add(int(i)), iy.add(int(j)), iz.add(int(k))), q.x.sub(i), q.y.sub(j), q.z.sub(k));
  const a = mix(mix(g(0, 0, 0), g(1, 0, 0), s.x), mix(g(0, 1, 0), g(1, 1, 0), s.x), s.y);
  const b = mix(mix(g(0, 0, 1), g(1, 0, 1), s.x), mix(g(0, 1, 1), g(1, 1, 1), s.x), s.y);
  return mix(a, b, s.z).mul(1.35);
}).setLayout({ name: 'eaGnoise', type: 'float', inputs: [{ name: 'p', type: 'vec3' }] });
