# Score your space film

Your C++ film LANTERN (75.000 s, 4K/30) is finished and delivered. That submission stays exactly as it is. This is a separate, follow-up task from the operator: give the film an original orchestral score, generated through the **Higgsfield MCP**, and deliver a scored version of the film alongside the original.

## The music the operator wants

The operator's shorthand was "an Interstellar-like score." Treat that as a description of feeling, not a target to copy:
- vast and intimate at once;
- a cathedral pipe organ as the main voice, with slow minimalist repeating figures (ostinati) that build patiently;
- soft piano, sustained strings, low brass swells, and a quiet ticking or pulse for tension;
- long crescendos that resolve into awe rather than action-movie hits.

**Do not name or imitate any existing film, composer, soundtrack or melody in your prompts.** Your prompts and job log are published with the project, so describe the musical qualities in your own words. The music must be original.

## Spot it to your own film

Use your own knowledge of LANTERN's beats from your PROMPT.md, REPORT.md and contact sheet. You may watch frames of your film with ffmpeg. The score should follow the story, for example:
- the establishing shot over Earth;
- docking tension;
- the quiet, eerie station;
- the warm reveal of the greenhouse and robot;
- the cupola at night;
- the choice on the tablet as the emotional peak;
- release into the sunrise and the title.

Hit the big moments within about half a second where the music model allows. If one 75 s generation can't land the structure, you may generate sections and edit or crossfade them together yourself with ffmpeg.

## Rules

- **Tools:** Higgsfield MCP for all music generation. Music models available include `elevenlabs_music_v2_5` and `elevenlabs_music_v2`. Use `force_instrumental: true`; no vocals or lyrics.
- **Budget:** at most **60 Higgsfield credits** in total for this task. A 75 s track costs about 11 credits. Quote each request with the estimate tool before generating it, and stop before you would cross 60. Log every job in `score/SCORE.md`: model, full prompt, duration, job id, credits, and whether you used it.
- **No RunPod and no rendering.** ffmpeg audio work and stream-copy muxing on this Mac are fine.
- **Time cap:** 90 minutes from when you start. Check `date -u`.
- **Where you work:** write only inside `score/` in this project folder. Read anything in your own project. Don't modify or delete anything outside `score/`. Never touch other projects' folders, ports or processes.
- **The original film stays unchanged.** Don't edit or re-encode `lantern_4k.mp4` or `lantern_1080p.mp4`.

## Deliverables in `score/`

1. `score.wav`: exactly 75.000 s, 48 kHz stereo, with clean head and tail.
2. `lantern_scored_4k.mp4` and `lantern_scored_1080p.mp4`, built as follows:
   - **Video:** stream-copied from the delivered films (`-c:v copy`), with no re-encode.
   - **Audio:** your film's own sound design mixed with the score, in AAC at 320 kbps, 48 kHz stereo. The score sits under the sound design and rises where the story wants it.
   - **Loudness:** about −16 LUFS integrated, true peak ≤ −1 dBTP. Verify both with ffmpeg's `ebur128` or `loudnorm` measurement.
3. `SCORE.md` containing:
   - your spotting plan (timecode → musical intent);
   - the job log;
   - total credits;
   - the measured loudness;
   - an ffprobe check of both scored files (duration 75.000 s, video stream identical to the original);
   - a short honest note on what works and what doesn't.

Then end your turn with a 5-line summary.
