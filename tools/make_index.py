"""Builds docs/asset-index.md and docs/census.md from docs/index/*.md, tools/survey.tsv and a census run (work/census.txt)."""
import re, glob
desc = {}
for f in glob.glob('docs/index/*.md'):
    for l in open(f):
        c = [x.strip() for x in l.strip().strip('|').split('|')]
        if len(c) >= 3 and '/' in c[1]:
            for a in re.findall(r'([a-z_]+/[a-z_0-9]+)', c[1]): desc.setdefault(a, c[2])
cen = {}
for l in open('work/census.txt'):
    m = re.match(r'(\S+)\s+meshes\s+(\d+)\s+inst\s+(\d+)\s+tris\s+(\d+)\s+instanced\s+(\d+)\s+materials\s+(\d+)', l)
    if m: cen[m[1]] = m.groups()[1:]
rows = [l.rstrip('\n').split('\t') for l in open('tools/survey.tsv') if l.strip() and l[0] != '#']
extra = {"avionics_recorder_slot": "Recorder slot in the rack with the recorder pulled out on its slides: formed housing, slide rails, latch catches, ribbon cable, rear connector, slot lamp", "earth_day_cyclone": "Earth day side: marched cloud deck with a cyclone (eye, eyewall, spiral bands, cirrus outflow, cumulus fields), ocean, coast, atmosphere with thin limb", "earth_night": "Earth night side: city lights clustered on coasts and rivers, aurora curtains, airglow, stars", "earth_sunrise": "Orbital sunrise: sun through the limb, refracted colour bands, starburst", "tug_plumes": "Thruster plumes in vacuum (tow manoeuvre: four forward thrusters and one attitude jet)", "ext_station": "Whole station assembled", "ext_ring_segment": "Outer face of the habitat ring with the rim sign and a damaged area", "ext_ring_segment_inner": "Hub-facing side of the habitat ring", "avionics_full": "Avionics bay assembled, work-light view", "avionics_hatch": "Greenhouse hatch, closed, seen from the avionics bay", "avionics_hatch_open": "Greenhouse hatch, open: film side and greenhouse side", "avionics_structure": "Avionics bay hull, ceiling, floor and bulkheads without racks"}
beats = {"ext": "1, 2, 8", "mirror": "1, 6, 8", "dock": "2, 8", "tug": "8", "cockpit": "2", "corridor": "3", "avionics": "4, 5", "greenhouse": "5, 6, 7", "cupola": "5, 6, 7", "plant": "5, 6, 7", "robot": "5, 6, 7", "suit": "2, 3, 4, 5, 7", "tablet": "7", "earth": "1, 2, 6, 7, 8"}
o = ["# Asset index", "", "Every distinct modelled thing in the film. Survey sheet: `<id>.jpg` = 2x2 (top: clay wide, clay close; bottom: colour wide, colour close).", "", "| id | registered asset | beats | what it is | triangles (unique) |", "|---|---|---|---|---|"]
for r in rows:
    d = extra.get(r[0]) or desc.get(r[1], ""); t = cen.get(r[1]); o.append("| %s | `%s` | %s | %s | %s |" % (r[0], r[1], {"tug_ring": "2, 8"}.get(r[0]) or beats.get(r[0].split('_')[0], ""), d[:420], f"{int(t[2]):,}" if t else ""))
o += ["| fx_dust_shafts | film frames only | 3, 4, 5 | Heterogeneous dust, sun shafts, lamp cone, floating specks | |", "| fx_mist | film frames only | 5 | Mist spray from the robot's nozzle | |"]
open('docs/asset-index.md', 'w').write("\n".join(o) + "\n")
c = ["# Geometry census", "", "Counted by `lantern census` from the built scenes.", "", "| asset | meshes | instances | unique triangles | instanced triangles | materials |", "|---|---|---|---|---|---|"]
for a in dict.fromkeys(r[1] for r in rows):
    if a in cen: g = cen[a]; c.append("| `%s` | %s | %s | %s | %s | %s |" % (a, g[0], g[1], f"{int(g[2]):,}", f"{int(g[3]):,}", g[4]))
c += ["", "Film sets (frame logs), unique / instanced triangles: beat 1: 17 M / 110 M; beat 2: 22 M / 114 M; beat 3: 11.9 M / 25.1 M; beat 4: 5.9 M / 15.8 M; beat 5: 19.1 M / 79 M; beat 6: 17.2 M / 138 M; beat 7: 15.0 M / 64 M; beat 8: 20.8 M / 114 M."]
open('docs/census.md', 'w').write("\n".join(c) + "\n"); print(len(rows) + 2, "families;", sum(1 for r in rows if not (extra.get(r[0]) or desc.get(r[1]))), "without description")
