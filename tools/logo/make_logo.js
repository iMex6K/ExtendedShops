// Builds the ExtendedShops logo from assets/logo/logo.json:
//   assets/logo/logo.svg            (source, font embedded)
//   assets/logo/logo_<size>.png     (transparent PNGs)
// Change the text lines / colours in logo.json and run:  node tools/logo/make_logo.js
// Each line is scaled to the full width, so any mod name fits.
// For hand-made artwork just replace the PNG files; the mod only needs the PNG.
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const icons = require('./icons.js');
const dir = path.join(__dirname, '..', '..', 'assets', 'logo');
const cfg = JSON.parse(fs.readFileSync(process.env.LOGO_CONFIG || path.join(dir, 'logo.json'), 'utf8'));
const outDir = process.env.LOGO_OUT || dir;
// icons: "gradient" (same colours as the text), "contrast" (cfg.contrast colour) or "none"
const iconMode = cfg.icons || 'none';
const iconFill = iconMode === 'contrast' ? cfg.contrast : 'url(#sun)';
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
  // With icons, a row with the barber head and the tattoo machine sits above the text.
  const ICON_H = iconMode === 'none' ? 0 : 66, ICON_GAP = 8;
  let rows = metrics.map((m, i) => {
    const k = usable / m.w;
    return { text: cfg.lines[i], size: 100 * k, h: (m.asc + m.desc) * k, asc: m.asc * k, w: usable };
  });
  const gap = 8, room = usable - (ICON_H ? ICON_H + ICON_GAP : 0), total = rows.reduce((a, r) => a + r.h, 0) + gap * (rows.length - 1);
  if (total > room) { const k = room / total; rows = rows.map(r => ({ ...r, size: r.size * k, h: r.h * k, asc: r.asc * k, w: r.w * k })); }
  const totalH = rows.reduce((a, r) => a + r.h, 0) + gap * (rows.length - 1);
  let y = (W - totalH - (ICON_H ? ICON_H + ICON_GAP : 0)) / 2 + (ICON_H ? ICON_H + ICON_GAP : 0);
  const iconTop = y - ICON_H - ICON_GAP;
  const ol = cfg.outline;
  // Icons get the text gradient by filling a masked full-size rect, so the colours line up with the letters.
  const iconRow = () => {
    if (!ICON_H) return '';
    const sc = ICON_H / 88, hw = 66 * sc, mw = 70 * sc, between = 26;
    const x0 = (W - (hw + between + mw)) / 2, mx = x0 + hw + between;
    const place = (x, inner) => `<g transform="translate(${x.toFixed(1)} ${iconTop.toFixed(1)}) scale(${sc.toFixed(4)})">${inner}</g>`;
    const ringShape = `<path fill-rule="evenodd" d="M54 58 a12 12 0 1 0 0.01 0 Z M54 63 a7 7 0 1 1 -0.01 0 Z"/><circle cx="54" cy="58" r="5.5"/>`;
    const shapes = place(x0, icons.head) + place(mx, `<g transform="rotate(-18 30 46)">${icons.machine}</g>` + ringShape);
    const lw = (8 / sc).toFixed(2);
    const outline = `<g fill="none" stroke="${ol}" stroke-width="${lw}" stroke-linejoin="round">${shapes}</g>`;
    const fill = iconMode === 'contrast'
      ? `<g fill="${cfg.contrast}">${shapes}</g>`
      : `<mask id="iconmask" maskUnits="userSpaceOnUse" x="0" y="0" width="${W}" height="${W}"><g fill="#fff">${shapes}</g></mask><rect width="${W}" height="${W}" fill="url(#sun)" mask="url(#iconmask)"/>`;
    const lines = place(x0, `<g stroke="${ol}" fill="none">${icons.headLines}</g>`);
    return outline + fill + lines;
  };
  const texts = rows.map(r => { const top = y, base = y + r.asc; y += r.h + gap;
    return `<text x="${W / 2}" y="${base.toFixed(1)}" text-anchor="middle" font-family="LogoFont" font-size="${r.size.toFixed(1)}" fill="url(#sun)" stroke="${cfg.outline}" stroke-width="4" stroke-linejoin="round" paint-order="stroke">${esc(r.text)}</text>`; }).join('\n  ');

  const svg = s => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${W}" width="${s}" height="${s}">
  <title>${esc(cfg.name)}</title>
  ${css}
  <defs><linearGradient id="sun" gradientUnits="userSpaceOnUse" x1="0" y1="${PAD}" x2="60" y2="${W - PAD}">${stops}</linearGradient></defs>
  ${iconRow()}
  ${texts}
</svg>
`;
  fs.writeFileSync(path.join(outDir, 'logo.svg'), svg(W));
  for (const size of cfg.sizes) {
    await page.setViewportSize({ width: size, height: size });
    await page.setContent(`<html><head>${css}</head><body style="margin:0;background:transparent">${svg(size)}</body></html>`);
    await page.evaluate(() => document.fonts.load('100px LogoFont'));
    await page.waitForTimeout(50);
    await page.screenshot({ path: path.join(outDir, `logo_${size}.png`), omitBackground: true });
  }
  await browser.close();
  console.log('written to', outDir);
})();
