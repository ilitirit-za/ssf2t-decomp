// flag_sheet.js: every country flag of the emoji font drawn into one picture, for the browser build's STATS
// (ports/web/flags.js), so that a flag looks the same in every browser, Windows' too, which has no flag emoji.
//
// A country's flag in an emoji font is its code's two regional indicator letters (U+1F1E6 on), which the font joins
// into one picture; a pair it has no flag for is drawn as one picture too, the same for every such pair (Noto's
// unknown flag), so every pair of the 676 is drawn in a browser with the font and those drawn otherwise than QQ, no
// country's code, are kept, each scaled into a cell of the sheet.
//
// Writes ports/web/flags.webp (CELL_W x CELL_H a flag, COLUMNS a row; WebP: a fifth of the PNG's size) and ports/web/flags.json ({ "cell": [w, h],
// "columns": n, "flags": { "ZA": 0, ... } }). The pictures are Noto Color Emoji's (SIL Open Font License 1.1).
//
// Usage: node tools/flag_sheet.js [FONT_FAMILY]   (Playwright's Chromium; "Noto Color Emoji" by default)
const path = require('path');
const fs = require('fs');
const { chromium } = require(process.env.PLAYWRIGHT || 'playwright');

const CELL_W = 32, CELL_H = 24, COLUMNS = 16;
const OUT = path.join(__dirname, '..', 'ports', 'web');

(async () => {
  const family = process.argv[2] || 'Noto Color Emoji';
  const browser = await chromium.launch({ headless: true });
  const page = await browser.newPage();
  await page.setContent(`<html><body style="margin:0;background:#000"><span style="font-family:'${family}'">x</span></body></html>`);
  const made = await page.evaluate(async ({ family, CELL_W, CELL_H, COLUMNS }) => {
    await document.fonts.load(`64px "${family}"`, String.fromCodePoint(0x1F1FF, 0x1F1E6));
    const probe = document.createElement('canvas');
    probe.width = 96; probe.height = 96;
    const look = probe.getContext('2d', { willReadFrequently: true });
    look.font = `64px "${family}"`;
    look.textBaseline = 'middle';
    const picture = (a, b) => {
      look.clearRect(0, 0, 96, 96);
      look.fillText(String.fromCodePoint(0x1F1E6 + a, 0x1F1E6 + b), 4, 50);
      return look.getImageData(0, 0, 96, 96).data.join(',');
    };
    const unknown = picture(16, 16);    // (QQ: no country's)
    const flags = [];
    for (let a = 0; a < 26; a++)
      for (let b = 0; b < 26; b++)
        if (picture(a, b) !== unknown)
          flags.push(String.fromCharCode(65 + a, 65 + b));
    const rows = Math.ceil(flags.length / COLUMNS);
    const sheet = document.createElement('canvas');
    sheet.width = COLUMNS * CELL_W;
    sheet.height = rows * CELL_H;
    const out = sheet.getContext('2d');
    // (each drawn large, cut to its picture's edges, and scaled into its cell, centred, the cell's shape kept)
    const big = document.createElement('canvas');
    big.width = 160; big.height = 160;
    const draw = big.getContext('2d');
    draw.font = `128px "${family}"`;
    draw.textBaseline = 'middle';
    draw.textAlign = 'center';
    const index = {};
    flags.forEach((code, n) => {
      draw.clearRect(0, 0, 160, 160);
      draw.fillText(String.fromCodePoint(0x1F1E6 + code.charCodeAt(0) - 65, 0x1F1E6 + code.charCodeAt(1) - 65), 80, 84);
      const pixels = draw.getImageData(0, 0, 160, 160).data;
      let left = 160, right = -1, top = 160, bottom = -1;
      for (let y = 0; y < 160; y++)
        for (let x = 0; x < 160; x++)
          if (pixels[(y * 160 + x) * 4 + 3] > 16) {
            left = Math.min(left, x); right = Math.max(right, x); top = Math.min(top, y); bottom = Math.max(bottom, y);
          }
      if (right < 0) return;
      const w = right - left + 1, h = bottom - top + 1;
      const scale = Math.min(CELL_W / w, CELL_H / h);
      const dw = Math.round(w * scale), dh = Math.round(h * scale);
      const x0 = (n % COLUMNS) * CELL_W + Math.floor((CELL_W - dw) / 2), y0 = Math.floor(n / COLUMNS) * CELL_H + Math.floor((CELL_H - dh) / 2);
      out.imageSmoothingQuality = 'high';
      out.drawImage(big, left, top, w, h, x0, y0, dw, dh);
      index[code] = n;
    });
    return { image: sheet.toDataURL('image/webp', 0.9), index, count: flags.length };
  }, { family, CELL_W, CELL_H, COLUMNS });
  await browser.close();
  fs.writeFileSync(path.join(OUT, 'flags.webp'), Buffer.from(made.image.split(',')[1], 'base64'));
  fs.writeFileSync(path.join(OUT, 'flags.json'), JSON.stringify({ cell: [CELL_W, CELL_H], columns: COLUMNS, flags: made.index }));
  console.log(`${made.count} flags written to ${path.join(OUT, 'flags.webp')} and flags.json`);
})().catch((err) => { console.error(err); process.exit(1); });
