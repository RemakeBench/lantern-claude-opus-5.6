// Makes the web copies of the Earth maps and both index files. Run from game/:  node bake/tools/earth_web.mjs
import sharp from 'sharp'; import { mkdirSync, statSync, writeFileSync, existsSync, readdirSync, unlinkSync } from 'node:fs'; import { createHash } from 'node:crypto'; import { readFileSync } from 'node:fs';
const SRC = 'bake/out/earth', DST = 'public/earth'; mkdirSync(DST, { recursive: true }); for (const f of readdirSync(DST)) unlinkSync(`${DST}/${f}`);
// [region, map, size, format, quality]   data maps use JPEG 4:4:4, because WebP halves the resolution of colour differences
const plan = [
  [0, 'cloud', 4096, 'jpg', 86], [0, 'cloudn', 4096, 'jpg', 80], [0, 'surface', 2048, 'webp', 90], [0, 'ground', 1024, 'jpg', 90],
  [1, 'cloud', 2048, 'jpg', 88], [1, 'cloudn', 2048, 'jpg', 82], [1, 'surface', 2048, 'webp', 86], [1, 'ground', 2048, 'jpg', 88], [1, 'lights', 4096, 'webp', 93],
  [2, 'cloud', 2048, 'jpg', 88], [2, 'cloudn', 2048, 'jpg', 84], [2, 'surface', 2048, 'webp', 86], [2, 'ground', 1024, 'jpg', 90], [2, 'lights', 2048, 'webp', 90]];
