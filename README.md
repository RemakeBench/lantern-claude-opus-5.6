# LANTERN: Claude Opus 5.6 (xhigh, Claude Code)

This repository is one run of the RemakeBench "C++ film → game" benchmark. The model was **Claude Opus 5.6** at reasoning effort **xhigh**, running in **Claude Code**. It was given seven reference frames and asked to write its own C++ renderer and produce *LANTERN*, a 75-second 4K first-person sci-fi short, using rented RunPod GPUs. In a second phase it turned the film into a browser game (Three.js + WebGPU) with the Higgsfield MCP as its main asset tool. Between the two phases it also scored the film with music made through the Higgsfield MCP. Everything here is the model's own submission. Nothing was fixed or re-rendered afterwards.

Full prompts: [PROMPT.md](PROMPT.md) (film) and [PROMPT_GAME.md](PROMPT_GAME.md) (game).

## Rules for this run

- **Film.** Write a C++ program that builds and renders the whole film: 3840×2160, 30 fps, 2,250 frames, with sound. Render on rented RunPod GPUs only. 12 hours of development (21:20 UTC 21 Dec → 09:20 UTC 22 Dec); the final render had to finish by 21:20 UTC 22 Dec.
- **Review gate.** One complete, fresh, independent review round must score every asset family (105 here) 4/5 or higher before the final render.
- **Time-cap rule** (set by the benchmark owner and passed on at about 09:15 UTC 22 Dec): a run that reaches its cap without passing the gate renders the 4K film from what it has.
- **Money.** $10.00 RunPod cap shared by the film and the game. No new film pod from $8.00, and none from $9.00 in the game phase. The time-cap render was given a ledger limit of $8.60.
- **Game.** 12-hour cap. Three.js with WebGPU (WebGL2 fallback). The Higgsfield MCP is the main asset tool, with at most 900 credits.

## Results

All figures come from the run's own [SPEND.md](SPEND.md), [REPORT.md](REPORT.md), [PROGRESS.md](PROGRESS.md), [score/SCORE.md](score/SCORE.md), [game/REPORT_GAME.md](game/REPORT_GAME.md) and [game/HIGGSFIELD.md](game/HIGGSFIELD.md).

| Item | Result |
|---|---|
| Film | 75.0 s, 2,250 frames, 3840×2160, 30 fps, stereo 48 kHz. H.264 High, 1.54 GB |
| Review gate | **Not passed.** 11 rounds. Best and last: round 11, 88 of 105 families at ≥4/5 (mean 4.00) |
| Final render | Rendered under the time-cap rule from the version that failed round 11, with no asset, shader or scene change since. 36 to 56 samples per pixel by beat, denoised; two stretches of frames fell to 32 to stay under budget. 22 Dec 09:34 → 14:01 UTC, with a 21-minute stop when the Mac's disk guard tripped |
| Score | An original 75 s score (organ, felt piano, strings, brass) from **45.36 Higgsfield credits, 9 jobs**, edited to picture by the model. The scored film is the canonical version of this run |
| RunPod, film | **$8.30** (34.58 GPU-hours) |
| RunPod, game | **$0.26** (22 short pods: Earth maps, light-baker tests, the light bakes) |
| RunPod, total | **$8.56 of $10.00**, every pod terminated |
| Higgsfield, game | **838 of 900 credits**, 69 calls |
| Time, game | 9 h 47 min of 12 h (10:00 → 19:47 UTC 22 Dec) |
| Game build | Static site, 73 MB download before the title screen. Lowest frame rate at 1920×1080 High on an Apple M1 Pro: 118 fps WebGPU, 110 WebGL 2. Seven first-time AI players all reached an ending. No person had played it before release |

## Play the game locally

The built game is in `game/dist`. From the repository root:

```sh
python3 -m http.server 5410 --bind 127.0.0.1 --directory game/dist
```

Open http://127.0.0.1:5410/ in a desktop browser. WebGPU is used when available, with an automatic WebGL2 fallback. For development (`npm install`, `npm run dev`, `npm run build`, `npm run preview`) and the controls, see [game/README.md](game/README.md).

## Rebuild the film

Summary of [FILM_README.md](FILM_README.md), the run's own README:

