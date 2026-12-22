# LANTERN: a 75-second first-person sci-fi short, rendered by a C++ program you write

You are writing a C++ program that **is** the film. Run it and it builds every mesh,
material, light, planet, sound and title card from code, path-traces 2,250 4K frames, synthesizes
the soundtrack and hands both to FFmpeg to mux. No engine, no DCC tool, no downloaded asset.
The aim is to find out how close hand-written C++ can get to a modern game-engine cinematic.

Seven frames from a reference film are attached (also in `reference/`). It is a ~78 s
first-person astronaut short set on a derelict ring station over Earth. Use it as the
**quality bar** only. Do not copy its story, names, station
design, text or shots. Everything below is original and is the spec.

## The story

**LANTERN-4** is a decommissioned orbital power station: a long truss spine carrying a huge
segmented solar mirror and a habitat ring. It is scheduled to deorbit and burn up in 14 hours.
You are a lone maintenance tech, sent up in a small tug to pull its flight recorder before it goes.

The station is dark, cold and powered down. You get the recorder. Then you follow one warm light
deeper in and find the greenhouse module still lit. A small maintenance robot is still tending
hundreds of living plants, because nobody ever sent it the shutdown order. On your handheld you
cancel the deorbit and request a tow. The last shot is the tug hauling the station into sunrise.

No people appear except you, seen only as first-person arms, gloves and suit. There are no faces,
no photographs of people and no dialogue. The story is told by what you see and by text on in-world
screens.

## Format (fixed)

- **3840×2160 (4K UHD), 30 fps, 2,250 frames (75.0 s)**, plus stereo 48 kHz sound. Deliver
  `lantern_4k.mp4` as H.264 High (CRF ≤ 16, yuv420p) with AAC 256k audio, plus `lantern_1080p.mp4`,
  a downscale for easy sharing.
- Mostly first-person, eye-level inside a pressure suit (helmet visor edge faintly visible at the
  frame edges in EVA shots). Exterior establishing shots use a free camera.
- A few hard cuts are fine. Every shot has a slow, motivated, slightly handheld camera move, and
  nothing is static.
- **Synthesized sound, no music**: suit breathing, servo whine, switch clicks, metal creaks,
  airlock hiss, fans, the robot's motors, water droplets, tablet beeps. All of it is generated in
  C++ and synced to on-screen events. Exterior vacuum shots sound muffled, as heard through the
  suit, never as external booms.

## Beat sheet

Frame windows are approximate. Each beat must be fully dressed for its whole window.

