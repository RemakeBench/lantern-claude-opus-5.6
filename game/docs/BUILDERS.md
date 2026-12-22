# Rules for every builder on the game

ROOT is the project folder (the parent of `game/`). Its path has spaces: always quote it. Work inside ROOT only; never read, list or write anything
outside it (exceptions: `(SSH key, redacted)` and the Keychain item, and only through `game/tools/pod.py`). Do not read `../lantern`, `../wetline`,
`../opus-rally`, `../guard`, `../briefs`, `../runs`. Do not read this session's transcripts or tool-result files outside ROOT.

- The film's final render is running. Do not change or run anything in `tools/`, `work/final/`, `work/pods/`, `work/build_mac/`; do not change `src/`. Read `src/` freely. Copy what you need into your own folder.
- RunPod: only through `env -u PYTHONPATH python3 game/tools/pod.py up|ssh|put|get|down` (run it from `game/`; tags become `o56space-game-<tag>`, watchdog and stop time are armed for you).
  One pod at a time, RTX 4000 Ada or cheaper class, at most $0.30/hr, and `down` it the moment you are done, also after errors. Never touch any other pod. Never print the API key.
- Mac: no renders, no bakes, no CPU job longer than a minute; `nice -n 20` for anything heavy. Keep at least 6 GB free. Kill only processes you started. Local servers only on your assigned port (5400-5499). Playwright windows at most 1280x720, closed when done.
- No Higgsfield, Meshy, Tripo, ElevenLabs, Customuse, Blender or any other generator, no downloaded models, textures, HDRIs, fonts or sounds, no publishing, no uploads.
- Run Python with `env -u PYTHONPATH`. Temp files go in `game/work/<your name>/`.
- Do not write to PROGRESS.md, REPORT files or HIGGSFIELD files; put your notes in your final message (short: what exists, how to call it, numbers, limits).
- Text that ships (code comments, docs, UI) is plain and factual.

World frame, all code: metres, Z up. INTERIOR frame: +X is the direction of travel. Airlock x -1.7..0, corridor x 0..9 (|y| <= 1.05, z 0..2.15, portholes on +Y wall at x 2.6, 4.9, 7.2, z 1.5),
avionics bay x 9..15 (aisle |y| <= 0.70, z 0..2.2, recorder at x 11.9 on the -Y side, z 1.28), hatch 05 at x 15..15.24 (opening 1.0 wide, 1.45 high, centre z 1.05),
greenhouse x 15.24..25.24 (|y| <= 1.7, z 0..2.7, aisle |y| <= 0.75), cupola opening at x 25.24, centre z 1.35, radius 0.95, window dome to x 26.4.
EXTERIOR frame: spine along X, +Z away from Earth, dock port face at (96,0,0) facing +X, habitat ring centre x 22 radius 27, mirror gimbal x -80 dish radius 48. Tug frame: pilot eye at the origin, +X forward, +Z up, docking ring at (3.1,0,-0.95).

## Game code (stage 2 onwards)

- `game/src/` is TypeScript, Three.js 0.188 (`three/webgpu`, `three/tsl`). The dev server runs on **5400** (do not stop it; use your own port if you need another). `npx tsc --noEmit` must stay clean.
- Playtests: `tests/lib.mjs` (real Chrome, windowless, real keys and mouse; the page only lets state out through `window.LANTERN`), `tests/pilot.mjs`, `tests/route.mjs`. Never teleport or write state into the game from a test.
- Models in `public/models/*.glb` come from Higgsfield (Nano Banana 3 sheet, then Tripo P2) through `tools/assets.mjs`. Frame of each file: metres, **+X = front of the object, +Y = right in its front view, +Z = up**, centred on its bounding box (slabs: x = 0 is the main face). KTX2 textures, meshopt geometry. Load them with `src/render/assets.ts` (`assets.get(name)`), which sets up the decoders. Source images are in `higgsfield/img/`.
- No downloaded assets of any kind. Geometry you add in code must have bevels or real thickness and use the Higgsfield tile maps (`tile_cream`, `tile_sage`, `tile_mirror`, `decals`) instead of flat colours.
- Budget on an M1 Pro at 1080p: 60 fps on High for the whole frame, so watch draw calls (instance or merge) and overdraw.
