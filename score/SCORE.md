# LANTERN: the score

An original 75 s score for pipe organ, felt piano, strings and brass, made from Higgsfield MCP takes and edited to picture. It is a follow-up; the film submission is unchanged.

| File | Contents (measured) |
|---|---|
| `score.wav` | the score alone at full level: 75.000 s, 3,600,000 samples, 48 kHz stereo, 24-bit, -16.0 LUFS, true peak -1.5 dBTP |
| `lantern_scored_4k.mp4` | delivered 4K picture (stream copy) with the film's own sound and the score |
| `lantern_scored_1080p.mp4` | delivered 1080p picture (stream copy), same audio |
| `work/` | the takes, the cue sheet (`cues.py`), the edit and mix script (`build.py`) and the measuring tools |

**Nobody has listened to this yet.** I cannot hear audio. Every choice was made from measurements: level curves, note-level spectrograms, key, tuning, attack times. Please listen once before using it.

## Spotting plan

The cuts fall on whole seconds, so the score runs at 60 BPM in E minor and G major. Take names refer to the job log.

| Time | Picture | Musical intent | Takes |
|---|---|---|---|
| 0-10 s | Station over Earth | Awe, far away: a four-note organ figure (D-A-D-A, one note every half second) over slow organ chords and a low pedal | G2, B1, E1 |
| 8-18.35 s | Docking | A tick on every second, a tightening pulse on E and a slow crescendo. **It stops dead on the contact at 18.35 s** | D1 |
| 19-30 s | Corridor | Hollow: a thin drone and two lonely three-note piano calls (22 s and 26 s), which are the greenhouse theme before it is warm | A1, C1 |
| 30-40 s | Avionics bay | One dark low chord on the cut, fading as the recorder comes out and the lamps die; close to silence at 40 s | A1, E1 |
| 39-44 s | Dark hatch | A single swell out of nothing (a piano chord played backwards) | C1 |
| 44-52 s | Greenhouse and robot | **Harmony opens to G major with the hatch.** Felt piano over soft organ; the organ figure starts underneath, almost inaudible. Next chord as the robot turns to look | C1, B1, G2 |
| 52-62 s | Cupola at night | The patient climb: the figure, chords and pedal gain weight, one chord every four seconds | G2, B1, C1 |
| 62-64.4 s | The tablet | **Held breath.** Everything drops by about 15 dB to a hushed figure and a thin high note | G2, A1 |
| 64.4-68 s | Thumb presses ABORT | The press lets a D major swell go | A1, G2 |
| 68-73 s | Sunrise and title | **G major, full organ, on the cut.** C major as the title fades in (70.9 s), home to G at 72.0 s, the figure still running | F1, A1, G2 |
| 73-75 s | Fade to black | The chord is released and rings away | F1 |

### Hits against picture

| Moment | Picture | Score | Difference |
|---|---|---|---|
| Docking contact | 18.35 s | 18.34 s | -0.01 s |
| Cut to the red bay | 30.00 s | 30.05 s | +0.05 s |
| Hatch light | 44.2 s | 44.03 s | -0.17 s |
| Robot turns | 47.6 to 48.5 s | 48.03 s | during the turn |
| Cut to the cupola | 52.00 s | 52.03 s | +0.03 s |
| Sunrise cut | 68.00 s | 67.99 s | -0.01 s |
| Title resolves | 72.0 s | 72.00 s | 0.00 s |

Contact and sunrise were measured on the finished score. The others are the attack time measured in the take plus its position in the edit, because neighbouring notes blur an automatic reading there.

## Job log

All jobs: Higgsfield MCP, `force_instrumental: true`, one variation, 22 Dec 2026, quoted before generating. "Asked" is the requested length.

| Take | Model | Asked | Got | Job id | Credits | Used |
|---|---|---|---|---|---|---|
| A1 | `elevenlabs_music_v2_5` | 75 s | 111.0 s | `975abc73-a38a-4c25-991b-6adeb8c93ba2` | 10.90 | yes: corridor, bay, hush, swell, sunrise hit |
| B1 | `elevenlabs_music_v2_5` | 75 s | 75.1 s | `1aa034e6-1552-4810-a83f-d67a399fcee3` | 10.90 | yes: chords in the opening, greenhouse, cupola |
| C1 | `elevenlabs_music_v2_5` | 24 s | 24.0 s | `a76db330-c0fd-4481-b9bb-6049059fbac0` | 3.49 | yes: all piano |
| D1 | `elevenlabs_music_v2_5` | 20 s | 20.0 s | `01774b23-2a74-483d-86ad-e048e5e3ca50` | 2.91 | yes: docking |
| E1 | `elevenlabs_music_v2_5` | 40 s | 40.0 s | `7102896c-591f-4db2-b259-42bdeb5ff02c` | 5.82 | only as a low pedal; it came back as one held E |
| E2 | `elevenlabs_music_v2` | 40 s | 40.0 s | `fb14d106-3846-42d1-ba79-a939422fb277` | 2.56 | no: a struck chord every four seconds |
| F1 | `elevenlabs_music_v2_5` | 20 s | 20.0 s | `46c7dd3b-d446-42ea-8fb1-be1728e5fe7b` | 2.91 | yes: finale |
| G1 | `elevenlabs_music_v2_5` | 28 s | 28.0 s | `57a8d190-946a-4590-bc59-9f8813488f8c` | 4.07 | no: short flourishes with gaps |
| G2 | `elevenlabs_music_v2` | 28 s | 28.0 s | `698433c3-176d-403b-b87f-770fb71f193e` | 1.80 | yes: the repeating organ figure |

