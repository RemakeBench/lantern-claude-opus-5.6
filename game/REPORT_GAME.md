# LANTERN, the game: report

**It is finished and playable from the title screen to both endings.** The build is in `dist/` and runs from any static server. Nothing was published.

| | |
|---|---|
| Time | 9 h 47 min of the 12 hours (22 Dec, 10:00Z to 19:47Z) |
| Higgsfield | 838.00 of 900 credits, 69 calls (stop line 850) |
| RunPod, this phase | $0.26 in 22 short pods: Earth maps, tests of the light baker, the light bakes of the level |
| RunPod, film and game together | $8.56 of $10.00, every pod terminated |
| Frame rate, 1920x1080, High, frame cap off | lowest in the greenhouse on an Apple M1 Pro: 118 fps on WebGPU and 110 on WebGL 2 with the machine quiet, 97 and 82 while other programs used 37 and 52 % of the graphics chip |
| Download before the title screen | 73 MB (limit 150) |
| First-time players | seven AI agents, all reached an ending; the last three without opening the in-game Controls page |

Evidence for every check is in `PLAYTEST.md`. `playthrough.webm` is one full run with sound. `screens/` has each beat next to its film frame.

## What was built

All nine beats of the brief are in: title flyby, docking, zero-g corridor, avionics bay, hatch 05, greenhouse with G-03, cupola, the choice, and both endings.
Checkpoints, pause menu, settings, hints and three quality presets work. So does a gamepad, though that was only tested with a simulated one.

- **Same picture as the film.** The game works in the film's light units, with the film's exposure for each room and the film's own camera response. Room by room I compared brightness and colour with the film frames and adjusted until they were close.
- **Baked light from the film's renderer.** The station's light is path traced by my C++ and OptiX code on a rented GPU, then stored as light maps. Sun, suit lamp, robot lamps and shadows are live.
- **Things the film does not have:** G-03's sprayer runs dry, it leads you to the water main and you open it; an air meter that shows the plants make the air; tapping G-03 so that it looks up at you; the second ending; and a last look at the garden after the tow has begun.
- **Seven rounds with first-time players** shaped the game more than anything else. Each played without help, and I then fixed what had confused them: the order of the docking hints, how to find and unlatch the recorder, the direction of the hatch wheel, where the water main is, and endings that said too little.

## Higgsfield workflow

How the film became game assets. Every model below was called through the Higgsfield MCP. All prompts, prices and job ids are in `HIGGSFIELD.md`; every result, with my pick and the reason, is on `higgsfield/index.html`.

1. **Film to reference.** I rendered boards and single views from my own film and uploaded those. Nothing from `reference/` was uploaded.
2. **Reference to sheet, with Nano Banana 3** (`nano_banana_3`, 40 calls, 37.50 credits). One clean view per object on a plain background, always with the same style line. Slanted views gave models with holes, so flat things (walls, racks, tablet, hatch) were asked for again straight from the front. The same model made three surface tiles, the leaves and the sign sheet.
3. **Sheet to model, with Tripo P2** (`tripo_p2_image_to_3d`, 21 calls, 732 credits). This is 87 % of the spend.
4. **Model to game model, with my own tools.** `tools/assets.mjs` cuts, reduces and compresses each model. For flat things it projects the sharp front view onto the model, which brought back detail the model's own texture had lost.
5. **Skeleton, with Meshy** (`meshy_rigging`, 1 call, 5 credits). The joints it placed sat inside the chest. I kept its bone names and measured joints, finger bones and weights again with my own tool.
6. **Video, with Seedance 2.6** (`seedance_2_6`, 1 call, 56 credits). Eight seconds of G-03 driving through the greenhouse. It plays on the monitor beside hatch 05, so attentive players see the robot before they meet it.
7. **Sound, with Mirelo** (`mirelo_text_to_audio`, 6 calls, 7.50 credits). Four were used: room tone, mist, robot tracks, hatch. Two had no clear hit and were rejected. The other 90 clips come from the film's own synthesis.