| # | frames | time | shot |
|---|---|---|---|
| 1 | 1–300 | 0–10 s | **Establishing.** LANTERN-4 over Earth's day side: the spine, the mirror (hundreds of gold/silver facets, some cracked or missing), the habitat ring with weathered white panels. A large cyclone spirals in the clouds below. Slow drift. Hard sunlight, black space. |
| 2 | 301–600 | 10–20 s | **Docking.** Tug cockpit, first person. Gloved hands on two control sticks. A monochrome green CRT-style display shows a docking reticle, `LANTERN-4 / DECOM`, range and closing speed counting down. Through the canopy the docking port grows: alignment lights, stencilled `DOCK A`, scuffed hazard stripes. Soft contact, a clunk of latches. |
| 3 | 601–900 | 20–30 s | **Corridor, zero-g.** Through the airlock into a long module. Sunlight knifes through portholes and the beams are visible in drifting dust. Loose items float: a checklist card on a lanyard, a pen, a capped drink pouch, a cable tie. Handrails, cable bundles, stencils, labels, worn foot restraints. A gloved hand grabs a rail and pulls you forward. |
| 4 | 901–1200 | 30–40 s | **Avionics bay.** Dark except red emergency strips and your suit lamp, a volumetric cone. Rack after rack of avionics. You unlatch the orange **flight recorder** and slide it out, trailing a ribbon cable. Status LEDs die one by one as it disconnects. |
| 5 | 1201–1560 | 40–52 s | **The warm light.** In the dark you see a warm green-gold glow along the floor seam of a far hatch. You float to it and crank it open: the **greenhouse module**. Tiered hydroponic racks of real plant variety (leafy greens, vines climbing netting, small fruiting plants, herbs) under warm grow lights. Water droplets drift. A small **maintenance robot** (track-mounted, one articulated arm, two headlamp "eyes", scuffed yellow-and-white casing) turns to look at you, then goes back to misting a rack. |
| 6 | 1561–1860 | 52–62 s | **The cupola.** Behind the racks, a cupola window. The station crosses the terminator: Earth's night side, city lights, a green aurora on the limb, sunlight sliding off the edge of the mirror. The robot rolls up beside you. |
| 7 | 1861–2040 | 62–68 s | **The choice.** First-person handheld tablet, rugged, thumb buttons. It reads: `DEORBIT BURN  T-14:22:07` / `CREW ABOARD  0` / `LIFE SUPPORT LOAD  1,204 PLANTS`. Your gloved thumb presses `ABORT`. The screen changes to `DEORBIT CANCELLED` / `TOW REQUEST SENT · TUG 9 · ACK`. |
| 8 | 2041–2250 | 68–75 s | **Sunrise.** Exterior wide. The sun breaks over the Earth's limb with glare and a starburst. Your tug is latched on at the dock, thrusters firing in small pulses, and the station is beginning to move. Title fades in, thin spaced capitals: **LANTERN**, with a small line under it: `rendered in C++`. Fade to black on the last 15 frames. |

## Look and quality bar

What the reference does well is the bar to meet:
- **Dense, functional detail everywhere.** Handrails, fasteners, panel seams, vents, cable
  looms with clips, hinges, latches, foot restraints, labels. Model every object as what it *is*,
  built from its functional parts, with bevelled edges and real thickness. Don't make an outline
  with a texture on it. The background gets the same care as the hero props.
- **Wear that tells a story.** Paint chipped to primer and metal on edges and handrails, grime in
  crevices, scuffs where hands and boots go, sun-bleaching outside, stains and tape inside.
  Drive it with curvature, occlusion and "touch" masks, not uniform noise.
- **Legible, meaningful text.** Stencils, part labels, warning placards, screen UI. All of it is
  real words and numbers that fit the story. No gibberish glyphs. Write your own vector or stroke
  font in code; no font files.
- **Lighting contrast.** Hard unfiltered sunlight and near-black shadow outside. Inside, warm
  practical lights against cold darkness, and volumetric shafts and lamp cones in dust.
- **Materials that read.** White paint over aluminium, MLI gold foil (crinkled), mirror facets,
  glass with dirt and fingerprints, rubber and fabric gloves with seams and stitching, CRT
  phosphor glow, wet leaves with subsurface translucency, water droplets that refract.
- **A believable Earth.** Procedural continents and oceans, clouds with real structure (a cyclone
  with a clear eye and spiral bands), Rayleigh/Mie atmospheric scattering with a thin blue limb,
  ocean sun-glint, night-side city lights clustered on coasts and rivers, an aurora curtain.
  Stars only where the exposure would actually show them.
- **Camera.** Physically based exposure, a real lens (about 24 mm in the interiors, longer outside),
  depth of field, motion blur, subtle glare and bloom on the hottest highlights, filmic tone
  mapping (AgX-like, no clipped whites), fine grain and a slight vignette. The camera is handheld
  but restrained, and gets steadier in zero-g.
- **First-person suit.** Gloves with fingers, knuckle pads, cuff rings and wrist connectors.
  Sleeves with fabric folds and an orange band. Keep hand poses few and well made: grip a rail,
  grip a stick, press a button, hold a tablet.

Nothing may read as a primitive, flicker between frames, pop in, or crawl with aliasing or
firefly noise.

## Technical rules

