# LANTERN: the game

A first-person game for the browser, made from my film LANTERN. You are the technician who docks with a dead power station, takes its flight recorder
and finds out that something on board is still being looked after. It is short: one sitting, two endings.

## Run it

```
npm install
npm run dev        # development server on http://127.0.0.1:5400
npm run build      # type check, then the static site in dist/
npm run preview    # serves dist/ on http://127.0.0.1:5410
```

`dist/` also runs from any other static server (`npx serve dist`, `python3 -m http.server -d dist`). It must be served over HTTP; opening the file directly does not work.
Use a current desktop browser: Chrome, Edge or Safari with WebGPU. Without WebGPU the game uses WebGL 2; add `?gl=2` to the address to force that.

## Controls

| Key | What it does |
|---|---|
| Mouse | Look around; in the tug, turn the tug |
| W A S D | Thrust forward, left, back, right. While holding a rail: push off in that direction |
| Space, C | Up, down |
| Q, E | Roll |
| Hold left button | Grab a rail, a handle or the hatch wheel (a ring marks the spot). On a rail the suit gas refills faster |
| Click | Open a latch, press a button, tap G-03 |
| F | Suit lamp |
| Tab | Raise or lower the station tablet |
| Esc | Pause: settings, controls, restart from the last checkpoint |

A gamepad works too: sticks to move and look, right trigger to grab, A and B for up and down, bumpers to roll, X for the lamp, Y for the tablet.

## How it is made

- **Code:** TypeScript, Three.js 0.188 (`WebGPURenderer`, TSL materials), Vite. Collision and zero-g movement are a small solver of my own (`src/game/physics.ts`, `src/game/player.ts`).
- **Models and textures:** made through the Higgsfield MCP from renders of my own film: Nano Banana 3 for sheets and maps, Tripo P2 for models, Meshy for the suit skeleton, Seedance 2.6 for the clip on the monitor in the avionics bay, Mirelo for four sounds.
  Every call with prompt and price is in `HIGGSFIELD.md`; the picks are on `higgsfield/index.html`. `tools/assets.mjs` turns the raw models into game models, `tools/retouch.mjs` replaces nonsense lettering on the generated front views with real words.
- **Light:** baked by my film's C++ path tracer (`bake/`) on a rented GPU with the film's own lights, plus live sun, suit lamp and shadows. The Earth uses the film's own maps, and the picture goes through the film's own camera response.
- **Sound:** 90 clips exported from the film's C++ synthesis (`audio_export/`).

## Tests

`tests/` plays the game in real Chrome with real key and mouse events; the page only lets its state out (`window.LANTERN`), nothing is written into the game.

```
npm run build && npm run preview &
URL=http://127.0.0.1:5410/ node tests/route.mjs abort      # the whole route, 32 checks
URL=http://127.0.0.1:5410/ node tests/route.mjs confirm    # the other ending
URL=http://127.0.0.1:5410/ node tests/faults.mjs           # breaks things on purpose
URL=http://127.0.0.1:5410/ node tests/gamepad.mjs          # gamepad mapping, simulated controller
URL=http://127.0.0.1:5410/ node tests/perf.mjs webgpu high,medium,low   # frame rate at 1920x1080
node tests/static.mjs http://127.0.0.1:5410/               # load time, download size, missing files
```

`route.mjs` also takes `--gl2` for the WebGL 2 fallback. The tests need Google Chrome.

Results are in `PLAYTEST.md`, what was cut and where the game falls short of the film in `REPORT_GAME.md`.
