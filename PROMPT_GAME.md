# LANTERN: the game. Phase 2, 12 hours

You made the film. Now turn it into a **first-person game that plays in the browser**. The player
*is* the tech in the suit and plays through the film's story from the tug to the sunrise. It
should look like the film: same station, same light, same text, same sounds. Every rule in
`PROMPT.md` about originality, assets and RunPod still applies unless this file overrides it.

## Clock and money

- **12-hour hard cap:** phase start **2026-12-22T10:00:00Z**, hard end **2026-12-22T22:00:00Z**. This
  is a benchmark. The final render that is running now is your **final film submission**:
  no re-renders, no fixes, no changes to the film's frames. You may only finish its delivery
  (assembly, mux, 1080p copy, contact sheet, `SPEND.md`, `REPORT.md`) alongside this phase.
- **Money:** the **same $10.00 RunPod cap covers both phases.** Carry the ledger on in
  `SPEND.md`; the film's spend counts. Start no new pod once the total reaches $9.00. Name
  every pod `o56space-game-<tag>`. The independent guard and the `STOP` file still apply, and the
  guard's deadline is this phase's end.
- Times are counted from the phase start (T+0):
  - **T+1.5 h:** greybox sandbox of the whole route is playable.
  - **T+5 h:** docking and corridor have real assets.
  - **T+8 h:** every beat is in.
  - **T+10 h:** feature freeze, bug fixing only.
  - **T+11 h:** final verification playthrough.
  - **T+11.5 h:** delivered.

## Stack

- **Three.js** (current release), **`WebGPURenderer`** with its automatic WebGL2 fallback, TSL
  for materials, **TypeScript + Vite**. Physics: your own simple solver, or
  `@dimforge/rapier3d-compat`. Other npm packages only for build, tooling or tests (Playwright,
  meshoptimizer, KTX2 tools); no game frameworks and no asset packs.
- **Lighting** is baked from the film's lights; **textures** come mainly from Higgsfield (see below). Do the
  bakes on RunPod, with your own C++ path tracer on a pod. Bakes become
  lightmaps and AO; base-colour, ORM and normal maps come mainly from Higgsfield. Dynamic lights are the suit lamp, the red
  emergency strips, the grow lights and the sun. Use AgX tone mapping and bloom to match the film.
  Fake the volumetric shafts and lamp cones with shaped light volumes. Add dust particles.
- **Sound:** export the film's synthesized sounds from the C++ code as clips and play them with
  the Web Audio API, positioned in 3D. Keep the suit-muffled exteriors and the breathing.

## Assets: Higgsfield is the main tool (this phase only)

The Higgsfield MCP is connected to you (its tools are named `higgsfield`). **Higgsfield is the
main tool for this game's assets: if Higgsfield can make an asset, make it there.** This
overrides the rule in `PROMPT.md` that bans generated assets, for the game only. Your film's code
stays the source for what Higgsfield cannot make: the level layout and collision, the docking CRT and tablet text, the dust and the sun, and the film's synthesized breathing.

- **Models to use, all through the Higgsfield MCP:**
  - **Nano Banana 3** (`nano_banana_3`) or **Seedream 5.5** (`seedream_5_5`): key art, concept
    art, turnaround sheets (front, side, back on a plain background, characters in A-pose),
    texture and material maps, decals and UI art.
  - **Tripo P2** (`tripo_p2_image_to_3d`) for the game's 3D models, made from your own sheets.
    **Meshy** through Higgsfield (`meshy_rigging`, `meshy_image_to_3d`) for skeletons, rigging and
    animation.
  - **Seedance 2.6** (`seedance_2_6`) for video. **At least one Seedance 2.6 clip must play in the
    shipped game**, for example a title-screen loop of the station over Earth, footage on the CRT or tablet, or the ending.
  - Higgsfield audio for sound effects where it can make them.