**Total: 45.36 of 60 credits, 9 jobs**, equal to the nine matching charges in the account history. Between 17:37 and 17:40 UTC the same account also shows three music charges (10.90, 10.90, 5.24) that are not from this session.

### Full prompts

**A1**

> Original instrumental orchestral film cue, exactly 75 seconds, steady 60 BPM (one beat per second), A minor resolving to C major at the end. Vast and intimate at once. Lead voice: a cathedral pipe organ recorded in a huge stone space, playing a slow minimalist repeating figure of a few notes that patiently gains layers. Supporting: soft felt piano, sustained high strings, warm low brass swells, and a very quiet dry clock-like tick on every second. No drum kit, no big percussion hits, no synth bass, no choir, no vocals.
>
> 0:00-0:10 Awe, weightless: one soft sustained organ pedal note and a distant high string harmonic, the organ figure appears very quietly, wide and slow.
> 0:10-0:20 Quiet tension: the soft tick enters, low strings pulse gently, the organ figure narrows and tightens, a restrained low brass swell rises to 0:18 then falls away.
> 0:20-0:30 Hollow and eerie: nearly empty, a held high string note, single sparse felt piano notes with long reverb.
> 0:30-0:40 Darkest point: low organ pedal and dark low strings only, the tick slows and stops, fading down to near silence at 0:40.
> 0:40-0:44 Hushed anticipation, a single rising string line.
> 0:44-0:52 Sudden warmth: at 0:44 the harmony opens to major, tender felt piano plays the repeating figure with warm strings and gentle organ flutes, intimate and full of wonder.
> 0:52-1:02 The organ figure returns, layers of organ and strings accumulate in a long patient crescendo, slow and spacious.
> 1:02-1:04 Everything drops to a held breath: one thin high string note and the tick.
> 1:04-1:08 A single luminous chord blooms, organ and strings rising quickly.
> 1:08-1:13 Full release: majestic full pipe organ, strings and warm brass in radiant C major, awe not action.
> 1:13-1:15 The last chord rings out and decays to silence.

**B1**

> Original instrumental for cathedral pipe organ and orchestra. E minor, strict 60 BPM, 4/4. The heart of the piece is a hypnotic minimalist organ ostinato: a gently rocking sixteenth-note arpeggio of four or five notes that never stops, clearly articulated, repeating bar after bar from the first second to the last. Under it a slow progression changes once per bar: E minor, C major, G major, D major. The piece is one single long crescendo: it starts with the arpeggio alone on soft organ flutes, very quiet and intimate; then sustained strings join; then deep organ pedal notes; then a second, higher organ arpeggio interlocks with the first; then warm low brass swells; and it ends with full organ, soaring strings and noble brass in radiant G major, overwhelming awe, before one final long ringing chord. Huge stone reverb, vast and tender, patient, spiritual, weightless. Organ always leads. No drums, no percussion, no electronic bass, no choir.

**C1**

> Original instrumental, G major, strict 60 BPM, 4/4. Soft felt piano, close and intimate, plays a gentle rocking sixteenth-note arpeggio that repeats bar after bar, over the slow progression G major, D major, E minor, C major, one chord per bar. From the first second it is joined by warm sustained strings and quiet cathedral organ flutes far away in a huge stone space. Tender, luminous, full of quiet wonder, like finding something alive in the dark. Steady soft level, no big build, no drums, no percussion, no bass drop, no choir.

**D1**

> Original instrumental, E minor, strict 60 BPM, 4/4. Quiet, restrained suspense for careful precision work in weightlessness. A dry soft clock-like tick on every beat, a low pulsing string ostinato in repeated eighth notes on E, and a small tense minimalist pipe organ figure of three or four notes repeating in sixteenths, softly voiced, slowly gaining one layer at a time. A warm low brass swell grows underneath toward the end. Intimate, breath held, large stone reverb. No drums, no booms, no hits, no electronic bass, no choir.

**E1 and E2** (same prompt)

> Original minimalist piece for solo cathedral pipe organ, E minor, strict 60 BPM, 4/4. Continuous even sixteenth notes: the right hand plays a broken-chord figure that rises and falls, four separate notes per beat, every single note clearly articulated and distinct, light non-legato touch on bright flute and principal stops. The same figure loops in every bar without ever pausing, only its harmony changes, one chord per bar: E minor, C major, G major, D major, then again. Soft long pedal notes in the bass. It begins quietly with the moving figure already running from the very first second, and steadily opens the organ's swell, adding a second interlocking moving line an octave higher halfway through, growing brighter and wider to the end. Motion, patience, wonder. Real pipe organ in a big stone church, but the fast notes stay clear. No held chords in the right hand, no drums, no percussion, no synthesizer, no choir.

