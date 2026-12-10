// Builds the ExtendedShops logo from assets/logo/logo.json:
//   assets/logo/logo.svg            (source)
//   assets/logo/logo_<size>.png     (transparent PNGs)
// Change name/initials/colours in logo.json and run:  node tools/logo/make_logo.js
// To use a hand-made logo instead, just replace the PNG files; the mod only
// needs the PNG, not this script.
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const dir = path.join(__dirname, '..', '..', 'assets', 'logo');
const cfg = JSON.parse(fs.readFileSync(path.join(dir, 'logo.json'), 'utf8'));
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;');

// Font size shrinks for longer initials so they always fit on the bag.
const fontSize = cfg.initials.length <= 2 ? 92 : cfg.initials.length === 3 ? 70 : 54;

const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" width="256" height="256">
  <title>${esc(cfg.name)}</title>
  <defs>
    <linearGradient id="bag" x1="0" y1="0" x2="0.35" y2="1">
      <stop offset="0" stop-color="${cfg.colorTop}"/>
      <stop offset="1" stop-color="${cfg.colorBottom}"/>
    </linearGradient>
  </defs>
  <!-- handle -->
  <path d="M92 92 V70 a36 36 0 0 1 72 0 V92" fill="none" stroke="${cfg.accent}" stroke-width="16" stroke-linecap="round"/>
  <!-- bag -->
  <path d="M56 84 H200 a10 10 0 0 1 10 9.5 L216 222 a14 14 0 0 1 -14 14.5 H54 a14 14 0 0 1 -14 -14.5 L46 93.5 a10 10 0 0 1 10 -9.5 Z"
        fill="url(#bag)" stroke="#1A0B2E" stroke-width="6" stroke-linejoin="round"/>
  <!-- handle rivets -->
  <circle cx="92" cy="104" r="7" fill="#1A0B2E"/>
  <circle cx="164" cy="104" r="7" fill="#1A0B2E"/>
  <!-- initials -->
  <text x="128" y="${172 + fontSize * 0.34}" text-anchor="middle"
        font-family="Inter, 'DejaVu Sans', Arial, sans-serif" font-weight="900" font-size="${fontSize}"
        letter-spacing="-2" fill="${cfg.text}" stroke="#1A0B2E" stroke-width="3" paint-order="stroke">${esc(cfg.initials)}</text>
  <!-- sparkle = "extended" -->
  <path d="M214 20 L222 44 L246 52 L222 60 L214 84 L206 60 L182 52 L206 44 Z" fill="${cfg.accent}" stroke="#1A0B2E" stroke-width="5" stroke-linejoin="round"/>
</svg>
`;
fs.writeFileSync(path.join(dir, 'logo.svg'), svg);

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 256, height: 256 } });
  for (const size of cfg.sizes) {
    await page.setViewportSize({ width: size, height: size });
    await page.setContent(`<html><body style="margin:0;background:transparent">${svg.replace('width="256" height="256"', `width="${size}" height="${size}"`)}</body></html>`);
    await page.screenshot({ path: path.join(dir, `logo_${size}.png`), omitBackground: true });
  }
  await browser.close();
  console.log('written to', dir);
})();