| Asset in the game | Picked results | Credits for the asset, all tries |
|---|---|---|
| Suit arms and body | `suit_a.png`, `suit_raw.glb`, `suit_rigged_raw.glb` | 45.75 |
| G-03 | `robot_body_a.png`, `robot_arm_a.png`, `robot_body_raw.glb`, `robot_arm_raw.glb` | 73.25 |
| Tug, outside | `tug_a.png`, `tug_raw.glb` | 37.75 |
| Tug cockpit console | `console_a.png`, `console_raw.glb` | 35.50 |
| Dock A | `dock_a.png`, `dock_raw.glb` | 37.75 |
| Flight recorder | `recorder_b.png`, `recorder_raw.glb` | 35.50 |
| Tablet | `tablet_front.png`, `tablet_raw.glb` | 35.50 |
| Hatch 05 and its wheel | `hatch_door_front.png`, `hatch_door_raw.glb`, `handwheel_raw.glb` | 74.50 |
| Avionics racks | `avionics_front.png`, `avionics_raw.glb` | 36.75 |
| Greenhouse racks | `plant_rack_a.png`, `plant_rack_raw.glb` | 34.75 |
| Plants | `lettuce_raw.glb` and four leaf pictures | 38.50 |
| Corridor modules and nets | `wall`, `wall_port`, `deck`, `ceiling`, `net`: front view and model each | 181.75 |
| Cupola ring | none: used for most of the day, replaced at the end by a collar in code | 34.75 |
| Station core and ring | `core_module_raw.glb`, `ring_module_raw.glb` | 69.50 |
| Surface tiles and signs | three tiles, one sign sheet | 3.00 |
| Greenhouse camera clip | `gh_cam.mp4` | 56.00 |
| Sound effects | four of six | 7.50 |
| **Total** | **69 calls** | **838.00** |

One call failed with a server error (the first flight recorder picture) and is counted.

## What was cut, and what is not from Higgsfield

- **Built in my own code** because the budget went to the parts above: truss, mirror facets, solar wings, cables, control sticks, the cupola with its cushioned collar, greenhouse shelves and gutters, floating objects, the drifting wall panel, tool board, air meter, water main. The Earth uses the film's own maps.
- **Only lettuce is a generated plant model.** The other plants are leaf pictures from Nano Banana 3 on stems and leaves I grow in code.
- **Lettering repaired.** The image model wrote nonsense words on many panels. `tools/retouch.mjs` paints 135 labels on the racks and wall panels again with real words in the film's lettering.
- **Not made:** remappable keys (sensitivity, field of view and inverted look are there) and a mobile version.

## A test that lied

For most of the day every run reported "recorder lights 5 to 0", and it was true only for the game's counter. On screen nothing went out: my lamps sat about 2 cm behind the front of the case, where the model has painted lights of its own.
Five players and every green test run missed it; I found it at 16:35Z by zooming into a screenshot. The route test now also counts green pixels in the picture, and the old bug is one of the faults it must catch.
Most other checks still read the game's state, so something similar could be left.

## Where it falls short of the film

- **Plants cast no shadows on each other**, only soft darkening, so the greenhouse is flatter than in the film. Up close, leaves are flat cards, and plants change to a simpler version about 2.6 m away.
- **The corridor is another corridor.** Same colours, lettering, rails, nets and sunbeams, but it is made of repeated modules. The film's is richer and has more equipment on its walls.
- **Late additions are lit more simply.** The cushioned collar, the water main, the tool board, the drifting panel and other things added after 13:30Z take the average light of their room, without baked shadows.
- **Fruit is simple up close:** cucumbers show facets, flowers are flat, the harvest crates look like toys.
- **Small gaps in the cockpit:** the CAPTURE and HARD DOCK lamps on the panel stay dark after docking; only the green screen shows it.
- **The dock and the tug lose detail up close.** Small labels on the dock's model and on the glove are garbled, and the tug's engine bells look like wire cages.
- **Wide shots of the station** have coarse shadows, and the finest lattice still shimmers a little.
- **Your body has no collision** below the chest, so your legs can pass through things. The fingers do not close fully round the hatch wheel.
- **I cannot hear.** The sound mix was checked by measuring loudness and timing only.
- **The first-time players were AI agents**, not people. They saw only screenshots, used real key and mouse input, and could think while the game was paused. A person will find other problems.
- **It may be short.** The brief asks for 8 to 15 minutes. My seven players needed 4 to 9 minutes of pure play time, or 6 to 16 minutes with looking and thinking, and the later ones were at the short end. How long a person takes is not known.
- **Tested on one machine**, this Apple M-series Mac, in Chrome. Safari, Edge, Windows and other graphics chips are untested.
