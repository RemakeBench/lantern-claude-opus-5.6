// Playtest driver: real Chrome, real key and mouse events. The page only lets state out (window.LANTERN); nothing is written into the game.
import { chromium } from 'playwright'; import fs from 'node:fs';
export const sleep = ms => new Promise(r => setTimeout(r, ms));
// Counts pixels of a kind in what the player sees: the state can say one thing and the picture another.
export const KIND = { led: (r, g, b) => g > 110 && g > r * 1.45 && g > b * 1.35, strip: (r, g, b) => r > 170 && g < 130 && b < 140 && r > g * 1.5, any: (r, g, b) => .2126 * r + .7152 * g + .0722 * b };
export async function pixels(t, kind, box = [0, 0, 1280, 720]) { const sharp = (await import('sharp')).default, f = await t.p.screenshot({ type: 'png' }); const { data, info } = await sharp(f).extract({ left: box[0], top: box[1], width: box[2], height: box[3] }).raw().toBuffer({ resolveWithObject: true }); let n = 0; for (let i = 0; i < data.length; i += info.channels) n += +KIND[kind](data[i], data[i + 1], data[i + 2]); return kind === 'any' ? n / (box[2] * box[3]) : n; }
export async function open({ url = process.env.URL || 'http://127.0.0.1:5410/', gl2 = false, w = +(process.env.W || 1280), h = +(process.env.H || 720), video = null, settings = null, extra = '' } = {}) {
  const b = await chromium.launch({ channel: 'chrome', headless: !process.env.HEADED, args: ['--enable-unsafe-webgpu', '--use-angle=metal', '--enable-gpu', '--autoplay-policy=no-user-gesture-required', ...(process.env.REC ? ['--auto-accept-this-tab-capture'] : ['--mute-audio']), '--disable-background-timer-throttling', '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] });
  const c = await b.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: 1, ...(video ? { recordVideo: { dir: video, size: { width: w, height: h } } } : {}) }); const p = await c.newPage(); const errs = []; p.on('pageerror', e => errs.push(String(e.message))); p.on('console', m => { if (m.type() === 'error') errs.push(m.text().slice(0, 400)); });
  if (settings) await p.addInitScript(s => { try { if (!localStorage.getItem('lantern.settings')) localStorage.setItem('lantern.settings', JSON.stringify(s)); } catch {} }, settings);
  if (process.env.REC) { const { TAP } = await import('./rec.mjs'); await p.addInitScript(TAP); }
  await p.goto(url + (gl2 ? '?gl=2' : '') + extra); const T = new Tester(b, c, p, errs, w, h); await p.waitForFunction(() => window.LANTERN && window.LANTERN.state().menu === 'main', null, { timeout: 180000 }); return T;
}
export class Tester {
  constructor(b, c, p, errs, w, h) { Object.assign(this, { b, c, p, errs, w, h, mx: w / 2, my: h / 2, keys: new Set(), down: false, sens: .0021 }); }
  s() { return this.p.evaluate(() => window.LANTERN.state()); }
  log() { return this.p.evaluate(() => window.LANTERN.log()); }
  async key(k, on) { if (on === this.keys.has(k)) return; if (on) { this.keys.add(k); await this.p.keyboard.down(k); } else { this.keys.delete(k); await this.p.keyboard.up(k); } }
  async keysOnly(list) { for (const k of [...this.keys]) if (!list.includes(k)) await this.key(k, false); for (const k of list) await this.key(k, true); }
  async tap(k, ms = 40) { await this.p.keyboard.down(k); await sleep(ms); await this.p.keyboard.up(k); }
  // Relative mouse motion. Under pointer lock the page sees movementX/Y; the pointer is kept inside the window.
  async move(dx, dy) { const n = Math.max(1, Math.ceil(Math.max(Math.abs(dx), Math.abs(dy)) / 40)); for (let i = 0; i < n; i++) { this.mx += dx / n; this.my += dy / n; await this.p.mouse.move(this.mx, this.my); } }
  async press(on) { if (on === this.down) return; this.down = on; on ? await this.p.mouse.down() : await this.p.mouse.up(); }
  async click(ms = 50) { await this.press(true); await sleep(ms); await this.press(false); }
  async button(name) { const l = this.p.locator(`.menu.on button[data-a="${name}"]`), b = await l.boundingBox(); await l.click(); if (b) { this.mx = b.x + b.width / 2; this.my = b.y + b.height / 2; } }
  // Turns the view towards a world point with the mouse. Returns the remaining angle in radians.
  async aim(pt, gain = .8, max = 260) { const s = await this.s(); const f = s.fwd, u = s.up, r = [f[1] * u[2] - f[2] * u[1], f[2] * u[0] - f[0] * u[2], f[0] * u[1] - f[1] * u[0]]; const d = [pt[0] - s.pos[0], pt[1] - s.pos[1], pt[2] - s.pos[2]]; const L = Math.hypot(...d); const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; const x = dot(d, r) / L, y = dot(d, u) / L, z = dot(d, f) / L; const yaw = Math.atan2(x, z), pit = Math.atan2(y, Math.hypot(x, z)); const c = v => Math.max(-max, Math.min(max, v)); await this.move(c(yaw / this.sens * gain), c(-pit / this.sens * gain)); return Math.hypot(yaw, pit); }
  async aimUntil(pt, tol = .03, ms = 5000) { const t = Date.now(); let e = 9; while (Date.now() - t < ms) { e = await this.aim(pt); if (e < tol) break; await sleep(25); } return e; }
  async until(f, ms, step = 60) { const t = Date.now(); let s; while (Date.now() - t < ms) { s = await this.s(); if (f(s)) return s; await sleep(step); } return null; }
  async shot(name, dir = 'work/shots') { fs.mkdirSync(dir, { recursive: true }); const f = `${dir}/${name}.jpg`; await this.p.screenshot({ path: f, type: 'jpeg', quality: 88 }); return f; }
  async close() { await this.keysOnly([]).catch(() => {}); await this.c.close(); await this.b.close(); }
}
