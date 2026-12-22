// A small solver: spheres against axis-aligned boxes. Enough for a ship interior without gravity.
import { Vector3 } from 'three/webgpu';
export interface Box { min: Vector3; max: Vector3; on: boolean; tag: string; }
export class World {
  boxes: Box[] = [];
  add(x0: number, x1: number, y0: number, y1: number, z0: number, z1: number, tag = ''): Box { const b = { min: new Vector3(Math.min(x0, x1), Math.min(y0, y1), Math.min(z0, z1)), max: new Vector3(Math.max(x0, x1), Math.max(y0, y1), Math.max(z0, z1)), on: true, tag }; this.boxes.push(b); return b; }
  // Four slabs around a tunnel section.
  tunnel(x0: number, x1: number, y: number, z0: number, z1: number, tag = '') { const t = .6; this.add(x0, x1, y, y + t, z0 - t, z1 + t, tag); this.add(x0, x1, -y - t, -y, z0 - t, z1 + t, tag); this.add(x0, x1, -y - t, y + t, z0 - t, z0, tag); this.add(x0, x1, -y - t, y + t, z1, z1 + t, tag); }
  // A bulkhead with one rectangular opening (half width hw, from z0 to z1).
  bulkhead(x0: number, x1: number, Y: number, Z0: number, Z1: number, hw: number, z0: number, z1: number, tag = 'bulkhead') { this.add(x0, x1, hw, Y, Z0, Z1, tag); this.add(x0, x1, -Y, -hw, Z0, Z1, tag); this.add(x0, x1, -hw, hw, Z0, z0, tag); this.add(x0, x1, -hw, hw, z1, Z1, tag); }
  private c = new Vector3(); private n = new Vector3();
  // Pushes the sphere out of every box; returns the speed of the hardest hit (0 if none) and leaves its normal in `hit`.
  readonly hit = new Vector3(); hitTag = '';
  resolve(p: Vector3, v: Vector3, r: number, bounce: number): number {
    let hard = 0;
    for (let it = 0; it < 3; it++) { let any = false;
      for (const b of this.boxes) { if (!b.on || p.x < b.min.x - r || p.x > b.max.x + r || p.y < b.min.y - r || p.y > b.max.y + r || p.z < b.min.z - r || p.z > b.max.z + r) continue;
        const c = this.c.copy(p).clamp(b.min, b.max), n = this.n.copy(p).sub(c); let d = n.length(); if (d >= r) continue; any = true;
        if (d < 1e-6) { const e = [p.x - b.min.x, b.max.x - p.x, p.y - b.min.y, b.max.y - p.y, p.z - b.min.z, b.max.z - p.z]; const i = e.indexOf(Math.min(...e)); n.set(0, 0, 0); n.setComponent(i >> 1, i & 1 ? 1 : -1); p.addScaledVector(n, e[i] + r); } else { n.divideScalar(d); p.addScaledVector(n, r - d); }
        const vn = v.dot(n); if (vn < 0) { v.addScaledVector(n, -vn * (1 + bounce)); if (-vn > hard) { hard = -vn; this.hit.copy(n); this.hitTag = b.tag; } } }
      if (!any) break; }
    return hard;
  }
  // Distance along a ray to the first box, or `max`.
  ray(o: Vector3, d: Vector3, max: number): number { let best = max; for (const b of this.boxes) { if (!b.on) continue; let t0 = 0, t1 = best; for (let i = 0; i < 3 && t0 <= t1; i++) { const oi = o.getComponent(i), di = d.getComponent(i); if (Math.abs(di) < 1e-9) { if (oi < b.min.getComponent(i) || oi > b.max.getComponent(i)) t1 = -1; continue; } let a = (b.min.getComponent(i) - oi) / di, c = (b.max.getComponent(i) - oi) / di; if (a > c) [a, c] = [c, a]; t0 = Math.max(t0, a); t1 = Math.min(t1, c); } if (t0 <= t1 && t0 < best) best = t0; } return best; }
}
export interface Rail { a: Vector3; b: Vector3; r: number; }
export function railPoint(rail: Rail, p: Vector3, out: Vector3): number { const ab = out.copy(rail.b).sub(rail.a), t = Math.min(1, Math.max(0, (p.x - rail.a.x) * ab.x + (p.y - rail.a.y) * ab.y + (p.z - rail.a.z) * ab.z) / Math.max(1e-9, ab.lengthSq())); out.copy(rail.a).addScaledVector(new Vector3().copy(rail.b).sub(rail.a), t); return out.distanceTo(p); }
