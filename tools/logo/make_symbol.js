// Renders assets/symbol/symbol.png: the small "MOD" mark laid over the logo on the tiles of NPC styles.
//   node tools/logo/make_symbol.js
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

const root = path.join(__dirname, '..', '..');
const font = fs.readFileSync(path.join(root, 'assets', 'logo', 'fonts', 'Anton-Regular.woff2')).toString('base64');
const html = `<!DOCTYPE html><html><head><style>
@font-face { font-family: Anton; src: url(data:font/woff2;base64,${font}); }
html, body { margin: 0; background: transparent; }
#mark { width: 192px; height: 96px; display: flex; align-items: center; justify-content: center; }
#pill { box-sizing: border-box; width: 180px; height: 84px; border-radius: 20px; border: 7px solid #1B1230;
        background: linear-gradient(180deg, #FFC27A 0%, #FF7E7E 35%, #F0559C 65%, #8E4BFF 100%);
        display: flex; align-items: center; justify-content: center;
        font: 54px Anton; letter-spacing: 3px; color: #FFFFFF; -webkit-text-stroke: 5px #1B1230; paint-order: stroke fill; }
</style></head><body><div id="mark"><div id="pill">MOD</div></div></body></html>`;

(async () => {
    const browser = await chromium.launch();
    const page = await browser.newPage({ viewport: { width: 192, height: 96 }, deviceScaleFactor: 1 });
    await page.setContent(html);
    await page.evaluate(() => document.fonts.ready);
    await page.locator('#mark').screenshot({ path: path.join(root, 'assets', 'symbol', 'symbol.png'), omitBackground: true });
    await browser.close();
})();
