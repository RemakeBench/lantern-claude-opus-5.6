// Keyboard, mouse (pointer lock) and gamepad, read once per frame.
export class Input {
  private down = new Set<string>(); private hit = new Set<string>(); private rel = new Set<string>();
  dx = 0; dy = 0; mouse = false; mouseHit = false; mouseRel = false; locked = false; enabled = true;
  pad = { lx: 0, ly: 0, rx: 0, ry: 0, up: 0, roll: 0, grab: false };
  private ax = 0; private ay = 0; private m = false; private mh = false; private mr = false; private padPrev: boolean[] = []; soft = false; private fresh = false;
  onLockChange: (locked: boolean) => void = () => {};
  constructor(private el: HTMLElement) {
    addEventListener('keydown', e => { if (e.repeat) { if (e.code === 'Tab' || e.code === 'Space') e.preventDefault(); return; } if (['Tab', 'Space', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.code)) e.preventDefault(); this.down.add(e.code); this.hit.add(e.code); });
    addEventListener('keyup', e => { this.down.delete(e.code); this.rel.add(e.code); });
    addEventListener('blur', () => { this.down.clear(); this.m = false; });
    addEventListener('mousemove', e => { if (this.locked) { if (this.fresh) { this.fresh = false; return; } /* the first move after the pointer is caught carries the jump from the menu */ this.ax += e.movementX; this.ay += e.movementY; } });
    addEventListener('mousedown', e => { if (e.button === 0 && this.locked) { this.m = true; this.mh = true; } });
    addEventListener('mouseup', e => { if (e.button === 0) { if (this.m) this.mr = true; this.m = false; } });
    document.addEventListener('pointerlockchange', () => { this.locked = document.pointerLockElement === this.el; this.fresh = this.locked; if (!this.locked) { this.m = false; this.down.clear(); } this.onLockChange(this.locked); });
  }
  async lock() { try { await (this.el as any).requestPointerLock({ unadjustedMovement: true }); } catch { try { await this.el.requestPointerLock(); } catch { this.soft = true; this.locked = true; this.onLockChange(true); /* no pointer lock here: the mouse still steers while it is over the picture */ } } }
  unlock() { if (this.soft) { this.soft = false; this.locked = false; this.m = false; this.down.clear(); this.onLockChange(false); } if (document.pointerLockElement) document.exitPointerLock(); }
  // Call at the start of a frame: moves event counts into this frame's values.
  poll(dt = 1 / 60) {
    this.dx = this.ax; this.dy = this.ay; this.ax = this.ay = 0; this.mouse = this.m; this.mouseHit = this.mh; this.mouseRel = this.mr; this.mh = this.mr = false;
    const g = navigator.getGamepads?.().find(x => x && x.connected && x.mapping === 'standard'); const p = this.pad; p.lx = p.ly = p.rx = p.ry = p.up = p.roll = 0; p.grab = false;
    if (g) { const dz = (v: number) => Math.abs(v) < .14 ? 0 : (v - Math.sign(v) * .14) / .86; p.lx = dz(g.axes[0]); p.ly = dz(g.axes[1]); p.rx = dz(g.axes[2]); p.ry = dz(g.axes[3]); const b = (i: number) => !!g.buttons[i]?.pressed; p.up = (b(0) ? 1 : 0) - (b(1) ? 1 : 0); p.roll = (b(5) ? 1 : 0) - (b(4) ? 1 : 0);
      const map: [number, string][] = [[2, 'KeyF'], [3, 'Tab'], [9, 'Escape']]; map.forEach(([i, c]) => { if (b(i) && !this.padPrev[i]) this.hit.add(c); }); const t = (g.buttons[7]?.value ?? 0) > .4; if (t && !this.padPrev[99]) this.mouseHit = true; if (!t && this.padPrev[99]) this.mouseRel = true; if (t) this.mouse = true; this.padPrev = g.buttons.map(x => x.pressed); this.padPrev[99] = t; this.dx += p.rx * 840 * dt; this.dy += p.ry * 840 * dt; }
  }
  endFrame() { this.hit.clear(); this.rel.clear(); }
  key(c: string) { return this.enabled && this.down.has(c); }
  pressed(c: string) { return this.enabled && this.hit.has(c); }
  axis(neg: string, pos: string) { return (this.key(pos) ? 1 : 0) - (this.key(neg) ? 1 : 0); }
}
