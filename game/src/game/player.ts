// The tech in the suit: six degrees of freedom, momentum, handrails and small gas thrusters.
import { Quaternion, Vector3 } from 'three/webgpu';
import type { Input } from '../core/input';
import { settings } from '../core/settings';
import { type Rail, railPoint, World } from './physics';
const X = new Vector3(1, 0, 0), Y = new Vector3(0, 1, 0), Z = new Vector3(0, 0, 1);
export function lookQuat(f: Vector3, up: Vector3, out = new Quaternion()) { const z = f.clone().normalize().negate(), x = up.clone().cross(z).normalize(), y = z.clone().cross(x); const m = [x.x, x.y, x.z, y.x, y.y, y.z, z.x, z.y, z.z], t = m[0] + m[4] + m[8]; if (t > 0) { const s = .5 / Math.sqrt(t + 1); out.set((m[5] - m[7]) * s, (m[6] - m[2]) * s, (m[1] - m[3]) * s, .25 / s); } else if (m[0] > m[4] && m[0] > m[8]) { const s = 2 * Math.sqrt(1 + m[0] - m[4] - m[8]); out.set(.25 * s, (m[3] + m[1]) / s, (m[6] + m[2]) / s, (m[5] - m[7]) / s); } else if (m[4] > m[8]) { const s = 2 * Math.sqrt(1 + m[4] - m[0] - m[8]); out.set((m[3] + m[1]) / s, .25 * s, (m[7] + m[5]) / s, (m[6] - m[2]) / s); } else { const s = 2 * Math.sqrt(1 + m[8] - m[0] - m[4]); out.set((m[6] + m[2]) / s, (m[7] + m[5]) / s, .25 * s, (m[1] - m[3]) / s); } return out.normalize(); }
export class Player {
  static readonly R = .26; static readonly REACH = .95;
  pos = new Vector3(); vel = new Vector3(); q = new Quaternion(); gas = 100; thrusting = false; burn = new Vector3();
  held: Rail | null = null; hold = new Vector3(); near: Rail | null = null; nearPt = new Vector3(); side: 1 | -1 = -1; // side: +1 left hand, -1 right hand
  frozen = false; lookScale = 1; travelled = 0; lookBusy = false;
  onGrab = () => {}; onRelease = (_push: boolean) => {}; onBump = (_v: number) => {};
  private rollRate = 0; armed = true; // armed: the button was let go since the last grab, so holding it takes the next rail that comes into reach
  constructor(public world: World, public rails: Rail[]) {}
  place(p: [number, number, number], look: [number, number, number]) { this.pos.set(...p); this.vel.set(0, 0, 0); this.held = null; lookQuat(new Vector3(...look).sub(this.pos), Z, this.q); this.gas = 100; }
  fwd(o = new Vector3()) { return o.set(0, 0, -1).applyQuaternion(this.q); }
  up(o = new Vector3()) { return o.set(0, 1, 0).applyQuaternion(this.q); }
  right(o = new Vector3()) { return o.set(1, 0, 0).applyQuaternion(this.q); }
  look(inp: Input, dt: number) {
    const k = .0021 * settings.sensitivity * this.lookScale; const dq = new Quaternion();
    if (!this.lookBusy) { this.q.multiply(dq.setFromAxisAngle(Y, -inp.dx * k)); this.q.multiply(dq.setFromAxisAngle(X, -inp.dy * k * (settings.invertY ? -1 : 1))); }
    const roll = inp.axis('KeyE', 'KeyQ') - inp.pad.roll; this.rollRate += (roll * 1.3 - this.rollRate) * Math.min(1, dt * 5);
    // The inner ear wants a floor: with no roll input the suit slowly levels itself against the station.
    if (settings.autoLevel && !roll) { const f = this.fwd(), r = this.right(); const flat = Math.sqrt(Math.max(0, 1 - f.z * f.z)); if (flat > .35) { const err = Math.asin(Math.max(-1, Math.min(1, r.z / flat))); const upside = this.up().z < 0; this.q.multiply(dq.setFromAxisAngle(Z, -(upside ? Math.sign(err || 1) * 1.2 : err) * Math.min(1, dt * 2.8))); } }
    if (Math.abs(this.rollRate) > 1e-4) this.q.multiply(dq.setFromAxisAngle(Z, this.rollRate * dt)); this.q.normalize();
  }
  // The rail the hand would take: near, and roughly where the player looks.
  scan() { const f = this.fwd(), t = new Vector3(), d = new Vector3(); let best = 1e9; this.near = null; for (const r of this.rails) { const probe = t.copy(this.pos).addScaledVector(f, .45); const pt = new Vector3(); railPoint(r, probe, pt); const dist = pt.distanceTo(this.pos); if (dist > Player.REACH) continue; const c = d.copy(pt).sub(this.pos).normalize().dot(f); if (c < .12) continue; const s = dist + (1 - c) * .8; if (s < best) { best = s; this.near = r; this.nearPt.copy(pt); } } }
  update(inp: Input, dt: number, canGrab: boolean) {
    if (!this.frozen) this.look(inp, dt);
    const m = new Vector3(inp.axis('KeyA', 'KeyD') + inp.pad.lx, (inp.key('Space') ? 1 : 0) - (inp.key('KeyC') || inp.key('ShiftLeft') ? 1 : 0) + inp.pad.up, inp.axis('KeyW', 'KeyS') + inp.pad.ly); if (m.lengthSq() > 1) m.normalize(); if (this.frozen) m.set(0, 0, 0);
    const want = m.clone().applyQuaternion(this.q); this.thrusting = false; this.burn.copy(m); this.scan();
    if (!inp.mouse) this.armed = true; if (inp.mouse && this.armed && canGrab && this.near && !this.held && !this.frozen) { this.armed = false; this.held = this.near; this.hold.copy(this.nearPt); const s = this.hold.clone().sub(this.pos).dot(this.right()); this.side = s < 0 ? 1 : -1; this.onGrab(); }
    if (this.held && !inp.mouse) { this.held = null; this.onRelease(false); }
    if (this.held) {
      this.gas = Math.min(100, this.gas + 45 * dt); const arm = this.pos.clone().sub(this.hold), len = arm.length();
      if (m.lengthSq() > .01) { this.vel.lerp(want.multiplyScalar(1.45), Math.min(1, dt * 4.5)); if (len > .86 && this.vel.dot(arm) > 0) { this.held = null; this.onRelease(true); } }
      else { this.vel.multiplyScalar(Math.exp(-dt * 5)); const rest = Math.min(.62, Math.max(.42, len)); this.vel.addScaledVector(arm.normalize(), (rest - len) * 8 * dt); }
    } else if (m.lengthSq() > .01 && this.gas > 0) { this.vel.addScaledVector(want, .95 * dt); this.gas = Math.max(0, this.gas - 13 * dt * Math.min(1, m.length())); this.thrusting = true; }
    if (!this.held) this.gas = Math.min(100, this.gas + 1.6 * dt);
    const sp = this.vel.length(); if (sp > 2.1) this.vel.multiplyScalar(2.1 / sp); this.vel.multiplyScalar(Math.exp(-dt * .05));
    const n = Math.max(1, Math.ceil(this.vel.length() * dt / .1)); const from = this.pos.clone(); for (let i = 0; i < n; i++) { this.pos.addScaledVector(this.vel, dt / n); const h = this.world.resolve(this.pos, this.vel, Player.R, .22); if (h > .25) this.onBump(h); } this.travelled += from.distanceTo(this.pos);
  }
}
