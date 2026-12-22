# Sound export

Writes the game's sound clips. The synthesis functions in `film_synth.h` are copies of the ones in `src/film/audio.cpp`; `main.cpp` holds the clip recipes. Nothing is recorded or downloaded.

Run from `game/`. Needs macOS clang++, ffmpeg, and Python 3 with numpy and Pillow. The browser check needs Chrome and the installed npm packages.

```sh
./audio_export/build.sh                                                                        # compile, synthesise, encode (seconds)
env -u PYTHONPATH python3 audio_export/check.py work/audio/wav public/audio work/audio         # levels, loop points, spectrogram sheets
node audio_export/browser_check.mjs                                                            # decode and loop every clip in real Chrome
```

`build.sh` runs these steps:

```sh
nice -n 20 clang++ -std=c++20 -O2 -Wall -o work/audio/audio_export audio_export/main.cpp
nice -n 20 work/audio/audio_export work/audio/wav
nice -n 20 env -u PYTHONPATH python3 audio_export/encode.py work/audio/wav public/audio
```

Output: `public/audio/*.m4a` (AAC, 96 kb/s, 48 kHz) and `public/audio/index.json`, an array of
`{name, file, seconds, loop, channels, gain}`. Loops also have `loopStart` and `loopEnd` in seconds, and `seconds` is the length of one pass.

## Playing a loop

Each loop file has 0.1 s of spare loop material at both ends, so it must be played with its loop points. `source.loop = true` alone gives a repeat of about 0.2 s and often a click.

```js
source.loop = true; source.loopStart = clip.loopStart; source.loopEnd = clip.loopEnd;
source.start(0, clip.loopStart);
```

If a decoder leaves the AAC priming in (up to 2112 samples), the loop stays seamless, because any window of that length inside the file is one full period.

## Levels

Loops are at -30 to -24 LUFS, one-shots peak between -12 and -3 dBFS. `gain` follows the film's mix at about half its level, with quiet cues such as creaks and beeps raised. In the film the breathing is 1.0 outside, 0.43 in the cockpit, 0.67 in the corridor and bay, 0.25 in the greenhouse and 0.33 in the cupola; multiply the breath gains by these.

The film's room reverb is already in the clips (cockpit, metal hall, greenhouse, tablet), taken from its left channel for mono. The avionics hum is dry, so it can be pitched down with `playbackRate`.
