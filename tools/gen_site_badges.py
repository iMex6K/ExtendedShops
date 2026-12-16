#!/usr/bin/env python3
"""Makes the install steps' number badges for the mod's page, in the look of the logo parts in docs/images/site/logo/
(the banded sunset disc with its ink outline and blue depth, the teal marker letters of "ES"):
  docs/images/site/logo/step-1.svg ... step-3.svg
  python3 tools/gen_site_badges.py
The digits come from Permanent Marker (assets/logo/fonts/alt_PermanentMarker.woff2, needs fonttools + brotli)."""
import os

from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "images", "site", "logo")
INK, DEPTH, TEAL = "#14112b", "#1f4d7a", "#2fd6c9"
BANDS = [("0", "#fff4e2"), (".42", "#fff4e2"), (".42", "#ff9f6b"), (".7", "#ff9f6b"), (".7", "#ff4f87"), ("1", "#ff4f87")]
CX, CY, R = 128, 120, 88
DEPTH_STEPS = 10


def disc(dx=0, dy=0):
    return f"M{CX + dx} {CY - R + dy} A{R} {R} 0 1 1 {CX - .1 + dx} {CY - R + dy} Z"


def digit_path(font, char, height):
    """The glyph's outline scaled to `height` (cap height), centred on the disc, slightly to the left and up like the
    logo's letters."""
    glyph_set = font.getGlyphSet()
    name = font.getBestCmap()[ord(char)]
    glyph = glyph_set[name]
    bounds = BoundsPen(glyph_set)
    glyph.draw(bounds)
    x0, y0, x1, y1 = bounds.bounds
    scale = height / (y1 - y0)
    tx = CX - 4 - (x0 + x1) / 2 * scale
    ty = CY + 2 + (y0 + y1) / 2 * scale
    pen = SVGPathPen(glyph_set, lambda v: f"{v:.1f}")
    glyph.draw(TransformPen(pen, (scale, 0, 0, -scale, tx, ty)))
    return pen.getCommands()


def badge(path):
    stops = "".join(f'<stop offset="{o}" stop-color="{c}"/>' for o, c in BANDS)
    parts = [f'<defs><linearGradient id="b" gradientUnits="userSpaceOnUse" x1="0" y1="{CY - R}" x2="0" y2="{CY + R}">'
             f'{stops}</linearGradient></defs>']
    # the ink edge around the depth, then the blue depth, then the disc with its own ink line, as in sun-palm.svg
    parts += [f'<path d="{disc(d, d)}" fill="none" stroke="{INK}" stroke-width="12"/>' for d in range(0, DEPTH_STEPS + 1, 2)]
    parts += [f'<path d="{disc(d, d)}" fill="{DEPTH}"/>' for d in range(1, DEPTH_STEPS + 1)]
    parts += [f'<path d="{disc()}" fill="none" stroke="{INK}" stroke-width="7"/>', f'<path d="{disc()}" fill="url(#b)"/>']
    # the number: a thick ink line and a small ink shadow under the teal, like the logo's "ES"
    parts += [f'<path d="{path}" transform="translate(5 5)" fill="{INK}" stroke="{INK}" stroke-width="16" stroke-linejoin="round"/>',
              f'<path d="{path}" fill="none" stroke="{INK}" stroke-width="16" stroke-linejoin="round"/>',
              f'<path d="{path}" fill="{TEAL}"/>']
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{CX - R - 12} {CY - R - 12} {2 * R + 34} {2 * R + 34}">{"".join(parts)}</svg>\n'


def main():
    font = TTFont(os.path.join(ROOT, "assets", "logo", "fonts", "alt_PermanentMarker.woff2"))
    for n in "123":
        with open(os.path.join(OUT, f"step-{n}.svg"), "w", encoding="utf-8") as f:
            f.write(badge(digit_path(font, n, 104)))
        print(f"step-{n}.svg")


if __name__ == "__main__":
    main()
