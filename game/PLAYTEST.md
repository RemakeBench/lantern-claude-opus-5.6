# LANTERN, the game: playtest evidence

Written by `tools/playtest.mjs` from the results of the last run on the finished build (`dist/`), 2026-12-22 19:42 UTC.
Every test plays in real Google Chrome with real key and mouse events. The page only shows its state (`window.LANTERN`, read-only); no test moves the player or sets a speed.

| Check | Result |
|---|---|
| Whole route, ABORT ending, WebGPU | 32 of 32 checks, 222 s |
| Whole route, CONFIRM ending, WebGPU | 32 of 32 checks, 240 s |
| Same two routes on the WebGL 2 fallback | 32 of 32 and 32 of 32 checks |
| Faults injected on purpose | 10 of 10 noticed |
| Everything else a player can do | 19 of 19 |
| A file that fails to load | gives the player a message |
| Gamepad (simulated controller, no real one here) | 12 of 12 |
| Lowest frame rate at 1920x1080, High, frame cap off | 97 fps on WebGPU, 110 fps on WebGL 2 |
| Download before the title screen | 73.1 MB in 150 files, 0 missing, nothing from outside |
| First-time players who reached an ending | 7 of 7 |

Also here: `playthrough.webm` (the ABORT run above, 1280x720, with sound) and `screens/` (each beat beside its film frame).

## The route, with coordinates

Metres in the station: x runs from the airlock (-1.75) to the cupola window (25.8). While docking, the tug's position is given instead.

| Arrival | Second | ABORT run | CONFIRM run |
|---|---|---|---|
| Title | 5 |  |  |
| Docking starts | 8 | tug 133.1, 3.1, -1.1 | tug 133.1, 3.1, -1.1 |
| Corridor | 67 | -1.10, 0.00, 1.12 | -1.10, 0.00, 1.12 |
| Avionics bay | 83 | 9.65, 0.09, 1.31 | 9.66, 0.07, 1.23 |
| Hatch 05 | 105 | 14.12, 0.12, 1.08 | 14.12, 0.13, 1.07 |
| Greenhouse | 115 | 15.55, -0.00, 1.18 | 15.55, -0.01, 1.19 |
| Cupola | 170 | 23.78, 0.03, 1.56 | 23.79, 0.09, 1.56 |

## Every verb on the route, measured

| Check | ABORT run | CONFIRM run |
|---|---|---|
| soft dock | contact 0.2051 m/s, bounces 0 | contact 0.1806 m/s, bounces 0 |
| arrive in airlock | -1.1,0,1.12 | -1.1,0,1.12 |
| rail grab and push | pushed off at 1.48 m/s | pushed off at 1.48 m/s |
| arrive in bay | 9.6543,0.0907,1.3109 | 9.6563,0.0722,1.2324 |
| suit lamp on | intensity 7.2054 | intensity 7.1994 |
| seen: the lamp lights the bay | mean brightness 11.5 to 24.7 | mean brightness 13.0 to 25.3 |
| LEDs before | 5 | 5 |
| recorder out | yes | yes |
| LEDs 5 to 0 | 5 4 3 2 1 0 | 5 4 3 2 1 0 |
| seen: the green lights go out | 1275 green pixels, then 0 | 1299 green pixels, then 0 |
| bay power fails | power 0.09 | power 0.09 |
| crank turned | 630 deg | 630 deg |
| hatch open | yes | yes |
| arrive in greenhouse | 15.5517,-0.0015,1.1777 | 15.55,-0.0055,1.1872 |
| robot turns its lamps on you | error 0.2 deg, eyes 0.8 to 3.2 | error 0.0 deg, eyes 0.8 to 3.2 |
| robot goes back to work | mist | mist |
| its sprayer runs dry | water 0 | water 0 |
| robot leads you to the water main | bot at x 23.3097 | bot at x 23.3152 |
| water main opened | 540 deg | 540 deg |
| robot sprays again | spray 0.9869 | spray 0.9879 |
| robot follows | bot 19.8632 player 20.967 | bot 19.9455 player 21.0709 |
| arrive at cupola | cupola | cupola |
| night falls | dusk 0.5833 | dusk 0.5866 |
| tablet up, clock runs | 14:19:11 to 14:19:09 | 14:19:15 to 14:19:13 |
| option selected | abort | confirm |
| choice made | cancelled | committed |
| ending starts | end_abort | end_deorbit |
| station moves | 1.6379,0,0 | -3.556,0,-3.9239 |
| credits | yes | yes |
| back to title | yes | yes |
| gameplay camera owns every frame | 13178 frames drawn, 0 by another camera; 881 samples from outside | 14275 frames drawn, 0 by another camera; 956 samples from outside |

