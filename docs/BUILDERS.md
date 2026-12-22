# Asset builder brief

You are modelling assets in C++ for LANTERN, a photoreal path-traced 4K short. Read `PROMPT.md` ("The story", "Beat sheet", "Look and
quality bar"), look at every image in `reference/` (quality bar only: never copy its designs, names or text), then read these headers in full:
`src/assets/modules.h` (the contract: frames, dimensions, function names, instance names), `src/core/mesh.h` (Pen: box, plate with
holes, lathe, sweep, tube, patch, text, sdfMesh), `src/core/kit.h` (ready parts: bolts, handrails, vents, switches, connectors, looms,
placards, latches...), `src/core/mats.h` (materials) and `src/core/scene.h`. `src/assets/kit_demo.cpp` shows usage.

## Rules
- Stay inside this project folder. Never read `../` anything. No downloads. No GPU pods: that is the lead's job.
- Only create/edit the files you own (named in your task). Never edit core, kit, modules.h, render, film, CMake or others' assets.
  Need a helper? Put it in your own file as `static`. Found a core bug? Work around it and report it in your final message.
- C++20, no external libraries, deterministic (use `Rng`, `hashf`), no time/rand(). Keep build time of your set under ~5 s.
- Mac limits: previews at most 320x180, 4 spp (what `tools/view.sh` does by default). Never render bigger. Never use all cores.
- Build + preview: `tools/view.sh <you> "<your globs>" asset <name> --view az,el[,dist]:az,el... [--target x,y,z] [--eye x,y,z] [--fov f] [--zoom k]
  [--clay] [--dark] -o work/<you>/x.png`. az=-90 looks from -Y towards +Y. `--zoom .2` moves in close: use many tight views, 320x180 hides detail.
  `--eye x,y,z --target x,y,z --fov 65` puts the camera inside a module. `--ownlights` uses your scene's own lights. Tile with
  `tools/sheet.sh out.png 3 a.png b.png ...`, then Read the sheet. Always look at `--clay` first, then colour.
- Register every asset family as its own viewable asset with `REGISTER_ASSET("area/family", fn)` plus one assembled view.
- Glass, ink/decal and water triangles may live in the same mesh as everything else (they are split automatically).

## Quality bar (a strict independent reviewer will inspect each family close up, clay first)
- Model what the object IS, from its functional parts: how is it made, mounted, opened, powered, serviced? If a part would exist because the
  thing works, model it: hinge knuckles, latch hooks, gasket, fastener rows, cable that goes from A to B through clips and ends in a connector,
  bracket that carries load, drain hole, label where someone needs it.
- Real thickness and bevelled edges everywhere. No naked boxes, cylinders or flat walls: break surfaces into panels with gaps, seams, frames,
  recesses, ribs. Nothing floating, nothing intersecting carelessly, no gaps where light would leak, no z-fighting (keep >= 0.5 mm).
- Hierarchy: large readable forms first, then secondary structure, then small detail concentrated at functional spots, with calm areas between.
  Not uniform greeble noise. Vary repeated units (missing screw, a blanked slot, a different label, a replaced panel in another colour, a taped repair).
- Curves must look curved: enough segments that no facets show when the object fills a 4K frame. Organic forms use sdfMesh or dense patches.
- Wear is in the shaders (edge attribute, noise, traced cavity dirt): choose materials well; add modelled wear where it matters (dents, frayed tape,
  bent tab, missing cover). `Inst::seed` decorrelates copies.
- Text: real words and numbers that fit the story (LANTERN-4, DOCK A, TUG 9, decommissioned power station with a greenhouse). No gibberish.
- Budget: hero set up to ~3M unique triangles; instance repeated units (`sc.add` the same mesh many times with different seed/tint).
- Lights: for things that glow, use the M_LED_*/M_LAMP_* materials as separate instances if the film must control them (Inst::emit). Do not add
  `sc.*Light()` in your build functions unless your task says so; report where practical lights sit (position, size, direction, colour).

## Method
1. Plan the parts list on paper (in your head), 2. build big forms, look in clay, 3. add functional detail family by family, look close,
4. colour/labels, look again from the film's viewpoint described in your task, 5. list the three weakest things and fix them, repeat until you
would defend every close-up next to the reference frames. You have about 75 minutes of wall-clock; commit working states early (the lead
integrates your files continuously, so the tree must always compile).

## Deliver
- Your source files, compiling cleanly.
- `docs/index/<area>.md`: one table row per asset family: `| family | registered asset name(s) | what it is, key parts | triangles |`.
- Final message (short): functions implemented, instance names, positions/sizes of practical lights, known weaknesses, core bugs found.