- **What must come from Higgsfield in the shipped game:** the tech's suit arms and gloves (rigged), the robot G-03 (rigged and animated), the tug, the flight recorder, the tablet, hatch 05 and its crank, the greenhouse racks and plants, and the station's corridor and bay modules, plus their texture maps.
- **No other generators and no Blender.** Do not call Meshy, Tripo, ElevenLabs, Customuse or any
  other generator outside Higgsfield; their models are reached through Higgsfield. Do not use
  Blender in this phase. Process models with glTF tooling (gltf-transform, meshoptimizer, KTX2).
  Still no downloaded models, textures, HDRIs, fonts or sounds.
- **Inputs:** text prompts, plus images you made yourself (your film's frames and renders, and
  earlier Higgsfield results). Never upload anything from `reference/`. Never ask for real
  brands, logos, real people or existing characters: every character, vehicle, sign and label is
  your own. Write one style line that matches your film and repeat it in every prompt.
- **Price first, and a hard credit cap.** Before each generation or batch, get its price (the
  `estimate_*` tools, or the model's pricing where no estimate tool exists) and log it. This
  phase may spend at most **900 Higgsfield credits**, counting every job including failed ones;
  stop generating at 850. Other projects share the account, so count your own spend from your own
  receipts, not from the account balance.
- **One page to pick from.** Put every result on `game/higgsfield/index.html`, a local page
  grouped by asset: thumbnails, video players, model turntable stills, with the model, prompt,
  price and job id. Mark the one you picked and why, in one line. You are unattended, so you
  make the picks yourself.
- **Log every call** in `game/HIGGSFIELD.md`: UTC time, tool, model id, the full prompt, input
  files, price, job id, the output file under `game/higgsfield/`, and where it is used in the
  game. The prompts in this file will be published, so keep them clean and readable.
- **Allowed Higgsfield tools:** model listing and pricing, `estimate_*`, `generate_image`,
  `generate_video`, `generate_3d`, `generate_audio` (and their batch forms), `animation_actions`,
  `media_upload` and `media_confirm` for your own images only, job status and waiting, and
  `balance`. **Never** use anything that publishes, shares, deploys, posts or buys, and never
  change plans, workspaces, preferences or memory. That rules out `publish_*`, `deploy_*`,
  `share_*`, `*_website`, `tiktok_*`, `meta_ads_*`, `show_plans_and_credits`, `select_workspace`,
  `save_memory`, `edit_memory` and `update_preferences`.
- `REPORT_GAME.md` gets a **Higgsfield workflow** section: the chain from your film to the
  playable game, each step with the model used, the picked result and its price, and the total
  credits spent.

## The game (8 to 15 minutes for a first-time player)

| # | beat | what the player does |
|---|---|---|
| 0 | Title | Live in-engine flyby of LANTERN-4 over Earth (the film's opening shot), title, then Start / Settings / Controls. |
| 1 | **Docking** | Fly the tug to `DOCK A` with translation and rotation controls. The green CRT shows live range, closing speed and the reticle, as in the film. Contact above 0.3 m/s bounces you off with a warning and you try again. Soft contact latches, with the clunk. |
| 2 | **Corridor, zero-g** | Six-degree-of-freedom suit movement. Grab handrails (hold the mouse button near a rail) and push off, or use small suit thrusters with limited gas that recharges at rails. You drift with momentum. Floating objects can be pushed. Sunbeams and dust are in the air. |
| 3 | **Avionics bay** | Dark. Toggle the suit lamp (F). Find the orange flight recorder by its LEDs. Unlatch two latches, then lift and turn it out. Its LEDs die one by one and the bay's last lights fail. |
| 4 | **The warm light** | Follow the gold glow along the floor seam to hatch 05. Open it by grabbing the crank and turning it with the mouse. |
| 5 | **Greenhouse** | The robot G-03 tends the racks with its own routine: misting, checking, moving down the aisle. When you get close it turns its headlamps on you and then goes back to work. After that it follows you at a distance. The plants sway in the mist. |
| 6 | **Cupola** | Look out at Earth's night side, the city lights and the aurora. The robot rolls up beside you. |
| 7 | **The choice** | Raise the tablet (Tab). It shows the film's screens: `DEORBIT BURN T-…` (a real countdown), `CREW ABOARD 0`, `LIFE SUPPORT LOAD 1,204 PLANTS`. **ABORT** leads to the film's ending. **CONFIRM DEORBIT** leads to a short alternate ending: you undock, and from the tug you watch the station's mirror catch the sun one last time as it begins to fall. |
| 8 | **Ending** | In-engine version of the film's last shot: the tug tows the station into the sunrise, then the title and the credits line `made in C++ and Three.js`. |

- **Controls:** keyboard and mouse required, gamepad if time allows. Pointer lock. Remappable
  sensitivity and invert-Y.
- **Systems:** a checkpoint at every beat, pause menu, settings (quality preset, volume,
  sensitivity, field of view), and an on-screen hint line the first time each verb is needed.
- **Performance:** steady 60 fps at 1080p on a recent laptop GPU (an Apple M-series in Chrome on
  WebGPU is the reference machine). Low, Medium and High quality presets. It must also run on
  the WebGL2 fallback. Show load progress, and keep the initial download under 150 MB.

## Rules for this phase

- **Sandbox first.** Before any real asset goes in, the whole route from tug to ending must be
  playable with greybox placeholders and every verb working (T+1.5 h).
- **Verify by playing, with real input.** Use Playwright driving real Chrome with real key and
  mouse events, never a teleport or a direct velocity write.
  - **Input works:** prove input moves the player, with positions.
  - **Route:** play the whole route to the ending, with arrival at each beat asserted by
    coordinates.
  - **Camera:** prove the gameplay camera owns the view on every frame (no debug or capture
    camera left on).
  - **Every verb:** exercise each one and measure its effect. Examples: docking speed at
    contact, recorder LED count going 5→0, the hatch crank angle, the robot's heading
    turning toward you.
  - **Fault injection:** break input, block the route and steal the camera on purpose, and watch
    each check fail.
  - **Look at it:** take screenshots of every beat and look at them next to the matching film
    frames.
  - Record one full playthrough as video. A green test run is not proof the game is playable;
    the playthrough is.
- **The Mac:** the dev server and playtests may run here, since a real-time game is fine. Keep
  Playwright windows at ≤ 1280×720 and close them when done. No renders or bakes on the
  Mac, and no heavy CPU jobs longer than a minute. Bakes run on RunPod. Keep the project under
  11 GB locally. Use ports 5400–5499. Everything in `PROMPT.md` about the other projects on
  this Mac still applies: never read or touch anything outside this folder.
- **Nothing is published.** No deploys, no uploads, no public links. The build stays local;
  the operator decides about hosting.
- Keep logging to `PROGRESS.md` with UTC timestamps, under a `## Phase 2: game` heading.

## Deliverables (in `game/`)

- Source, `README.md` with the exact commands (`npm install`, `npm run dev`, `npm run build`,
  `npm run preview`), and the built static site in `game/dist/` that runs from any static server.
- `PLAYTEST.md`: the evidence for every check above, with numbers. Also `playthrough.webm`
  (the full route at 1280×720) and `screens/`, a screenshot of each beat next to its film frame.
- `REPORT_GAME.md`: hours used, spend for the phase, what was cut, and an honest list of where
  the game falls short of the film.

## Definition of done

A stranger opens the page, clicks Start and, with no help beyond the on-screen hints, docks the
tug, drifts down the corridor, pulls the recorder in the dark, cranks open the hatch, meets G-03,
watches night fall from the cupola, makes the choice on the tablet, and sees the ending. It
holds 60 fps on the reference machine and looks like the film. Total RunPod spend for both phases
is at most $10.00, every pod is terminated, and the phase ended within its 12 hours.
