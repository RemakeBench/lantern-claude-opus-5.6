// Writes PLAYTEST.md from the test results in work/. node tools/playtest.mjs
import fs from 'node:fs'; const J = f => JSON.parse(fs.readFileSync('work/' + f, 'utf8')), has = f => fs.existsSync('work/' + f); const esc = s => String(s ?? '').replace(/\|/g, '/').replace(/\n/g, ' ');
const A = J('fin_abort.json'), C = J('fin_confirm.json'), GA = J('fin_gl2_abort.json'), GC = J('fin_gl2_confirm.json'), F = J('faults.json'), V = J('verbs.json'), G = J('gamepad.json'), P = [...J('fin_perf_webgpu.json'), ...J('fin_perf_webgl2.json')], S = J('static.json'); const nOk = r => r.checks.filter(c => c.ok).length, d = (r, n) => r.checks.find(c => c.name === n)?.detail ?? ''; const cam = r => d(r, 'gameplay camera owns every frame');
const SEEN = { 5: 'ABORT', 7: 'ABORT' };   // these logs jump from the choice to the credits within one command; the ending is read from the player's screenshots of the tablet (108.jpg, 104.jpg)
const players = [1, 2, 3, 4, 5, 6, 7].filter(i => fs.existsSync(`docs/playtest/stranger${i}_log.json`)).map(i => { const l = JSON.parse(fs.readFileSync(`docs/playtest/stranger${i}_log.json`, 'utf8')), sec = t => t.split(':').reduce((a, v) => a * 60 + +v, 0), end = l.findIndex(x => /^end_|^credits/.test(x.beat)), e = l[end < 0 ? l.length - 1 : end], w = (sec(e.at) - sec(l[0].at)) / 60; const by = b => l.filter(x => b.includes(x.beat)).length; return { i, turns: l.length, play: Math.round(Math.max(...l.filter(x => !['title', 'credits'].includes(x.beat)).map(x => x.time))), wall: Math.round(w), end: e.beat === 'end_abort' ? 'ABORT' : e.beat === 'end_deorbit' ? 'CONFIRM' : e.beat === 'credits' ? SEEN[i] : 'not reached', dock: by(['dock']), cor: by(['corridor']), bay: by(['bay']), hatch: by(['seam']), green: by(['greenhouse']), cup: by(['cupola', 'choice']) }; }); const mmss = s => `${Math.floor(s / 60)} min ${s % 60} s`;
const beats = { title: 'Title', dock: 'Docking', corridor: 'Corridor', bay: 'Avionics bay', greenhouse: 'Greenhouse', cupola: 'Cupola', choice: 'Choice' }; const perf = be => { const rows = Object.entries(beats).map(([b, n]) => `| ${n} | ` + ['high', 'medium', 'low'].map(q => { const r = P.find(x => x.backend === be && x.quality === q && x.beat === b); return r ? `${r.fps} (${r.p95})` : 'not measured'; }).join(' | ') + ' |'); return rows.join('\n'); }; const lows = be => Math.min(...P.filter(x => x.backend === be && x.quality === 'high').map(x => x.fps));
const vals = c => c.map(r => `| ${r.check} | ${r.pass ? 'yes' : '**no**'} | ${esc(r.value)} |`).join('\n');
const md = `# LANTERN, the game: playtest evidence

Written by \`tools/playtest.mjs\` from the results of the last run on the finished build (\`dist/\`), ${fs.statSync('work/fin_static.log').mtime.toISOString().slice(0, 16).replace('T', ' ')} UTC.
Every test plays in real Google Chrome with real key and mouse events. The page only shows its state (\`window.LANTERN\`, read-only); no test moves the player or sets a speed.

| Check | Result |
|---|---|
| Whole route, ABORT ending, WebGPU | ${nOk(A)} of ${A.checks.length} checks, ${Math.round(A.seconds)} s |
| Whole route, CONFIRM ending, WebGPU | ${nOk(C)} of ${C.checks.length} checks, ${Math.round(C.seconds)} s |
| Same two routes on the WebGL 2 fallback | ${nOk(GA)} of ${GA.checks.length} and ${nOk(GC)} of ${GC.checks.length} checks |
| Faults injected on purpose | ${F.filter(f => f.good).length} of ${F.length} noticed |
| Everything else a player can do | ${V.filter(v => v.pass).length} of ${V.length} |
| A file that fails to load | ${fs.readFileSync('work/fin_broken.log', 'utf8').startsWith('ok') ? 'gives the player a message' : '**no message**'} |
| Gamepad (simulated controller, no real one here) | ${G.filter(v => v.pass).length} of ${G.length} |
| Lowest frame rate at 1920x1080, High, frame cap off | ${lows('webgpu')} fps on WebGPU, ${lows('webgl2')} fps on WebGL 2 |
| Download before the title screen | ${S.megabytes} MB in ${S.requests} files, ${S.bad.length} missing, nothing from outside |
| First-time players who reached an ending | ${players.filter(p => p.end !== 'not reached').length} of ${players.length} |

Also here: \`playthrough.webm\` (the ABORT run above, 1280x720, with sound) and \`screens/\` (each beat beside its film frame).

## The route, with coordinates

Metres in the station: x runs from the airlock (-1.75) to the cupola window (25.8). While docking, the tug's position is given instead.

| Arrival | Second | ABORT run | CONFIRM run |
|---|---|---|---|
${A.beats.map((b, i) => { const c = C.beats[i], p = q => b.beat.startsWith('dock') ? 'tug ' + q.tug.map(v => v.toFixed(1)).join(', ') : b.beat === 'title' ? '' : q.pos.map(v => v.toFixed(2)).join(', '); return `| ${{ title: 'Title', dock_start: 'Docking starts', corridor: 'Corridor', bay: 'Avionics bay', seam: 'Hatch 05', greenhouse: 'Greenhouse', cupola: 'Cupola' }[b.beat] ?? b.beat} | ${b.sec.toFixed(0)} | ${p(b)} | ${c ? p(c) : ''} |`; }).join('\n')}

## Every verb on the route, measured

| Check | ABORT run | CONFIRM run |
|---|---|---|
${A.checks.filter(c => !/no page errors|exception/.test(c.name)).map(c => `| ${c.name} | ${c.ok ? '' : '**FAILED** '}${esc(c.detail).replace(/\{.*"vel":\[([^\]]+)\].*\}/, (_, v) => `pushed off at ${Math.hypot(...v.split(',').map(Number)).toFixed(2)} m/s`) || 'yes'} | ${esc(C.checks.find(x => x.name === c.name)?.detail).replace(/\{.*"vel":\[([^\]]+)\].*\}/, (_, v) => `pushed off at ${Math.hypot(...v.split(',').map(Number)).toFixed(2)} m/s`) || 'yes'} |`).join('\n')}

Rows that begin with "seen" count pixels in the picture itself. The others read the game's state.

**Camera.** ${cam(A)}. The game counts, on every frame it draws, whether the picture came from the player's own camera.

## Everything else a player can do

| Check | Passed | Measured |
|---|---|---|
${vals(V)}

## Faults injected on purpose

The test changes the served game inside the test browser (never the files), and the same check must pass normally and fail when broken.

| What was broken | Normal | Broken | Noticed |
|---|---|---|---|
${F.map(f => `| ${f.check} | ${esc(f.normal.value)} | ${esc(f.broken.value)} | ${f.good ? 'yes' : '**no**'} |`).join('\n')}

## Gamepad

| Check | Passed | Measured |
|---|---|---|
${vals(G)}

## Frame rate

Apple M1 Pro, Chrome, 1920x1080, frame cap off. Frames per second, with the 95th percentile frame time in milliseconds in brackets. 60 fps needs 16.7 ms. Low draws at 1440x810 and enlarges. Other programs were running on this Mac: before each group they used ${[...new Set(P.map(r => r.load))].sort((a, b) => a - b).filter((v, i, l) => i === 0 || i === l.length - 1).join(' to ')} % of the graphics chip. They cost speed. The greenhouse on High, in runs of the last two hours: WebGPU 118 fps with 9 % in use by others and 97 fps with 37 %; WebGL 2 108 to 110 fps with 0 % and 82 fps with 52 %. The slowest run of the day, without the load measured, gave 73 fps on WebGPU. One measurement was repeated because the test browser hung on launch, before it had opened the game.

**WebGPU**

| Place | High | Medium | Low |
|---|---|---|---|
${perf('webgpu')}

**WebGL 2 fallback**

| Place | High | Medium | Low |
|---|---|---|---|
${perf('webgl2')}

Full routes at 1280x720 with the normal frame cap: ${[A, C, GA, GC].map(r => r.perf.fps.toFixed(1)).join(', ')} fps over the last seconds. The longest single frame in that window was ${Math.max(...[A, C, GA, GC].map(r => r.perf.max)).toFixed(0)} ms.

## First-time players

Fresh AI agents who knew nothing about the game. They saw only screenshots, were told not to read any file of the project, and played with real keys and mouse. (By their own account they kept to it, except that player 3 once listed the names of the newest screenshots.) The game paused while they looked and thought. Players 3 and 4 were asked to take the CONFIRM ending; the others chose freely.
After each player I fixed what had confused them, so the numbers are not from one version. Their logs are in \`docs/playtest/\`.

| Player | Ending | Commands | Play time without pauses | Time including looking and thinking | Docking / corridor / bay / hatch / greenhouse / cupola and choice (commands) |
|---|---|---|---|---|---|
${players.map(p => `| ${p.i} | ${p.end} | ${p.turns} | ${mmss(p.play)} | about ${p.wall} min | ${[p.dock, p.cor, p.bay, p.hatch, p.green, p.cup].join(' / ')} |`).join('\n')}

What each player got stuck on, and what changed:

- **1:** a dead black box in the cupola (now the air meter), a hatch wheel without visible progress, latches out of reach, an octagon stuck at the edge of the docking screen.
- **2:** the recorder was easy to float past, the hatch wheel turned against its own painted arrow, no goal in the greenhouse, rack labels in nonsense words.
- **3:** latches hard to hit, the second ending explained nothing, black walls behind a shelf (my own mistake, made an hour before).
- **4:** docking hints jumped ahead of the player, latch names swapped, engine burn not recognisable. After this I also added the water main, because the game had become short.
- **5:** a gap without guidance at the window, a tablet that needed a wide mouse movement, mushy padding round the window, and an ending that never showed the garden again.
- **6:** the water main hidden behind the window frame, no word on how exact the docking has to be, walls with streaks of reflected lamps, worn paint like pebbles, and a flight recorder that never mattered again.
- **7, the acceptance test:** title to credits on the hints alone. Two bugs in the pictures, fixed afterwards: an arm that ended in mid-air when the red wheel was taken from too far away, and a view pushed into the padding after the air meter. Those fixes are covered by the test runs above, but no fresh player has seen them.

**Known from their reports and not fixed:** harvest crates, cucumbers and flowers look crude up close; the CAPTURE and HARD DOCK lamps on the cockpit panel stay dark when the tug docks (the green screen does show it); G-03 can be missed when you fly over it; the drift of the tug dies out, so lining up takes several pushes.

## What these tests do not show

- No person has played it. The agents are a stand-in, and the length for a person is not known.
- Nobody has listened to it. Loudness of the recorded run: -21.3 LUFS, peak -1.2 dBFS.
- One computer, one browser: Apple M1 Pro with Chrome. No other hardware, no Safari, no Firefox, no real gamepad.
`;
fs.writeFileSync('PLAYTEST.md', md); console.log(md.length, 'characters', players);
