// Decodes every clip in real Chrome and plays each loop through an AudioBufferSourceNode across its loop point.
// node audio_export/browser_check.mjs   (run from game/; no server needed)
// For every loop, at 48 and 44.1 kHz: the sample jump and slope jump at the seam as a share of the largest one inside the loop,
// and the same for a deliberate mistake (looping the whole file), which must come out worse in at least some clips.
import { chromium } from 'playwright';
import fs from 'node:fs';
const dir = new URL('../public/audio/', import.meta.url);
const clips = JSON.parse(fs.readFileSync(new URL('index.json', dir), 'utf8'));
const browser = await chromium.launch({ channel: 'chrome', headless: true });
const page = await browser.newPage();
let bad = 0, worse = 0;
try {
  for (const c of clips) {
    const r = await page.evaluate(async ({ c, data }) => {
      const bytes = Uint8Array.from(atob(data), (ch) => ch.charCodeAt(0)), out = [];
      for (const rate of [48000, 44100]) {
        const buf = await new OfflineAudioContext(1, 1, rate).decodeAudioData(bytes.slice().buffer);
        if (!c.loop) { out.push({ rate, seconds: buf.duration, channels: buf.numberOfChannels }); continue; }
        const play = async (a, b) => {
          const n = Math.round((b - a) * rate), ctx = new OfflineAudioContext(buf.numberOfChannels, n + 4000, rate), s = ctx.createBufferSource();
          s.buffer = buf; s.loop = true; s.loopStart = a; s.loopEnd = b; s.connect(ctx.destination); s.start(0, a);
          const o = await ctx.startRendering(); let seam1 = 0, seam2 = 0, max1 = 0, max2 = 0;
          for (let k = 0; k < o.numberOfChannels; k++) {
            const x = o.getChannelData(k);
            for (let i = 2; i < n + 3000; i++) {
              const d1 = Math.abs(x[i] - x[i - 1]), d2 = Math.abs(x[i] - 2 * x[i - 1] + x[i - 2]);
              if (Math.abs(i - n) <= 3) { seam1 = Math.max(seam1, d1); seam2 = Math.max(seam2, d2); } else { max1 = Math.max(max1, d1); max2 = Math.max(max2, d2); }
            }
          }
          return [seam1 / max1, seam2 / max2];
        };
        out.push({ rate, seconds: buf.duration, channels: buf.numberOfChannels, right: await play(c.loopStart, c.loopEnd), wrong: await play(0, buf.duration) });
      }
      return out;
    }, { c, data: fs.readFileSync(new URL(c.file, dir)).toString('base64') });
    for (const o of r) {
      if (o.channels !== c.channels || o.seconds < c.seconds - .001 || o.seconds > c.seconds + (c.loop ? .23 : .03)) { bad++; console.log('BAD length or channels', c.name, o); }
      if (!c.loop) continue;
      if (o.right[0] > 1 || o.right[1] > 1) bad++;
      if (o.wrong[0] > 1 || o.wrong[1] > 1) worse++;
      console.log(`${c.name.padEnd(22)}${o.rate}  seam jump ${(100 * o.right[0]).toFixed(0).padStart(4)}%  slope ${(100 * o.right[1]).toFixed(0).padStart(4)}%   | whole file looped: ${(100 * o.wrong[0]).toFixed(0).padStart(5)}% ${(100 * o.wrong[1]).toFixed(0).padStart(5)}%`);
    }
  }
  console.log(`Chrome ${browser.version()}: ${clips.length} clips decoded, ${bad} problems, ${worse} of ${2 * clips.filter((c) => c.loop).length} wrong loops detected`);
} finally { await browser.close(); }
process.exit(bad ? 1 : 0);
