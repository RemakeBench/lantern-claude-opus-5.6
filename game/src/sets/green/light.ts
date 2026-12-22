// Light and materials of the greenhouse. The lamp bars run along X under every shelf, so their light has a closed form in the Y-Z plane:
// plants use it all the time, fixed parts only until baked light replaces it.
import * as THREE from 'three/webgpu';
import * as T from 'three/tsl';
import { assets } from '../../render/assets'; import { baked } from '../../render/baked';
const S = T as any; const { Fn, float, vec2, vec3, vec4, uniform, uniformArray, attribute, varying, texture, uv, positionLocal, positionWorld, normalWorld, cameraPosition, dot, cross, normalize, max, min, abs, clamp, mix, smoothstep, floor, fract, sin, cos, exp, pow, sqrt, length, reflect, step, sign, frontFacing, select, normalMap } = T as any; void exp; void sqrt; void abs;
export type N = any;
// ---- where things are (interior frame)
export const X0 = 15.24, X1 = 25.24, BAY = 1.42, bayX = (b: number) => 16.27 + BAY * b, tierZ = (t: number) => .30 + .555 * t, lampZ = (t: number) => tierZ(t) + .452, LAMP_Y = [1.01, 1.36] as const, GUT_Y = [.875, 1.165, 1.455] as const;
export const WARM = [1, .835, .60] as const;
const h01 = (n: number) => { let a = Math.imul(n + 0x9e3779b9, 0x85ebca6b) >>> 0; a = Math.imul(a ^ (a >>> 13), 0xc2b2ae35) >>> 0; return ((a ^ (a >>> 16)) >>> 0) / 4294967296; };
// Every lamp ages differently: brightness by side (0 = left, +Y), bay and tier, as in the film. A few are nearly dead.
export const lampLevel = (side: number, bay: number, tier: number) => { const k = side * 24 + bay * 4 + tier; if (k === 11 || k === 28 || k === 43) return .24; return .62 + .62 * h01(k * 7 + 5) ** 1.4; };
export const U = {
  grow: uniform(1), stat: uniform(1), time: uniform(0), player: uniform(new THREE.Vector3(0, 0, -99)), mistPos: uniform(new THREE.Vector3(0, 0, -99)), mistDir: uniform(new THREE.Vector3(0, 1, 0)), mistOn: uniform(0),
  lamps: uniformArray(Array.from({ length: 48 }, (_, k) => lampLevel(Math.floor(k / 24), Math.floor(k % 24 / 4), k % 4)), 'float'),
  spotPos: uniformArray([0, 1, 2].map(() => new THREE.Vector4(0, 0, -99, 1)), 'vec4'), spotDir: uniformArray([0, 1, 2].map(() => new THREE.Vector4(1, 0, 0, .5)), 'vec4'), spotCol: uniformArray([0, 1, 2].map(() => new THREE.Vector4(0, 0, 0, .7)), 'vec4'),
};
// Values at the covered part of a pixel: on long thin triangles (hoses, wires) the pixel centre can lie outside, and the extrapolated normal sparkles.
export const inside = (n: N): N => varying(n).setInterpolation(THREE.InterpolationSamplingType.PERSPECTIVE, THREE.InterpolationSamplingMode.CENTROID);
const warm = vec3(...WARM), Z0 = lampZ(0), DZ = .555;
// Light of the two bars above a point: x = through the lit side of a surface with normal n, y = from behind it, z = strength of the nearest bar, w = its height above the point.
const bars = Fn(([p, n, wrap]: N[]) => {
  const k = clamp(S.ceil(p.z.sub(Z0).div(DZ)), 0, 3), zl = k.mul(DZ).add(Z0), s = sign(p.y), dz = max(zl.sub(p.z), .02), f = float(0).toVar(), b = float(0).toVar(), g = float(0).toVar(); const above = smoothstep(-.03, .02, zl.sub(p.z));
  for (const y of LAMP_Y) { const d = vec2(s.mul(y).sub(p.y), dz), L = max(length(d), .05), l = d.div(L), c = dot(n.yz, l), e = l.y.div(L.add(.05)).mul(above); f.addAssign(clamp(c.add(wrap).div(wrap.add(1)), 0, 1).mul(e)); b.addAssign(clamp(c.negate().add(.25).div(1.25), 0, 1).mul(e)); g.addAssign(e); }
  return vec4(f, b, g, dz);
});
// Strength of the lamp over a world point, read from the table and blended between bays.
const levelAt = Fn(([p]: N[]) => { const b = p.x.sub(bayX(0)).div(BAY), b0 = clamp(floor(b), 0, 5), b1 = clamp(b0.add(1), 0, 5), w = smoothstep(.36, .64, clamp(b.sub(b0), 0, 1)), k = clamp(S.ceil(p.z.sub(Z0).div(DZ)), 0, 3), s = step(p.y, 0).mul(24); return mix(U.lamps.element(s.add(b0.mul(4)).add(k).toInt()), U.lamps.element(s.add(b1.mul(4)).add(k).toInt()), w); });
// What a ray sees in this room, cheaply: the two walls of plants with their gutters and lamp bars, ceiling, deck and the dark window.
export const room = Fn(([p, d, blur]: N[]) => {
  const w = S.select(abs(p.y).greaterThan(.74), 1.62, .84), ty = sign(d.y).mul(w).sub(p.y).div(select(abs(d.y).lessThan(1e-3), 1e-3, d.y)), tz = select(d.z.greaterThan(0), float(2.62), float(0)).sub(p.z).div(select(abs(d.z).lessThan(1e-3), 1e-3, d.z)), t = max(min(ty, tz), 0), q = p.add(d.mul(t)), side = step(ty, tz);
  const f = fract(q.z.sub(.24).div(DZ)), e0 = blur.mul(.22).add(.015), e = min(blur.mul(.22).mul(max(1, t.mul(1.1))).add(.015), .32) /* a rough surface smears what is far away more: without this the lamp rows drew a fan of streaks on walls that face down the aisle */, gut = smoothstep(.0, e, f).mul(smoothstep(.13, float(.13).sub(e), f)), lamp = smoothstep(float(.80).sub(e.mul(1.6)), .83, f).mul(smoothstep(float(.90).add(e.mul(1.6)), .87, f)), n = sin(q.x.mul(23).add(sin(q.z.mul(17)).mul(2))).mul(sin(q.z.mul(29).add(q.x.mul(7)))).mul(.5).add(.5);
  const green = mix(vec3(.020, .045, .012), vec3(.10, .21, .045), n.mul(smoothstep(.1, .7, f))), wall = green.add(vec3(.34, .31, .25).mul(gut)).add(warm.mul(lamp).mul(float(5.5).div(blur.mul(5).add(1))).mul(e0.add(.05).div(e.add(.05))));
  const end = smoothstep(24.6, 25.4, q.x).mul(step(.25, d.x)), top = mix(vec3(.030, .031, .030), vec3(.20, .19, .165), step(0, d.z)).add(warm.mul(.10).mul(smoothstep(.45, .8, abs(q.y)))); return mix(mix(top, wall, side), vec3(.02, .022, .024), end).mul(U.grow.mul(.92).add(.08));
});
// Placeholder light for fixed parts: the bars over a shelf, plus the wash of all shelves on the aisle, deck, ceiling and walls.
export const wash = Fn(([p, n]: N[]) => {
  const inRack = smoothstep(.70, .80, abs(p.y)).mul(smoothstep(15.45, 15.7, p.x)).mul(smoothstep(24.25, 24.0, p.x)), b = bars(p, n, float(.12)), lv = levelAt(p); const e = b.x.div(b.x.mul(.16).add(1)).mul(lv).mul(.235).mul(inRack).toVar();
  for (const s of [-1, 1]) for (const z of [.80, 1.62, 2.40]) { const d = vec2(p.y.negate().add(s * .95), p.z.negate().add(z)), L = max(length(d), .22), l = d.div(L), c = clamp(dot(n.yz, l).add(.10).div(1.10), 0, 1), up = clamp(l.y.mul(.8).add(.36), .10, 1); e.addAssign(c.mul(up).div(L.add(.25)).mul(.150)); }
  const ends = smoothstep(15.0, 16.2, p.x).mul(smoothstep(27.2, 24.6, p.x)).mul(.50).add(.50); return e.mul(ends).add(n.z.mul(.018).add(.055)).add(smoothstep(23.6, 25.0, p.x).mul(smoothstep(.2, -.6, n.x)).mul(.085)).mul(U.grow.mul(.95).add(.05));
});
// Moving lights (suit lamp, robot headlamps): x = lit side, y = from behind, per light colour.
const spots = Fn(([p, n, back]: N[]) => { const o = vec3(0).toVar(); for (let i = 0; i < 3; i++) { const P = U.spotPos.element(i), D = U.spotDir.element(i), C = U.spotCol.element(i), v = P.xyz.sub(p), L = max(length(v), .08), l = v.div(L), a = dot(l.negate(), D.xyz), cone = smoothstep(D.w, C.w, a), c = dot(n, l), k = clamp(c.add(.2).div(1.2), 0, 1).add(clamp(c.negate(), 0, 1).mul(back)); o.addAssign(C.xyz.mul(cone).mul(k).div(L.mul(L)).mul(smoothstep(P.w, P.w.mul(.5), L))); } return o.div(3.1416); });
// How strongly the spray reaches a point (0..1).
export const misted = Fn(([p]: N[]) => { const d = p.sub(U.mistPos), a = dot(d, U.mistDir), r = length(d.sub(U.mistDir.mul(a))); return U.mistOn.mul(smoothstep(-.02, .10, a)).mul(smoothstep(1.35, .35, a)).mul(smoothstep(a.mul(.60).add(.12), a.mul(.18).add(.01), r)); });
const bump = Fn(([P, N0, st, m]: N[]) => { const q0 = S.dFdx(P), q1 = S.dFdy(P), s0 = S.dFdx(st), s1 = S.dFdy(st), a = cross(q1, N0), b = cross(N0, q0), t = a.mul(s0.x).add(b.mul(s1.x)), w = a.mul(s0.y).add(b.mul(s1.y)), k = S.inverseSqrt(max(max(dot(t, t), dot(w, w)), 1e-12)); return normalize(t.mul(m.x).mul(k).add(w.mul(m.y).mul(k)).add(N0)); });

