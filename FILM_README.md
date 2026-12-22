# LANTERN: a 75-second sci-fi short rendered by one C++ program

Every mesh, material, light, planet, sound and title comes out of `src/`. No assets, no engine.

**Status:** the review gate was not passed; the 4K film was rendered under the owner's time-cap rule and is finished: `lantern_4k.mp4`, `lantern_1080p.mp4`, `contact_sheet.jpg` (see `REPORT.md`). The game made from it is in `game/`. `animatic_960x540.mp4` is a full-length preview with sound.

## Build and render (Linux, NVIDIA RTX GPU, driver ≥ 550, CUDA 12.4+)

```bash
bash tools/pod_setup.sh                      # ffmpeg, cmake, Intel OIDN 2.3.3 into /root/oidn
cmake -S . -B build -DLANTERN_GPU=ON -DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc -DOIDN_DIR=/root/oidn && make -C build -j
./build/lantern film --start 1 --end 2250 -o film.mp4 --size 3840x2160 --spp 96 --slices 4   # picture
./build/lantern sound -o sound.wav && ffmpeg -i film.mp4 -i sound.wav -c:v copy -c:a aac -b:a 256k lantern_4k.mp4
```

`third_party/optix` = NVIDIA OptiX 8.0 headers (`git clone -b v8.0.0 https://github.com/NVIDIA/optix-dev third_party/optix`),
`third_party/stb/stb_image_write.h` = image writer. Nothing else is linked besides CUDA and Open Image Denoise.

Any frame renders alone and identically: `./build/lantern frame 1455 --size 3840x2160 --spp 96 --slices 4 -o out/` (`--spps a,b,..,h` sets samples per beat). Add `--clay` for grey materials.

## Smoke test without a GPU

`tools/mac_build.sh` builds the same scene and shading code with a small CPU BVH backend:
`work/build_mac/lantern frame 1455 --size 320x180 --spp 4 -o work`. `lantern list` shows every asset; `lantern bounds 1840 bot_,robot_dock` prints world boxes of posed parts at a frame, for clearance checks without rendering; `lantern asset robot/full --view -45,25` views one.

## Unattended render

`tools/final.py` renders in 75-frame chunks on several pods, checks every download (sha256 and frame count), resumes after a crash, terminates its pods with proof and
assembles the two films and the contact sheet. `LANTERN_JOB=rehearsal` runs the same path with its own folder, pod names and settings (`work/rehearsal/config.json`).

## Source map

| path | what |
|---|---|
| `src/core/` | math and noise, modelling pen (`mesh`), parts kit (`kit`), stroke font, screen canvas, scene and materials |
| `src/render/` | path integrator (`shade.h`), BSDFs, procedural materials, Earth (`earth.h`, `earthgen.h`), camera post, OptiX and CPU backends |
| `src/assets/` | every modelled thing, one file group per area; `modules.h` is the layout contract |
| `src/film/` | the eight shots (`shots.cpp`), animation helpers, soundtrack synthesis (`audio.cpp`) |
| `tools/` | pod lifecycle (`pod.py`, `watchdog.py`), GPU build-and-run (`gpu.sh`), survey and review package (`survey.tsv`, `review_pack.sh`, `review_part.sh`, `compile_review.py`), motion check, `profile.py`, unattended final render (`final.py`) |
| `docs/` | asset index, geometry census, every review round, look-dev stills |

Final render: write `work/final/config.json`, then `python3 tools/daemonize.py work/final/supervisor.log python3 "$PWD/tools/final.py" run`.
