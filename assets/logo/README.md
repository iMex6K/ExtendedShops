# ExtendedShops logo

Shown in the barber and tattoo shop menus for NPC style items instead of the empty "no image" icon.

| File | Use |
|---|---|
| `logo.json` | Name, initials, colours, PNG sizes |
| `logo.svg` | Source, generated from `logo.json` |
| `logo_256.png`, `logo_128.png`, `logo_64.png` | Transparent PNGs |

**Rename or recolour:** edit `logo.json` and run `node tools/logo/make_logo.js` (needs Node + Playwright with Chromium).

**Own artwork:** replace the PNG files (keep the names and a transparent, square image). The mod only uses the PNGs.
