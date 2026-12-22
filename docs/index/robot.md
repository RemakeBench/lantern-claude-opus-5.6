# UNIT 4, the maintenance robot (src/assets/robot.cpp, robot_arm.cpp)

0.61 long (0.67 with the folded elbow) x 0.46 wide x 0.58 to the antenna tip (0.72 to the hose over the stowed elbow). 2.3 M unique triangles, 4.7 M instanced, 161 instances.

| family | registered asset name(s) | what it is, key parts | triangles |
|---|---|---|---|
| robot/track_unit | `robot/track_unit` | One rubber track drive. 56 moulded links (chevron cleats scuffed and torn at three heights of wear, guide horn, sprocket windows, interleaved knuckles, steel pins) in three states: clean, dirty, packed with soil. They run round the loop with `track`. 14-tooth twin-ring sprocket meshing with the links; closed ribbed drive motor; spoked idler on a slotted tensioner with threaded rod, spring and lock nuts; three dual road wheels on trailing arms with rubber torsion hubs; return roller; slotted beam on two cross tubes carried by waisted four-bolt bearing blocks with grease nipples; caked mud on beam and wheels | 1.3 M instanced |
| robot/body | `robot/body` | Casing and chassis. White lid in two mouldings with a rolled shoulder, a screwed-down deck panel and a grab recess with a sleeved bar in each flank; white side panels, yellow nose and service covers, dark gasket in every seam; status bar, sprung charging shoes, leaf sticker, taped crack, replaced louvre cover in a cooler white, pump/filter cover on quarter-turn screws, hinged battery door with draw latch, hour meter (131407 h), data port with tethered cap, carry handle, stop button; strapped 2 L water tank with sight window, float and filler cap; pump and hoses; rubber-lined stow cradle for the wrist; rubber bumpers (moulded end caps), ranging sensors, tow loop; fenders with treads, trim, reflectors, mud flaps, one dent, one bent corner. Each fender carries a tensioner cover and a lashing ring, with long scratches where racks brush the outer shoulder. Wear and dirt come from the shared paint shader, steered to corners, lips and handles by vertex masks, with run marks below the tank; the front right bumper corner is rubbed flat. Two sprung trucks whose flanged rollers hook under the floor rail | 1.15 M |
| robot/head | `robot/head`, `robot/pose_drowsy` | One-piece sensor bar on a yaw ring, bellows and tilt clevis. Two lamps (bezel, gasket, domed glass with wipe scratches and dust, fluted 32 x 7 facet reflector, emitter behind a bulb shield on three legs, ribbed light guide with 35 beads), a glare hood over each that moves like an eyelid, camera below and between; a rolled wire edge on each hood, rubbed to metal where it is gripped; at the back a rear-cap joint with screws, relamping instructions round each lamp cap, extraction slots, unit marks on the crowns and a gasketed louvred service cover with screws, rating plate and cable gland between two lamp caps; light sensor, antenna, a leaf-scanner puck on the left crown, settled dust | 476 k |
| robot/arm | `robot/arm`, `robot/pose_low` | Five joints, forearm with a screwed drive cover, painted band, uneven clamps and a looped sensor lead, shoulder drum with a bolted 28 V cover, connector, name plate and ribs (J1 yaw, J2 shoulder, J3 elbow, J4 wrist pitch, J5 wrist roll, one number per axis): turret with cable exit, cast joint housings with bolted motor caps, clamshell-cast yellow upper arm and white forearm (split flange with bolted lugs, one carrying an earth strap, pockets, ribs, inspection cover with grease port, casting numbers), old tape repair, wrist fork; clamp bands, bolted hose brackets, blue mist hose and black cable with slack and continuous flat spiral wrap that re-route with every pose; a few drops, soft dark weep at the joint seals | 423 k |
| robot/gripper | `robot/gripper` | Two cast palm halves on a machined spine, vented yellow covers, geared finger motor with a screwed encoder cap and its cable, steel nose plate with crank slots, rounded clevises with torsion springs; two tapered fingers in milky cast silicone with worn dark pads; solenoid valve, stainless lance, brass mist nozzle in a guard ring, three clear teardrops at the tip | 133 k |
| robot/full | `robot/full`, `robot/pose_look`, `robot/pose_mist`, `robot/pose_tend`, `robot/pose_tend_look` | Assembled at rest; looking up at the visitor; misting a shelf on its left; the two greenhouse-shot poses (base already turned to 206 degrees) | 2.3 M unique, 4.7 M instanced |

## Posing (degrees, metres)

| field | meaning |
|---|---|
| `headYaw` | + = its left, usable -110..110 |
| `headPitch` | + = up, -12..27 clears tank and arm at any yaw in the poses below (swept in 11 degree steps). 34 also clears, except in `BOT_PAUSE_L` near yaw +22. -20 touches the raised arm only at yaw -110 |
| `track` | metres rolled forward; advance it by the distance `base` moves and the ground links do not slip |
| `eye` | lamp brightness and hoods: 1 open, 0.5 drowsy, 0 shut, up to 1.3 wide. 1 -> 0 -> 1 over about 6 frames is a blink |
| `grip` | 0 open, 1 closed |
| `arm[0..4]` | shoulder yaw, shoulder pitch, elbow, wrist pitch, wrist roll. All five zero = `BOT_REST`. Elbow 0 = folded beside the upper arm (a stop holds it at 12 while arm[1] < 40), negative = folded past it for stowing. Elbow 180 and wrist 124 are straight. Hand elevation = 124 - arm[1] + arm[2] - arm[3] |

| pose | arm | nozzle with `base` = identity |
|---|---|---|
| stowed (`BOT_REST`, also what an all-zero arm means) | 10, 83, -33.9, 221.1, 0 | (-0.37, -0.08, 0.46), wrist in the deck cradle, open hand turned up and back, elbow 0.66 up, head clear from behind |
| mist left, +Y (`BOT_MIST_L`) | 90, 86, 156, 168, 0 | (-0.06, 0.20, 1.07), spraying 26 degrees upwards |
| mist right, -Y (`BOT_MIST_R`) | -90, 86, 156, 168, 0 | (0.04, -0.34, 1.07) |
| pause left (`BOT_PAUSE_L`) | 90, 92, 142, 179, 0 | (-0.06, 0.36, 0.91), hand level |
| greenhouse shot, tending the +Y rack (`BOT_TEND`), base yaw 206 (`BOT_TEND_BASE`), head -68, 16 (`BOT_TEND_HEAD`) | -114, 104, 172, 205, 0 | with the robot at (4.35, 0.02): (4.27, 0.47, 0.93), spraying +Y and 13 degrees down |
| greenhouse shot, looking at the visitor (`BOT_TEND_LOOK`), same base, head -21, 30 (`BOT_TEND_LOOK_HEAD`) | -104, 92, 146, 184, 0 | (4.20, 0.47, 0.92), spray off |
| lowered (`BOT_LOW`) | -42, 122, 82, 146, 0 | (0.40, -0.37, 0.23) |

The arrays are globals in robot.cpp: `extern const float BOT_MIST_L[5];`. Spray direction = `sc["bot_hand"].xf.col(0)`.