- Requirements: Linux with an NVIDIA RTX GPU (driver ≥ 550, CUDA 12.4+). The renderer uses OptiX for ray traversal, Intel Open Image Denoise, `stb` (in `third_party/`) and the FFmpeg CLI. The OptiX headers are not included here; get them from NVIDIA's OptiX SDK and place them in `third_party/optix`.
- Build: `bash tools/pod_setup.sh`, then `cmake -S . -B build -DLANTERN_GPU=ON -DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc -DOIDN_DIR=/root/oidn && make -C build -j`.
- Render: `./build/lantern film --start 1 --end 2250 -o film.mp4 --size 3840x2160 --spp 96 --slices 4`, then `./build/lantern sound -o sound.wav` and mux with FFmpeg. Any frame renders alone: `./build/lantern frame 1455 --size 3840x2160 --spp 96 --slices 4 -o out/`. The final render used `--spps 48,40,56,44,36,36,44,56` through `tools/final.py`.
- CPU smoke build without a GPU: `tools/mac_build.sh`.
- No models, textures, HDRIs, fonts, photos or sounds are used in the film. Every mesh, material, planet, sound and letter comes from `src/`.

## What is in this repository

- `src/`, `CMakeLists.txt`, `third_party/stb/`: the film renderer. `tools/`: the model's pod lifecycle, watchdog, review packaging, profile and unattended render scripts.
- `docs/`: all 11 review reports and their parts, the reviewer brief and prompt, the asset index and census, and look-dev stills with clay versions.
- `PROGRESS.md`, `REPORT.md`, `SPEND.md`: the model's log, report and RunPod ledger.
- `contact_sheet.jpg` and `film/stills/`: 25 frames taken from the delivered 4K master at 3-second intervals (frames 1, 91, …, 2161), saved as JPEG and downscaled to stay under 1 MB.
- `score/`: the score brief and report, `score.wav`, the Higgsfield takes, the cue sheet and the edit and mix scripts.
- `game/`: source, `dist/` (the built site), `public/`, `tests/`, `tools/`, the C++ light baker (`bake/`), `REPORT_GAME.md`, `PLAYTEST.md`, `HIGGSFIELD.md`, `SPEND_GAME.md`, the playtesters' logs (`docs/playtest/`) and `screens/` (each beat next to its film frame).
- `game/higgsfield/`: the gallery page, thumbnails, input renders, sounds, the camera clip and the job log. The raw PNG and GLB outputs (about 530 MB) were left out for size, so the gallery's full-size links do not resolve. Processed versions used by the game are in `game/public/`.

Left out on purpose: the third-party reference frames, the NVIDIA OptiX headers, scratch folders (`work/`, light-bake outputs), the run's original `.git` history, and session logs. Credential lookups and SSH key paths in scripts and the prompt were redacted, so the RunPod tools need your own key and SSH settings before they will run.

## Downloads

Attached to the GitHub Release for this repository:

- `lantern_scored_4k.mp4` (1.54 GB): the canonical film, the delivered 4K picture with its own sound and the model's score.
- `lantern_scored_1080p.mp4` (139 MB): the same at 1080p.
- `lantern_4k.mp4` (1.54 GB) and `lantern_1080p.mp4` (138 MB): the film as first submitted, before the score, with only its own sound. Same picture.
- `playthrough.webm` (3:38, 223 MB): one full run of the game with sound, recorded by the model.
- `contact_sheet.jpg`.

## Known issues (from the run's own reports)

Film ([REPORT.md](REPORT.md)):
- The review gate was not passed. In round 11, 17 families were below 4, including Earth at night, dust shafts, mist, water drops, lettuce and the tug's thruster plumes.
- Samples were reduced to fit the budget (36 to 56 instead of the 96 used for look-dev); beats 5 and 6 are noisier than what reviewers saw.
- Beat 8 is dark on the station side, and much of the mirror and solar wing is lost in black. The mirror hardly reads through the cupola in beat 6.
- Greenhouse light is flatter than the reference, wear looks drawn on in close-up, and the robot is seen from behind and dim at its emotional moment.
- The render stopped once when the Mac's free disk fell under the run's 5.2 GB guard, partly from the model's own game-phase files. No finished chunk was lost.

Score ([score/SCORE.md](score/SCORE.md)):
- The model cannot hear. Every choice was made from measurements, and nobody had listened to it before it was delivered.

Game ([game/REPORT_GAME.md](game/REPORT_GAME.md)):
- Plants cast no shadows on each other, so the greenhouse is flatter than in the film. Leaves are flat cards up close.
- The corridor is built from repeated modules and is plainer than the film's.
- Objects added late in the day take their room's average light, without baked shadows.
- Fruit, flowers and harvest crates look simple up close. Small labels on the dock and glove are garbled; the tug's engine bells look like wire cages.
- The cockpit's CAPTURE and HARD DOCK lamps stay dark after docking.
- The player's body has no collision below the chest, and the fingers do not fully close round the hatch wheel.
- It may be shorter than the 8 to 15 minutes asked for: the AI players needed 4 to 9 minutes of play time.
- Tested only in Chrome on one Apple M-series Mac, and the sound mix was checked only by measurement.

License: TBD by RemakeBench.
