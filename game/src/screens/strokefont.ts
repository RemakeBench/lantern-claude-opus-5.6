// The film's own stroke font (exported from src/core/font.cpp), drawn on 2D canvases.
import raw from './glyphs.json';
type G = [number, number[][]]; const glyphs = raw as unknown as Record<string, G>;
const get = (ch: string): G => glyphs[ch.codePointAt(0)!] ?? glyphs[ch.toUpperCase().codePointAt(0)!] ?? glyphs['32'];
const GAP = .22;
export function textWidth(s: string, sp = 1): number { let x = 0; const n = [...s]; n.forEach((c, i) => { x += get(c)[0] + (i < n.length - 1 ? GAP * sp : 0); }); return x; }
// y is the baseline, cap the capital height, w the stroke weight relative to cap, align -1 left, 0 centre, 1 right.
export function text(c: CanvasRenderingContext2D, s: string, x: number, y: number, cap: number, align = -1, w = .15, sp = 1) {
  const W = textWidth(s, sp) * cap; let px = align < 0 ? x : align > 0 ? x - W : x - W / 2; c.lineWidth = w * cap; c.lineCap = 'round'; c.lineJoin = 'round'; c.strokeStyle = c.fillStyle; c.beginPath();
  for (const ch of s) { const g = get(ch); for (const st of g[1]) { if (st.length === 2) { c.moveTo(px + st[0] * cap, y - st[1] * cap); c.lineTo(px + st[0] * cap + .01, y - st[1] * cap); continue; } for (let i = 0; i < st.length; i += 2) { const X = px + st[i] * cap, Y = y - st[i + 1] * cap; i ? c.lineTo(X, Y) : c.moveTo(X, Y); } } px += (g[0] + GAP * sp) * cap; }
  c.stroke();
}
export function fitCap(s: string, cap: number, maxW: number) { const W = textWidth(s) * cap; return W > maxW ? cap * maxW / W : cap; }