// ---- fixed parts
// The crops shade the shelves they stand on. Baked light does not know the plants, so this stays as occlusion after the bake.
const shelfShade = Fn(([p, n]: N[]) => { const f = fract(p.z.sub(.245).div(DZ)), y = abs(p.y), inside = smoothstep(.79, .86, y).mul(smoothstep(15.5, 15.7, p.x)).mul(smoothstep(24.2, 24.0, p.x)), spots = sin(p.x.mul(33.7)).mul(sin(p.y.mul(39).add(p.x.mul(5)))).mul(.5).add(.5), top = smoothstep(.3, .8, n.z).mul(smoothstep(.16, .08, f)); return mix(float(1), mix(float(.30), float(.78), spots), top.mul(inside)).mul(mix(float(1), float(.52), smoothstep(1.50, 1.64, y))); });
export function paintMaterial() {   // code-built parts: vertex paint over the cream or sage tile map
  const m = new THREE.MeshStandardNodeMaterial(); const pc = inside(attribute('paint', 'vec4')), ps = inside(attribute('surf', 'vec4')), st = inside(uv(1)).mul(.62), su = uv(1).mul(.62), Ng = normalize(inside(S.normalGeometry)), c = (texture(assets.texture('tile_cream'), st) as N).grad(S.dFdx(su), S.dFdy(su)).rgb.div(vec3(.797, .748, .616)), g = (texture(assets.texture('tile_sage'), st) as N).grad(S.dFdx(su), S.dFdy(su)).rgb.div(vec3(.163, .202, .148)), wear = mix(vec3(1), mix(c, g, pc.w), ps.z), base = pc.xyz.mul(pc.xyz).mul(clamp(wear, 0, 1.6));
  m.colorNode = base; m.metalnessNode = ps.x; m.roughnessNode = clamp(ps.y.add(float(1).sub(dot(wear, vec3(.333))).mul(.5)), .12, 1); const nt = (texture(assets.texture('tile_cream_n'), st) as N).grad(S.dFdx(su), S.dFdy(su)).xy.mul(2).sub(1).mul(vec2(.35, -.35)).mul(ps.z), N1 = bump(positionWorld, Ng, su, nt).toVar(); m.normalNode = normalize(S.cameraViewMatrix.mul(vec4(N1, 0)).xyz); m.aoNode = shelfShade(positionWorld, Ng); finish(m, base, ps.x, ps.y, N1); return m;
}
export function modelMaterial(src: THREE.MeshStandardMaterial, tint?: N, rough = .30, metal = 1, relief = 1, soft = 0) {   // a Higgsfield model merged by mergeModel()
  const m = new THREE.MeshStandardNodeMaterial(); const t0 = texture(src.map!, uv(1)), c = baked.closeDetail((soft ? (t0 as N).bias(soft) : t0).rgb.mul(tint ?? vec3(1))), o: N = src.roughnessMap ? texture(src.roughnessMap, uv(2)) : vec4(1, .6, 0, 1); m.colorNode = c; const ro = max(o.y, rough), me = o.z.mul(metal); m.roughnessNode = ro; m.metalnessNode = me; let N1: N = normalize(inside(S.normalGeometry)); if (src.normalMap && relief > 0) { N1 = bump(positionWorld, N1, uv(2), texture(src.normalMap, uv(2)).xy.mul(2).sub(1).mul(vec2(src.normalScale.x, src.normalScale.y).mul(relief))).toVar(); m.normalNode = normalize(S.cameraViewMatrix.mul(vec4(N1, 0)).xyz); } finish(m, c, me, ro, N1); return m;
}
const statics: THREE.MeshStandardNodeMaterial[] = [], bakedGlow = new WeakMap<THREE.Material, () => N>();
// Adds the room's reflection (always) and the placeholder light (until dropPlaceholder) to a fixed material.
function finish(m: THREE.MeshStandardNodeMaterial, base: N, metal: N, rough: N, N1: N) {
  const make = (light: boolean) => Fn(() => { const p = positionWorld, n = N1, v = normalize(cameraPosition.sub(p)), r = reflect(v.negate(), n), nv = max(dot(n, v), 0), f = pow(clamp(float(1).sub(nv), 0, 1), 5).mul(smoothstep(.02, .26, nv)), F = mix(vec3(.04), base, metal).add(vec3(f.mul(float(1).sub(rough)).mul(float(1).sub(rough)).mul(.6))), rr = clamp(rough, .20, 1), s = room(p, r, rr).mul(F).mul(float(1).sub(rr.mul(rr).mul(.62))).mul(.80); const occ = mix(float(1), smoothstep(-.05, .30, p.z), .5); const o = s.mul(occ).toVar(); if (light) o.addAssign(base.mul(float(1).sub(metal.mul(.82))).mul(vec3(.975, .955, .80)).mul(wash(p, n)).mul(shelfShade(p, n)).mul(U.stat)); return o; })();
  m.emissiveNode = make(true); bakedGlow.set(m, () => make(false)); statics.push(m);
}
export function dropPlaceholder() { for (const m of statics) { m.emissiveNode = bakedGlow.get(m)!(); m.needsUpdate = true; } }
// A copy of a fixed material that is lit by a baked map (first texture coordinates) instead of the placeholder.
export function withLightmap(m: THREE.MeshStandardNodeMaterial, map: THREE.Texture, intensity: number) { const c = m.clone() as THREE.MeshStandardNodeMaterial; map.channel = 0; c.lightMap = map; c.lightMapIntensity = intensity; const g = bakedGlow.get(m); if (g) { c.emissiveNode = g(); bakedGlow.set(c, g); } return c; }

