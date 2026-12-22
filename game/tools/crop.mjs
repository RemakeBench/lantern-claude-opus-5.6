import sharp from 'sharp'; import fs from 'node:fs';
const S = '../work/review11/survey/', F = '../work/review11/film/', O = 'higgsfield/in/';
const Q = { bl: [0, 720], br: [1280, 720] };
const L = [['robot_full','bl'],['robot_full','br'],['robot_arm','bl'],['tug_exterior','bl'],['tug_exterior','br'],['cockpit_dash','bl'],['cockpit_stick','br'],['avionics_recorder','bl'],['tablet_body','bl'],['avionics_hatch','br'],['avionics_rack','br'],['corridor_porthole','bl'],['corridor_floor','br'],['greenhouse_rack','br'],['cupola','bl'],['ext_ring_segment','bl'],['dock_port','bl'],['plant_lettuce','bl'],['plant_tomato','bl'],['suit_arm_left','bl']];
for (const [n, q] of L) { const [l, t] = Q[q]; await sharp(S + n + '.jpg').extract({ left: l, top: t, width: 1280, height: 720 }).jpeg({ quality: 92 }).toFile(`${O}ref_${n}${q === 'br' ? '_b' : ''}.jpg`); }
for (const [f, n] of [['f0735','corridor'],['f1120','recorder_in_bay'],['f1500','greenhouse'],['f0150','station'],['f0520','cockpit'],['f1770','cupola_night'],['f1960','tablet_hands'],['f2170','sunrise']]) await sharp(F + f + '.jpg').resize(1920).jpeg({ quality: 92 }).toFile(`${O}film_${n}.jpg`).catch(async () => sharp('../docs/stills/' + f + '.jpg').resize(1920).jpeg({ quality: 92 }).toFile(`${O}film_${n}.jpg`));
console.log(fs.readdirSync(O).filter(x => /^(ref|film)_/.test(x)).join(' '));
