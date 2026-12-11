// Renders assets/symbol/symbol.png: the small mark laid over the logo on the tiles of NPC styles, where the game
// shows its yellow tag. Flat like the game's menu symbols, in the colour of the mod's badge.
//   node tools/logo/make_symbol.js
const path = require('path');
const { chromium } = require('playwright');

const root = path.join(__dirname, '..', '..');
const html = `<!DOCTYPE html><html><head><style>html, body { margin: 0; background: transparent; }</style></head><body>
<svg id="mark" xmlns="http://www.w3.org/2000/svg" width="96" height="96" viewBox="0 0 96 96">
  <g transform="rotate(-45 48 48)">
    <path d="M14 30 Q14 24 20 24 L62 24 Q66 24 69 27 L86 44 Q90 48 86 52 L69 69 Q66 72 62 72 L20 72 Q14 72 14 66 Z"
          fill="#3CC8E6" stroke="#15131D" stroke-width="7" stroke-linejoin="round"/>
    <circle cx="66" cy="48" r="7" fill="#15131D"/>
  </g>
</svg></body></html>`;

(async () => {
    const browser = await chromium.launch();
    const page = await browser.newPage({ viewport: { width: 96, height: 96 }, deviceScaleFactor: 1 });
    await page.setContent(html);
    await page.locator('#mark').screenshot({ path: path.join(root, 'assets', 'symbol', 'symbol.png'), omitBackground: true });
    await browser.close();
})();