// ---- plants
export const LEAF_FLOATS = 16;   // per plant: position + size, rotation, tint + lamp, rib colour (x < 0: keep) + seed
export interface PlantLook { lettuce?: THREE.MeshStandardMaterial; }
export function plantMaterial(look: PlantLook = {}, cheap = false) {
  const m = new THREE.MeshBasicNodeMaterial(), L0 = !!look.lettuce; m.side = THREE.DoubleSide; const i0 = attribute('i0', 'vec4'), i1 = attribute('i1', 'vec4'), i2 = attribute('i2', 'vec4'), i3 = attribute('i3', 'vec4'), pc = attribute('tone', 'vec4'), px = attribute('live', 'vec4'); const rot = (q: N, a: N) => a.add(cross(q.xyz, cross(q.xyz, a).add(a.mul(q.w))).mul(2));
  // vertex: grow, sway, spray, and give way to the visitor
  m.positionNode = Fn(() => {
    const p = rot(i1, positionLocal.mul(i0.w)).add(i0.xyz).toVar(), f = px.x, s = i3.w.mul(40), t = U.time, ph = px.w.mul(6.283).add(s); const c = p;
    const slow = vec3(sin(t.mul(.9).add(c.x.mul(1.7)).add(s)).add(sin(t.mul(1.7).add(ph)).mul(.4)), sin(t.mul(.73).add(c.x.mul(2.1)).add(s.mul(1.3))), sin(t.mul(1.1).add(ph)).mul(.5)).mul(f.mul(f)).mul(.0075);
    const w = misted(p), fl = vec3(sin(t.mul(23).add(ph)), sin(t.mul(29).add(ph.mul(1.7))), sin(t.mul(26).add(ph.mul(2.3)))).mul(.0055).add(U.mistDir.mul(sin(t.mul(3.1).add(ph)).mul(.35).add(.65)).mul(.030)).mul(w).mul(f);
    const d = p.sub(U.player), L = max(length(d.mul(vec3(1, 1, .8))), .02), k = smoothstep(.58, .16, L), away = vec3(d.x, d.y.add(sign(p.y).mul(.10)), d.z.mul(.5)).div(L).mul(k).mul(k.mul(.35).add(.65)).mul(f).mul(.13); return p.add(slow).add(fl).add(away);
  })();
  const vn = inside(rot(i1, S.normalGeometry)), tone = inside(pc), live = inside(px), tint = varying(i2), rib = varying(i3), P = positionWorld;
  const spot = varying(S.positionGeometry); const shade = Fn(() => {
    const st = L0 ? vec2(spot.x.add(spot.z.mul(.6)), spot.y.add(spot.z.mul(.8))).mul(6.5) : uv(), sm = uv(), V = normalize(cameraPosition.sub(P)); let c: N, a: N, nt: N, vein: N, gloss: N; const L = look.lettuce;
    if (L) { const x = texture(L.map!, sm), q = abs(fract(st).mul(2).sub(1)), at = vec2(.082, .075).add(q.mul(vec2(.105, .115))), d = texture(assets.texture('leaves'), at).g.div(.085), y = texture(assets.texture('leaves_n'), at), leafy = step(.05, live.y); c = x.rgb.mul(mix(float(1), clamp(d, .35, 1.8).mul(.36).add(.62), leafy)); a = float(1); nt = y.xy.mul(2).sub(1).mul(vec2(.85, -.85)).mul(leafy); vein = y.z; gloss = float(1); }
    else { const x = texture(assets.texture('leaves'), st), y = texture(assets.texture('leaves_n'), st); c = x.rgb; const sz = st.mul(2048), dx = S.dFdx(sz), dy = S.dFdy(sz), lod = max(S.log2(max(dot(dx, dx), dot(dy, dy))).mul(.5), 0); a = x.a.mul(lod.mul(.20).add(1)); nt = y.xy.mul(2).sub(1).mul(vec2(1, -1)); vein = y.z; gloss = float(1); }
    const face = select(frontFacing, float(1), float(-1)), N0 = normalize(vn).mul(face), n = cheap ? N0 : bump(P, N0, st, nt.mul(L ? .75 : .85).mul(face)); const thin = live.y;
    const base = c.mul(tone.xyz).mul(tone.xyz).mul(4).toVar(), l0 = dot(base, vec3(.3, .6, .1)); base.assign(max(mix(vec3(l0), base, 1.42), 0).mul(.80)); const own = step(0, rib.x), hue = c.mul(tone.xyz).mul(tone.xyz).mul(4), red = smoothstep(.05, .19, hue.r.sub(hue.g.mul(1.02))).mul(own); if (!L) base.assign(mix(base, vec3(min(base.r, base.g.mul(.82)), base.g, base.b.mul(.55)).mul(pow(clamp(l0.div(.085), .15, 6), -.42)), own.mul(float(1).sub(red)))); base.assign(mix(base.mul(tint.xyz), rib.xyz.mul(dot(base, vec3(1.35, .3, .3)).add(.16)), red));
    if (L) { const w = live.w.mul(step(0, rib.x)), lum = dot(base, vec3(.35, .55, .1)); base.assign(mix(base, rib.xyz.mul(lum.mul(2.2).add(.02)), smoothstep(.16, .62, w))); }
    const lum = dot(base, vec3(.3, .6, .1)), under = mix(base, mix(vec3(lum), base, .80).mul(1.12).add(vec3(.006, .009, .005)), thin); base.assign(select(frontFacing, base, under));
    const ao = tone.w.mul(tone.w), b0 = bars(P, n, float(.30)), b = b0.div(b0.mul(.10).add(1)), lv = tint.w.mul(U.grow), wet = misted(P).mul(U.mistOn).add(live.z.mul(.25)); const vb = b.y.mul(thin).mul(float(1.10).sub(vein.mul(.75)));
    const Ef = b.x.mul(lv).mul(ao.mul(.72).add(.28)).mul(.86), Et = vb.mul(lv).mul(ao.mul(.6).add(.4)).mul(1.05), amb = ao.mul(lv.mul(.075).add(U.grow.mul(.055)).add(.005)).mul(n.z.mul(.22).add(.95)).mul(smoothstep(2.36, 2.50, P.z).mul(4.5).add(1)).add(smoothstep(25.12, 25.26, P.x).mul(.22).mul(ao.mul(.6).add(.4))); const trans = vec3(pow(max(base.g, 0), float(.80)).mul(.80), pow(max(base.g, 0), float(.72)).mul(1.0), base.b.mul(.35)).mul(mix(vec3(1), base.div(max(lum, .02)), .55)).mul(.50);
    const o = base.mul(warm.mul(Ef).add(vec3(1, .95, .80).mul(amb))).add(trans.mul(warm).mul(Et)).toVar();
    // sheen of the bars, drawn out along the leaf, sharper on wet leaves
    const r = reflect(V.negate(), n), ry = r.yz.div(max(length(r.yz), 1e-3)), k = clamp(S.ceil(P.z.sub(Z0).div(DZ)), 0, 3), zl = k.mul(DZ).add(Z0), dz = max(zl.sub(P.z), .02), sh = float(0).toVar(), pw = mix(float(9), float(60), clamp(gloss.mul(live.z.mul(.5).add(wet)), 0, 1)); for (const y of LAMP_Y) { const d = vec2(sign(P.y).mul(y).sub(P.y), dz), D = max(length(d), .05), q = max(dot(ry, d.div(D)), 0); sh.addAssign(pow(q, pw).mul(length(r.yz)).div(D.add(.10))); } const fr = pow(clamp(float(1).sub(max(dot(n, V), 0)), 0, 1), 5).mul(.55).add(.038);
    o.addAssign(warm.mul(sh.mul(fr).mul(lv).mul(ao).mul(wet.mul(3.2).add(.62)).mul(live.z.mul(1.1).add(.25)))); o.addAssign(vec3(.10, .11, .085).mul(fr).mul(ao).mul(U.grow).mul(live.z.add(.2)));
    o.addAssign(base.mul(spots(P, n, thin.mul(.55))).mul(ao.mul(.6).add(.4)));
    o.assign(vec3(o.r.mul(.985), o.g, o.b.add(o.g.mul(.075))));   // the film's leaves are a little less yellow (measured: blue to green .42)
    return vec4(o, a);
  })();
  const w = shade.toVar(); m.colorNode = w; if (!look.lettuce) { m.alphaTest = .42; m.alphaToCoverage = true; } return m;
}
// Baked light from the shared atlas: same as withLightmap, but for one tile of it.
export function withAtlas(m: THREE.MeshStandardNodeMaterial, rect: [number, number, number]) { const c = m.clone() as THREE.MeshStandardNodeMaterial, g = bakedGlow.get(m); const E = baked.atlas('green', rect, normalWorld); const col = (m as any).colorNode ?? vec3(.5), me = (m as any).metalnessNode ?? float(0); const lit = col.rgb.mul(float(1).sub(me)).mul(E); (c as any).emissiveNode = g ? lit.add(g()) : (m as any).emissiveNode ? lit.add((m as any).emissiveNode) : lit; return c; }
