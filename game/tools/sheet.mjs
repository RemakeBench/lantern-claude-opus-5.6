// node tools/sheet.mjs out.jpg cols cellW cellH file...   labelled contact sheet
import sharp from 'sharp'; import path from 'node:path';
const [out, cols, cw, ch, ...files] = process.argv.slice(2); const C = +cols, W = +cw, H = +ch;
const cells = await Promise.all(files.map(async (f, i) => {
  const img = await sharp(f).resize(W, H, { fit: 'contain', background: '#222' }).toBuffer();
  const t = path.basename(f).replace(/\.\w+$/, '').replace(/[<&]/g, ''); const svg = Buffer.from(`<svg width="${W}" height="24"><rect width="${t.length * 9 + 10}" height="22" fill="#000a"/><text x="5" y="16" font-family="Helvetica" font-size="15" fill="#ff6">${t}</text></svg>`);
  const b = await sharp(img).composite([{ input: svg, left: 0, top: 0 }]).png().toBuffer(); return { input: b, left: (i % C) * W, top: Math.floor(i / C) * H };
}));
await sharp({ create: { width: C * W, height: Math.ceil(files.length / C) * H, channels: 3, background: '#111' } }).composite(cells).jpeg({ quality: 85 }).toFile(out);