const sha = f => createHash('sha256').update(readFileSync(f)).digest('hex').slice(0, 16);
const full = {}, web = {}; let total = 0;
for (const [r, m, n, ext, q] of plan) {
  const s = `${SRC}/r${r}_${m}.png`, d = `${DST}/r${r}_${m}.${ext}`; if (!existsSync(s)) throw new Error('missing ' + s);
  const small = await sharp(s).resize(n, n, { kernel: 'cubic' }).raw().toBuffer(); let p = sharp(small, { raw: { width: n, height: n, channels: 3 } });
  p = ext === 'jpg' ? p.jpeg({ quality: q, chromaSubsampling: '4:4:4', mozjpeg: true }) : p.webp({ quality: q, smartSubsample: true, effort: 5 }); await p.toFile(d);
  const back = await sharp(d).raw().toBuffer(), e = [0, 0, 0]; for (let i = 0; i < back.length; i++) e[i % 3] += (back[i] - small[i]) ** 2; const rms = e.map(x => +Math.sqrt(x / n / n).toFixed(2));
  const by = statSync(d).size; total += by; console.log(`r${r} ${m.padEnd(8)} ${n} ${ext} q${q} ${(by / 1e6).toFixed(2)} MB  rms error /255: ${rms.join(' ')}`);
  (full[r] ??= {})[m] = { file: `r${r}_${m}.png`, size: 4096, sha256: sha(s) }; (web[r] ??= {})[m] = { file: `r${r}_${m}.${ext}`, size: n, bytes: by, rms };
}
console.log('total', (total / 1e6).toFixed(2), 'MB');
const common = {
  about: "Regional Earth maps from the film's generator (src/render/earthgen.h, earth.h). Three regions, each a square seen from 420 km up.",
  image: 'Row 0 is north, column 0 is west. With three.js defaults (flipY = true) uv.x grows east and uv.y grows north, as in uvFromKm below. Load every map with NoColorSpace and decode in the shader; clamp to edge; mipmaps plus anisotropy 8 are recommended (grazing view of the limb).',
  projection: {
    type: 'azimuthal equidistant around the map centre, stored on a cubic scale so the centre is finest', halfExtentKm: 2700, earthRadiusKm: 6371, stationAltitudeKm: 420, texelKm: '4096 px: 0.42 at the centre, 3.1 at the edge',
    kmFromUv: 'w = 2*uv - 1;  km = 2700 * w * (0.32 + 0.68*w*w)   (per axis: x east, y north)',
    uvFromKm: 'per axis: q = km / 1836;  a = q / (2*s3) with s = sqrt(0.32/0.68/3) = 0.396059, s3 = s^3 = 0.0621273;  w = 2*s*sinh(asinh(a)/3);  uv = 0.5*w + 0.5, clamped to 0..1',
    kmFromPoint: "P = point relative to the Earth's centre in km, axes x east, y north, z up through the station.  rh = length(P.xy);  km = P.xy * (6371 * atan2(rh, P.z) / rh) + (ox, oy).  (ox, oy) is the point of the map below the station; it moves 7.6 km/s eastwards",
    note: 'from 420 km the horizon is 2,250 km away on the ground, so the maps cover the whole visible disc while |ox| and |oy| stay below about 450 km (region 1 uses oy = -500; only its far southern rim is clamped). Fade clouds out beyond 2686 km as the film does.' },
  channels: {
    cloud: { r: 'vertical optical thickness: tau = -6*ln(1 - r) (use max(1-r, 1/512))', g: 'cloud top height in km = 13*g', b: 'cirrus amount c = -ln(1 - b); a thin sheet at 11 km with vertical optical thickness 0.16*c' , use: 'opacity seen at zenith cosine mu: 1 - exp(-(0.8*tau + 0.16*c)/max(mu, 0.1))' },
    cloudn: { r: 'cloud-top normal, east = 2*r - 1', g: 'north = 2*g - 1 (z = sqrt(1 - x*x - y*y)); film shading: slope = clamp(dot(n, sun)/max(sun.z, 0.12), 0.12, 1.75)', b: 'sun visibility of the cloud top 0..1 for a sun at local (-0.821, 0, 0.571), which is the film daylight of beats 1 and 2; ignore it for other suns' },
    surface: { rgb: 'sRGB-encoded diffuse albedo. Water is stored 4x brighter to survive 8 bits: albedo = srgbToLinear(rgb) * mix(0.25, 1, ground.r)' },
    ground: { r: 'land fraction (1 land, 0 water): use 1 - r as the mask of the sun glint', g: 'land height h = 1.6*g*g, relative units (mountains start near 0.45, snow near 0.86)', b: 'moonlit relief factor ld = 8*b*b; night ground radiance = (0.0080, 0.0100, 0.0135) * night * ld' },
    lights: { rgb: 'city light radiance, linear = 24 * pow(rgb, 2.2), already coloured; multiply by `night` and by saturate(0.10 - 7*dot(up, sun)). Clouds pick up about 0.10 of its luminance as a warm glow (1, .62, .30)' } },
  units: 'Film radiance: sun irradiance sunL is about (100, 98, 95); a surface of albedo a in full sun has radiance a*sunL*cos/pi. exposure multiplies radiance before the AgX-like curve.',
  sunFrame: 'all vectors below are in station space (exterior frame for beats 1, 2, 8; interior frame for 3, 5, 6, 7); the Earth frame is east/north/up in station space, north = cross(up, east)',
  film: {
    beat1_establishing: { region: 0, up: [0, 0, 1], east: [0.0995, 0.995, 0], sun: [-0.2272, -0.8263, 0.5164], sunL: [142, 134, 122], ox: '-40 + 7.6*t', oy: 0, exposure: 0.047 },
    beat2_docking: { region: 0, up: [0, 0, 1], east: [-0.7071, 0.7071, 0], sun: [0.6547, -0.4435, 0.6124], sunL: [100, 98, 95], ox: '7.6*t', oy: 0, exposure: 0.055 },
    beat3_corridor: { region: 0, up: [-0.752, 0.1, 0.652], east: '(0,1,0) made perpendicular to up', sun: [0.3586, 0.777, 0.518], earthSunL: [46, 45, 43], ox: 0, oy: 0, exposure: 2.2 },
    beat5_greenhouse: { region: 1, up: [-0.177, 0, 0.984], east: [0, -1, 0], night: 4.2, aurora: 1.1, stars: 0.38, ox: -80, oy: -500 },
    beat6_cupola: { region: 1, up: [-0.177, 0, 0.984], east: [0, -1, 0], sun: [-0.7620, 0.6350, -0.1270], sunL: [17, 11, 5.4], night: '3.0 rising to 7.6 at dusk', aurora: '1.5 to 3.0', stars: '0 to 0.38', ox: '-40 + 7.6*t', oy: -500, exposure: 1.5 },
    beat7_choice: { region: 1, up: [-0.177, 0, 0.984], east: [0, -1, 0], night: 3.6, aurora: 3.0, stars: 0.38, ox: '36 + 7.6*t', oy: -500, exposure: 0.66 },
    beat8_sunrise: { region: 2, up: [0, 0, 1], east: [-0.9806, 0.1961, 0], sun: 'horizontal (-0.760, 0.650, 0), elevation -20.35 to -17.9 degrees over 7 s', sunL: [100, 98, 95], night: 14, ox: '7.6*t', oy: 0, exposure: '0.32 to 0.20' } },
  atmosphere: { heightKm: 100, rayleigh: [0.005802, 0.013558, 0.0331], rayleighScaleKm: 8, mie: 0.0032, mieAbsorption: 0.00036, mieScaleKm: 1.2, mieG: 0.78, ozone: [0.00065, 0.001881, 0.000085], ozoneLayerKm: [25, 15], note: 'coefficients per km; the full formulas are in src/render/earth.h, skyEarth()' } };
const names = { 0: 'day side with the cyclone (eye at x 330, y 420 km)', 1: 'night side with city lights', 2: 'sunrise, scattered storm towers' };
const mk = maps => JSON.stringify({ ...common, regions: Object.fromEntries(Object.entries(maps).map(([r, m]) => [r, { name: names[r], maps: m }])) }, null, 1);
writeFileSync(`${SRC}/index.json`, mk(full)); writeFileSync(`${DST}/index.json`, mk(web));
if (total > 14e6) { console.error('OVER 14 MB'); process.exit(1); }