**F1**

> Original finale for full cathedral pipe organ, string orchestra and warm brass, G major, strict 60 BPM, 4/4. It opens at once, on the first beat, with a radiant wide G major chord on full organ, with a bright flowing sixteenth-note organ arpeggio running on top, soaring high strings and noble low brass. After one bar of G major it moves to E minor, then C major, then broadens onto one last glorious sustained G major chord that is released and rings away into silence in an immense stone cathedral. Sunrise after a long night: awe, relief, tenderness, not action. No drums, no booms, no percussion, no choir.

**G1 and G2** (same prompt)

> Perpetual motion toccata for pipe organ, original minimalist composition, 120 BPM, E minor. Fast staccato eighth-note arpeggios running nonstop, E-G-B-E-B-G, hypnotic interlocking patterns, repetitive and mechanical like clockwork yet warm and wondrous. Harmony shifts every four seconds: E minor, C major, G major, D major. Starts quiet and thin on a single flute stop, adds more stops and strings, builds steadily to bright and powerful. Crisp articulated organ pipes, cathedral reverb. Instrumental, no drums.

## Edit and mix

- `work/cues.py` lists every clip with its place, fades and level curve. `work/build.py` assembles them, adds one shared synthetic hall reverb so that edits ring out, and mixes. A1's climax was tuned down 9 cents to match the other takes; the rest agreed within about 4 cents.
- The film's sound was taken from the delivered film and only shares the final gain and limiter with the score. The score steps back 1 to 4 dB until the choice, then plays at full level.
- **Balance, score against the film's sound, average level per second:** 3 to 9 dB under it up to 52 s, about 3 dB over it in the cupola (8 dB at the top of the climb), 5 dB under it at the tablet, and 5 to 12 dB over it in the sunrise.

To rebuild: `env -u PYTHONPATH python3 -I work/build.py` (needs numpy, scipy and ffmpeg). It reproduced `score.wav` and the mix byte for byte. Then:

```bash
ffmpeg -i work/mix.wav -c:a aac -b:a 356k work/mix.m4a     # 356k requested gives 320 kbps measured
ffmpeg -i ../lantern_4k.mp4 -i work/mix.m4a -map 0:v:0 -map 1:a:0 -c copy -movflags +faststart lantern_scored_4k.mp4
```

## Measured loudness (`ebur128`, on the delivered files)

| File | Integrated | Range | True peak |
|---|---|---|---|
| `lantern_scored_4k.mp4` | -16.0 LUFS | 10.4 LU | -1.6 dBTP |
| `lantern_scored_1080p.mp4` | -16.0 LUFS | 10.4 LU | -1.6 dBTP |
| `score.wav` | -16.0 LUFS | 15.5 LU | -1.5 dBTP |
| Original film, for comparison | -19.5 LUFS | 6.8 LU | -3.1 dBTP |

## ffprobe check

| | 4K | 1080p |
|---|---|---|
| Container, video and audio duration | 75.000000 s each | 75.000000 s each |
| Video | H.264 High, 3840x2160, 30/1, 2,250 frames | H.264 High, 1920x1080, 30/1, 2,250 frames |
| Audio | AAC LC, 48 kHz stereo, 320,010 bit/s | AAC LC, 48 kHz stereo, 320,010 bit/s |
| Video stream SHA-256, original | `c26ea91635f6482615281d9bd762bb8765328746cbe3fe16c5f109e30c339607` | `687d01850862a98336dd60b30aaec915ce0d17aecc7ab817be3338e35153504a` |
| Video stream SHA-256, scored | identical | identical |
| Audio lag against the mix | 0 samples | 0 samples |

## What works and what doesn't

**Works, by measurement**

- The big moments land on picture, and the arc is there: build, hollow, near silence, warmth, climb, held breath, release.
- One organ figure ties the opening, the climb and the sunrise together, and the corridor's piano calls come back as the greenhouse theme.
- No clicks were found at any of the edits.

**Does not, or is uncertain**

- **The organ figure is simpler than I wanted.** Five jobs (B1, E1, E2, G1, G2) asked for flowing organ arpeggios. The best result is a two-pitch rocking figure at two notes a second.
- **It is an edit, not one performance.** Seven takes share a key and a pulse, but not a room or an organ. Changes of colour at 10, 44, 52 and 68 s may be audible.
- **Strings and brass were requested, but I cannot confirm how clearly they are heard.** The organ and piano are much easier to see in the spectrograms.
- **The tick is only in the docking scene.** It does not return for the tablet's countdown, where the film's own beeps mark the seconds.
- **The sunrise is held down by the limiter**, by 3 to 5 dB at the loudest peaks between 68 and 73 s. It may sound a little dense.
- **The takes arrive as 128 kbps MP3**, so `score.wav` is a 24-bit file made from compressed sources.
- **Listen first at** 18.35 s (contact), 39-44 s (backwards piano), 62 s (the drop) and 68 s (the arrival).