Rows that begin with "seen" count pixels in the picture itself. The others read the game's state.

**Camera.** 13178 frames drawn, 0 by another camera; 881 samples from outside. The game counts, on every frame it draws, whether the picture came from the player's own camera.

## Everything else a player can do

| Check | Passed | Measured |
|---|---|---|
| you keep drifting after letting go | yes | 0.65 m/s, 1.5 s later 0.61 m/s, 0.94 m further |
| thrusters use gas | yes | 100 to 92 % |
| a rail refills the gas | yes | 51 to 100 % in 1.2 s, held true |
| Q and E roll | yes | 25 deg |
| the suit levels itself | yes | 6 deg after 3.5 s |
| loose objects can be pushed | yes | object 0 moved 0.53 m |
| the air meter reads | yes | "Press: cabin air meter" then "Oxygen 20.9 %. Nobody has run the air pl" |
| G-03 answers a tap | yes | lamps 1.5 to 3.2, then back to "cupola" |
| the plants sway | yes | 15.8 % of the picture changed in 0.9 s, holding a rail at 0.000 m/s |
| Esc pauses | yes | game time 2.8699 both times, pointer free true |
| Resume goes on | yes | time 3.3699 |
| Restart returns to the checkpoint | yes | x 12.2 |
| Quit goes to the title | yes | main |
| Continue works after a reload | yes | seam |
| sensitivity | yes | 14.4 deg, at 2.0 28.9 deg |
| inverted look | yes | mouse down: view -0.13, inverted 0.13 |
| field of view | yes | 62 to 80 |
| quality preset changes the resolution | yes | 1280x720 to 960x540 |
| settings survive a reload | yes | fov 80 |

## Faults injected on purpose

The test changes the served game inside the test browser (never the files), and the same check must pass normally and fail when broken.

| What was broken | Normal | Broken | Noticed |
|---|---|---|---|
| keys move the player | moved 1.12 m | moved 0.00 m | yes |
| mouse turns the view | turned 26.5 deg | turned 0.0 deg | yes |
| hatch lets the player through | reached x 13.88 | reached x 15.46 | yes |
| the game camera draws the picture | 0 of 210 frames by another camera | 209 of 209 frames by another camera | yes |
| soft contact latches | corridor | never docked | yes |
| a fast contact bounces off | bounces 1, beat dock, contact 0.917 m/s | bounces 0, beat corridor, contact 0.9357 m/s | yes |
| the wheel turns with the mouse | 630 deg | 0 deg | yes |
| the robot looks at the player | noticed true, heading error 0 deg | noticed false, heading error 54 deg | yes |
| the recorder lights are seen to go out | 1155 green pixels, then 0; the counter says 0 | 0 green pixels, then 0; the counter says 0 | yes |
| F switches the lamp | intensity 0 to 6.6444 | intensity 0 to 0 | yes |

## Gamepad

| Check | Passed | Measured |
|---|---|---|
| left stick flies the tug forward | yes | closing 0 to 0.4485 m/s |
| right stick turns the tug | yes | yaw 4.297500000000002 to -1.2107314787812167 deg |
| left stick thrusts | yes | x -1.1 to -0.4207 |
| right stick looks around | yes | 32.9 deg |
| A rises | yes | vz 0.4637 |
| right trigger grabs a rail | yes | held true |
| letting go releases it | yes |  |
| X switches the lamp | yes | 0 to 4.2 |
| Menu pauses | yes |  |
| Y raises the tablet | yes | true |
| right stick selects ABORT | yes | abort |
| right trigger confirms | yes | cancelled |

