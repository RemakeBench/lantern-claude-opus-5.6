// Plays the whole route with real input, the way a person would: look at the state the player can see, press keys, move the mouse.
import { sleep } from './lib.mjs';
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
// ---- docking: null the angles with the mouse and Q/E, slide with A/D/Space/C, close with W/S under the speed limit
export async function dock(t, { tooFast = false, timeout = 240000, onFrame } = {}) {
  const t0 = Date.now(); let shot = false; while (Date.now() - t0 < timeout) {
    const s = await t.s(), d = s.dock; if (s.beat !== 'dock') return s; if (onFrame) await onFrame(s); if (d.phase > 0) { await t.keysOnly([]); await sleep(150); continue; }
    const mx = clamp(d.yaw * 14, -60, 60), my = clamp(d.pitch * 14, -60, 60); if (Math.abs(d.yaw) > .25 || Math.abs(d.pitch) > .25) await t.move(mx, my);
    const keys = []; if (d.roll > .6) keys.push('q'); else if (d.roll < -.6) keys.push('e');
    const y = d.off[0], z = d.off[1], wy = clamp(-y * .30, -.35, .35), wz = clamp(-z * .30, -.35, .35), ey = wy - d.vel[1], ez = wz - d.vel[2]; if (ey > .02) keys.push('d'); else if (ey < -.02) keys.push('a'); if (ez > .02) keys.push('Space'); else if (ez < -.02) keys.push('c');
    const off = Math.hypot(y, z), want = tooFast ? .9 : d.range > 14 ? 1.1 : d.range > 5 ? .6 : off > .2 || Math.max(Math.abs(d.yaw), Math.abs(d.pitch), Math.abs(d.roll)) > 4 ? .02 : d.range > 1.5 ? .35 : .22; if (d.speed < want - .04) keys.push('w'); else if (d.speed > want + .04) keys.push('s');
    await t.keysOnly(keys); if (!shot && d.range < 7) { shot = 1; await t.shot('dock'); } if (shot === 1 && d.range < .42) { shot = 2; await t.shot('dock_contact'); } await sleep(45); if (tooFast && d.bounces > 0) { await t.keysOnly([]); return s; }
  } await t.keysOnly([]); return null;
}
// ---- free flight: aim at a point, thrust until moving, coast, brake near it
export async function flyTo(t, pt, { tol = .35, speed = .9, timeout = 60000, look = null, stop = true } = {}) {
  const t0 = Date.now(); while (Date.now() - t0 < timeout) {
    const s = await t.s(); const d = [0, 1, 2].map(i => pt[i] - s.pos[i]), L = Math.hypot(...d); if (L < tol) { if (!stop) break; const v = Math.hypot(...s.vel); if (v < .12) break; }
    const v = s.vel, want = L < tol ? [0, 0, 0] : d.map(x => x / L * Math.min(speed, L * .7)), e = want.map((x, i) => x - v[i]); await t.aim(look ?? pt, .5, 160);
    const f = s.fwd, u = s.up, r = [f[1] * u[2] - f[2] * u[1], f[2] * u[0] - f[0] * u[2], f[0] * u[1] - f[1] * u[0]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; const ef = dot(e, f), er = dot(e, r), eu = dot(e, u), k = [], th = .09; if (ef > th) k.push('w'); if (ef < -th) k.push('s'); if (er > th) k.push('d'); if (er < -th) k.push('a'); if (eu > th) k.push('Space'); if (eu < -th) k.push('c'); await t.keysOnly(k); await sleep(40);
  } await t.keysOnly([]); return t.s();
}
// ---- grab the nearest rail, then push off with W
export async function railHop(t, railPt, ahead, onHold = null) { await t.aimUntil(railPt, .12, 2500); const g = await t.until(s => !!s.nearRail, 1500); if (!g) return false; await t.press(true); await sleep(250); const h = await t.s(); await sleep(500); if (onHold) await onHold(); await t.aimUntil(ahead, .06, 2500); const p0 = (await t.s()).pos; await t.key('w', true); await sleep(900); await t.key('w', false); await t.press(false); const s = await t.s(); return { held: h.held, before: p0, after: s.pos, vel: s.vel }; }
export async function recorder(t) {
  const L = [[11.81, -.61, 1.23], [12.31, -.61, 1.23]]; for (let k = 0; k < 2; k++) for (let n = 0; n < 8; n++) { await t.aimUntil(L[k], .03, 4000); await t.click(); await sleep(250); if ((await t.s()).latches[k]) break; }
  await t.shot('latches'); for (let n = 0; n < 6; n++) { await t.aimUntil([12.06, -.575, 1.26], .04, 4000); await t.press(true); await sleep(200); for (let i = 0; i < 30 && (await t.s()).lift < 1; i++) { await t.move(0, -18); await sleep(30); } for (let i = 0; i < 40 && !(await t.s()).recorderOut; i++) { await t.move(22, 0); await sleep(30); if (i === 12) await t.shot('recorder_turn'); } await t.press(false); if ((await t.s()).recorderOut) return true; } return false;
}
export async function crank(t, { stopAt = 1e9, half = null } = {}) {
  for (let n = 0; n < 6; n++) { await t.aimUntil([14.93, .19, 1.05], .04, 4000); await t.press(true); await sleep(250); let a = 0; const t0 = Date.now(); let last = (await t.s()).crank; while (Date.now() - t0 < 40000) { const s = await t.s(); if (half && s.crank > 300) { await half(); half = null; } if (s.crank >= stopAt || s.open > 0 || (s.crank >= 629.9)) { await t.press(false); return s; } for (let i = 0; i < 6; i++) { a -= .30; await t.move(Math.cos(a) * 26, Math.sin(a) * 26); await sleep(16); } last = s.crank; } await t.press(false); if (last > 600) break; } return t.s();
}
// ---- the water main: take the red wheel and circle anticlockwise
export async function valve(t, half = null) { for (let n = 0; n < 5; n++) { await t.aimUntil([25.12, -1.36, .84], .03, 4000); await t.press(true); await sleep(250); let a = 0; const t0 = Date.now(); while (Date.now() - t0 < 25000) { const s = await t.s(); if (half && s.valve > 230) { await half(); half = null; } if (s.valve >= 539.9) { await t.press(false); return s; } for (let i = 0; i < 6; i++) { a -= .30; await t.move(Math.cos(a) * 26, Math.sin(a) * 26); await sleep(16); } } await t.press(false); } return t.s(); }