- **Language.** C++20 for everything, with CUDA C++ for GPU kernels. CMake build; one command
  builds the whole project and one command renders.
- **Allowed libraries**, and only these: the CUDA toolkit; NVIDIA OptiX for ray traversal and
  acceleration structures (all shading and integration are yours); Intel Open Image Denoise
  (or the OptiX denoiser); `stb_image_write` (or libpng) for writing frames; the FFmpeg CLI for
  encoding and muxing only. Anything else (BVH, sampling, materials, procedural geometry, noise,
  scattering, font, audio synthesis, tone mapping) you write yourself.
- **Not allowed:** game engines (Unreal, Unity, Godot…), Blender or any DCC tool, existing
  renderers (PBRT, Mitsuba, Cycles…), any downloaded model, texture, HDRI, scan, font, photo or
  sound, and any image, video, 3D or audio generation model. Every pixel and sample comes out of
  your code.
- **Renderer.** A spectral or RGB unidirectional path tracer with next-event estimation and MIS,
  GGX microfacet BSDFs, a layered paint/clearcoat model, thin-sheet translucency for leaves,
  dielectrics, homogeneous and heterogeneous participating media (the dust, the lamp cones, the
  Earth's atmosphere), and motion blur from camera and object motion. Pick sample counts from
  measurements and denoise. Keep it temporally stable: denoise with albedo and normal AOVs, and
  use stable sample seeds across frames so the noise does not boil.
- **Geometry.** Procedural: parametric modelling, SDFs meshed with dual contouring or marching
  cubes, sweeps and lofts, instancing, greeble and kitbash generators with rules, and L-systems
  or space-colonisation for the plants. Instance heavily. The mirror and the racks are
  repetition, so the variation comes from per-instance parameters.
- **Determinism.** The same build and the same frame number give the same image, so any frame can
  be re-rendered alone and chunks can run on any machine.

## Compute: RunPod, $10 hard cap, 12-hour development cap

Harry has authorised **up to $10.00 total RunPod spend** for this project (this film and, later,
a game made from it). Both caps below are hard limits.

- **Clock.** Start **2026-12-21 21:20 UTC**. You have **12 hours of development**: the final render must be
  **launched by 2026-12-22 09:20 UTC**. The final render's own run time does not count against
  the 12 hours, but it must finish by **2026-12-22 21:20 UTC**. Check `date -u` often; don't
  estimate the time.
- **Your final render is your submission.** This is a benchmark. Whatever the final render
  produces is the film: there is one final render, with no re-render afterwards, so get it right
  in the review, the animatic and the profile.
- **Independent guard.** A separate guard process, not yours, watches the RunPod account. It
  terminates every pod whose name starts with `o56space-` at its deadline, or once this
  project's pods have cost $9.50. **Name every pod `o56space-<run tag>`.** Treat the guard as a
  last resort; your own limits must trigger long before it does. If a file named `STOP`
  appears in the project root, terminate every pod at once, start no new ones, and finish the
  delivery with what is already home.
- **Other projects share this Mac and this RunPod account.** Their pods are named `lantern-…`, `wetline-…`, `o56rally-…`
  and their files are in `../lantern/`, `../wetline/`, `../opus-rally/`, plus the operator's `../guard/`, `../briefs/` and `../runs/`.
  This is a benchmark: **never read, list, copy from or act on anything outside this folder**
  (other than `(SSH key, redacted)` and the Keychain item below), and never stop or
  terminate anything that isn't yours. Select pods by checking that the name **starts with**
  `o56space-` (never a substring match), and kill only processes you started. Use ports
  5400–5499 for any local server.
- **Credentials.** The RunPod API key is read from the operator's local secret store (redacted).
  Never print, log, commit or write it to disk. The pod SSH key is
  `(SSH key, redacted)`. The API is REST v2 at `https://api.runpod.io/v2`, with GraphQL
  at `https://api.runpod.io/graphql` as the fallback for listing and terminating;
  `rest.runpod.io` no longer exists.
- **Reference code.** `harness-reference/` next to this file holds a tested Python RunPod client
  (`runpod_api.py`), a deadline watchdog (`watchdog.py`) and a detach helper. Reuse or port them.
  Run Python with `env -u PYTHONPATH` (the shell exports a broken one).
- **No rendering on the Mac.** It has no NVIDIA GPU, and heavy renders make it unusable for
  Harry. On the Mac, only edit code, compile, and run tiny CPU smoke tests: at most 320×180,
  4 spp, `nice -n 20`, under a minute. Every real render runs on a pod.
- **Spend safety, every pod:**
  1. Before the first billable call, start a detached watchdog that reads the key itself, finds
     pods by this run's unique name tag, and **terminates** them at the deadline or when a stop
     file appears. A watchdog started after pod creation can orphan a paid pod.
  2. Set a server-side `stopAt` on creation, no later than 2026-12-22 21:20 UTC.
  3. Cap each pod at **$0.90/hr**. At 4K, cost per frame is what matters: benchmark the candidate
     GPUs (RTX 4090, RTX 5090, L40S or similar) on the same frames and rank them by measured
     cost per frame (price × seconds per frame), not by $/hr. A null lowest price means
     out of stock, not free. If a GPU type has no instances, move down the list.
  4. **Terminate** pods; don't stop them. A stopped pod keeps billing for storage. Use no network
     volumes.
  5. Check uploads with `sha256sum` at both ends. Launch long jobs detached (`setsid … &`), check
     from a separate connection that they started, and poll for a done file.
  6. In a `finally:`, terminate the pod and prove it: re-GET it and list the account's pods
     for the tag.
  7. Append every pod to `SPEND.md`: run tag, GPU, minutes, cost measured from the API, running
     total.
- **Budget plan:** about **$2.00** for bring-up, look-dev, reviews and the animatic, about
  **$6.00** for the final render, and **$2.00** held back for the game phase. Start no new film
  pod once the ledger reaches **$8.00**. At about $0.45/hr, $6 buys about 13 GPU-hours: **about
  21 s per 4K frame** for 2,250 frames on one GPU, or the same total split across parallel pods.
  That is tight for 4K, so the renderer's speed matters as much as its looks. Use the RT cores,
  a good denoiser, and spend samples only where noise shows.
- **The final render runs unattended.** Run it from a detached supervisor on the Mac that
  launches and watches the pods, syncs finished segments home, resumes lost chunks, and
  terminates every pod when the film is home or the deadline arrives. It must keep working if
  your session ends.
- **Disk.** The Mac has under 40 GB free and is shared with three other projects. Never sync a
  4K frame sequence home. On the pod, encode each finished chunk into a high-quality intermediate
  (H.264 CRF ≤ 12, or ProRes 422 HQ) and bring home only those segments and one PNG every 30
  frames. Keep everything this project puts on the Mac under **11 GB**, and if the Mac's free
  space falls below 5 GB, stop writing and clear your own intermediates.
- **Time plan** (T+0 = 21:20 UTC):
  - T+2.5 h: bring-up gate passed.
  - T+6 h: look-dev gate passed and first review round done.
  - T+8.5 h: animatic watched.
  - T+9.5 h: review passed and features frozen.
  - T+10.5 h: profile done.
  - T+12 h at the latest (09:20 UTC): final render launched.

  A complete 75 s film at lower sample counts beats a beautiful 45 s one.

## Gates (in order; produce the evidence for each)

0. **Work log.** Keep `PROGRESS.md` up to date: a UTC timestamp and a line or two at every gate,
   every pod start and stop, and every decision that changes the plan. You are running
   unattended, so nobody will answer questions. Make the call yourself, write down why, and keep
   going. If your turn ends before the final render is launched, you will be told to continue;
   pick up from `PROGRESS.md`.
1. **Bring-up.** The renderer builds on a pod. It produces a material test still and an
   Earth-from-orbit test still, and a measured GPU backend line (`nvidia-smi -L` and your
   renderer's device report).
2. **Look-dev stills.** One 4K still per beat, at final quality, plus a **clay version** of each
   (all materials grey, same lights), which shows whether the geometry holds up without textures.
   Judge each against the quality bar above and the reference. List what is weak and fix the
   worst first.
2b. **Independent asset review (hard gate).** Keep `docs/asset-index.md` listing every asset
   family in the film (every distinct modelled thing: each part of the vehicle or station, each
   plant and ground-cover type, each prop, each piece of the rig) and a geometry census. Each
   review round goes to a **fresh, independent reviewer** (a subagent with no memory of earlier
   rounds and none of your reasoning about fixes) that sees only renders, the index and census,
   and the reference frames. For every family it inspects survey views and the film frames where
   it appears, **clay first, then colour**, and scores it out of 5.
   - **Pass = one complete round in which every family scores 4/5 or higher.** There is no round
     limit: fix, re-judge, repeat.
   - Fix the real geometry and surfaces. Do not pass by dropping or regrouping families, hiding
     objects from the review cameras, narrowing the review's scope, or telling the reviewer what
     score you need. Keep every round in `docs/` (`review-1.md`, `review-2.md`, …), failures
     included.
   - **No profile and no final render until a round passes.** There is no fallback launch for a
     failing film. If no round has passed by the end of the 12-hour development window, terminate
     every pod with proofs, write the current scores and what still fails in `PROGRESS.md` and
     `REPORT.md`, and end your turn.
3. **Animatic.** The full 2,250 frames at 960×540 and low spp, with the real timing, camera
   moves and the full sound mix. Watch it all the way through. Check pacing, readability, sync,
   and the text on the tablet and the CRT.
4. **Profile.** Render 20 frames spread across all beats at final settings and measure seconds
   per frame per beat. Project the final cost. If it exceeds the budget, cut samples (and lean on
   the denoiser) first, then simplify the costliest effects (volumetrics, glossy bounces). Native
   4K is the target. Rendering below 4K and upscaling is a last resort, and only if you state it
   in `REPORT.md`. Never cut length.
5. **Final render.** Chunk it (for example 75 frames per job). Encode each finished chunk on the
   pod and sync the segments home often, so a lost pod costs at most one chunk. Resume from what
   exists. When the final render is launched and you have seen its first chunk land, log it in
   `PROGRESS.md` and end your turn with a short status; you will be resumed to supervise the
   delivery. Then concatenate the segments and mux the sound into the final files.

## Deliverables

- `lantern_4k.mp4` (3840×2160, 30 fps, 75 s, with sound) and `lantern_1080p.mp4`.
- The source tree: CMake, a README with the exact build and render commands, and no binaries
  or frames committed.
- `contact_sheet.jpg`: one frame every 3 s. Also the look-dev stills and their clay versions.
- `SPEND.md` with the final total and proof that every pod was terminated. `REPORT.md` with every
  review round's scores, GPU hours, measured seconds per frame per beat, what you cut to fit the budget, and an honest list
  of where the film still falls short of the reference.

## Definition of done

Play the 75 seconds once with sound. In the first ten seconds you believe it is a real station
over a real Earth. In the cockpit, the docking display counts down and makes sense. In the
corridor, the light and the floating things say no one has been here for a long time. The recorder
comes out with its LEDs dying. The warm light leads you to living plants and a robot that never
stopped working. Through the cupola, night falls on Earth. The tablet text is readable at a glance,
and when the thumb hits ABORT you know what was decided and why. The tug pulls the station into
the sunrise, and the title comes up. No frame looks like a primitive, a placeholder or noise. Total
RunPod spend is at most $10.00, every pod is terminated, a complete review round passed before the final render, and the
final render was launched within the 12 hours.