## Frame rate

Apple M1 Pro, Chrome, 1920x1080, frame cap off. Frames per second, with the 95th percentile frame time in milliseconds in brackets. 60 fps needs 16.7 ms. Low draws at 1440x810 and enlarges. Other programs were running on this Mac: before each group they used 0 to 44 % of the graphics chip. They cost speed. The greenhouse on High, in runs of the last two hours: WebGPU 118 fps with 9 % in use by others and 97 fps with 37 %; WebGL 2 108 to 110 fps with 0 % and 82 fps with 52 %. The slowest run of the day, without the load measured, gave 73 fps on WebGPU. One measurement was repeated because the test browser hung on launch, before it had opened the game.

**WebGPU**

| Place | High | Medium | Low |
|---|---|---|---|
| Title | 354 (4.4) | 356 (4.7) | 599 (3.8) |
| Docking | 423 (4.1) | 411 (4.4) | 637 (2.9) |
| Corridor | 251 (5.2) | 247 (6.6) | 308 (4.7) |
| Avionics bay | 168 (9.8) | 162 (8.6) | 239 (5.8) |
| Greenhouse | 97 (11.9) | 110 (11.7) | 160 (8.1) |
| Cupola | 166 (10.8) | 172 (10.2) | 277 (6.3) |
| Choice | 191 (6.2) | 192 (6.2) | 313 (4.9) |

**WebGL 2 fallback**

| Place | High | Medium | Low |
|---|---|---|---|
| Title | 227 (5.3) | 232 (5.3) | 403 (3.6) |
| Docking | 269 (4.4) | 271 (4.4) | 399 (4.2) |
| Corridor | 193 (6.1) | 195 (6.1) | 261 (5.4) |
| Avionics bay | 140 (8) | 142 (8) | 236 (5.3) |
| Greenhouse | 110 (10.2) | 121 (9.1) | 194 (6.1) |
| Cupola | 224 (6.9) | 231 (6.6) | 343 (5.9) |
| Choice | 184 (6.4) | 188 (6.4) | 307 (4.9) |

Full routes at 1280x720 with the normal frame cap: 59.3, 59.0, 59.0, 59.0 fps over the last seconds. The longest single frame in that window was 50 ms.

## First-time players

Fresh AI agents who knew nothing about the game. They saw only screenshots, were told not to read any file of the project, and played with real keys and mouse. (By their own account they kept to it, except that player 3 once listed the names of the newest screenshots.) The game paused while they looked and thought. Players 3 and 4 were asked to take the CONFIRM ending; the others chose freely.
After each player I fixed what had confused them, so the numbers are not from one version. Their logs are in `docs/playtest/`.

| Player | Ending | Commands | Play time without pauses | Time including looking and thinking | Docking / corridor / bay / hatch / greenhouse / cupola and choice (commands) |
|---|---|---|---|---|---|
| 1 | ABORT | 94 | 9 min 21 s | about 16 min | 23 / 7 / 21 / 19 / 3 / 16 |
| 2 | ABORT | 57 | 5 min 32 s | about 11 min | 13 / 3 / 14 / 6 / 5 / 11 |
| 3 | CONFIRM | 74 | 6 min 41 s | about 12 min | 16 / 6 / 20 / 10 / 7 / 9 |
| 4 | CONFIRM | 42 | 4 min 38 s | about 6 min | 12 / 2 / 6 / 5 / 5 / 7 |
| 5 | ABORT | 53 | 4 min 12 s | about 7 min | 15 / 6 / 6 / 6 / 8 / 9 |
| 6 | ABORT | 75 | 5 min 42 s | about 9 min | 21 / 5 / 7 / 6 / 19 / 13 |
| 7 | ABORT | 53 | 3 min 59 s | about 8 min | 15 / 4 / 5 / 5 / 15 / 6 |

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
