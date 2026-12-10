// Builds the ExtendedShops logo from assets/logo/logo.json:
//   assets/logo/logo.svg            (source, font embedded)
//   assets/logo/logo_<size>.png     (transparent PNGs)
// Change the text lines / colours in logo.json and run:  node tools/logo/make_logo.js
// Each line is scaled to the full width, so any mod name fits.
// For hand-made artwork just replace the PNG files; the mod only needs the PNG.
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const dir = path.join(__dirname, '..', '..', 'assets', 'logo');
const cfg = JSON.parse(fs.readFileSync(path.join(dir, 'logo.json'), 'utf8'));
const font = fs.readFileSync(path.join(dir, 'fonts', 'Anton-Regular.woff2')).toString('base64');
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;');
const css = `<style>@font-face{font-family:'LogoFont';src:url(data:font/woff2;base64,${font}) format('woff2');}</style>`;

const W = 256, PAD = 10;
const stops = cfg.gradient.map((c, i) => `<stop offset="${(i / (cfg.gradient.length - 1)).toFixed(2)}" stop-color="${c}"/>`).join('');

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: W, height: W } });
  await page.setContent(`<html><head>${css}</head><body></body></html>`);
  await page.evaluate(() => document.fonts.load('100px LogoFont'));

  // Measure every line at 100 px, then scale it to the usable width.
  const metrics = await page.evaluate(lines => {
    const c = document.createElement('canvas').getContext('2d');
    c.font = '100px LogoFont';
    return lines.map(t => { const m = c.measureText(t); return { w: m.width, asc: m.actualBoundingBoxAscent, desc: m.actualBoundingBoxDescent }; });
  }, cfg.lines);
  const usable = W - 2 * PAD;
  let rows = metrics.map((m, i) => { const k = usable / m.w; return { text: cfg.lines[i], size: 100 * k, h: (m.asc + m.desc) * k, asc: m.asc * k }; });
  const gap = 8, total = rows.reduce((a, r) => a + r.h, 0) + gap * (rows.length - 1);
  if (total > usable) { const k = usable / total; rows = rows.map(r => ({ ...r, size: r.size * k, h: r.h * k, asc: r.asc * k })); }
  const totalH = rows.reduce((a, r) => a + r.h, 0) + gap * (rows.length - 1);
  let y = (W - totalH) / 2;
  const texts = rows.map(r => { const base = y + r.asc; y += r.h + gap;
    return `<text x="${W / 2}" y="${base.toFixed(1)}" text-anchor="middle" font-family="LogoFont" font-size="${r.size.toFixed(1)}" fill="url(#sun)" stroke="${cfg.outline}" stroke-width="4" stroke-linejoin="round" paint-order="stroke">${esc(r.text)}</text>`; }).join('\n  ');

  const svg = s => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${W}" width="${s}" height="${s}">
  <title>${esc(cfg.name)}</title>
  ${css}
  <defs><linearGradient id="sun" gradientUnits="userSpaceOnUse" x1="0" y1="${PAD}" x2="60" y2="${W - PAD}">${stops}</linearGradient></defs>
  ${texts}
</svg>
`;
  fs.writeFileSync(path.join(dir, 'logo.svg'), svg(W));
  for (const size of cfg.sizes) {
    await page.setViewportSize({ width: size, height: size });
    await page.setContent(`<html><head>${css}</head><body style="margin:0;background:transparent">${svg(size)}</body></html>`);
    await page.evaluate(() => document.fonts.load('100px LogoFont'));
    await page.waitForTimeout(50);
    await page.screenshot({ path: path.join(dir, `logo_${size}.png`), omitBackground: true });
  }
  await browser.close();
  console.log('written to', dir);
})();
