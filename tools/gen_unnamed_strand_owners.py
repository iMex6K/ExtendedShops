#!/usr/bin/env python3
"""Which style each unnamed strand part belongs to, for fitting single styles on demand (1.2.2-dev.2091).

The strand pass of a full esconvert run places the strand parts no style names (braids, ties, napes of NPC hair) by
the parts they cover and writes them as "<style base>__<hash>.strands". A short run fits only the styles the player
wears or looks at and has no strand pass, so it finds those parts of a style in this table: lines
"<part hash> <body> <style base>" (body 1 Lucia, 2 Jason), taken from the converted.txt of a complete run.

usage: gen_unnamed_strand_owners.py <converted.txt of a complete run>
writes tools/esconvert/src/unnamed_strand_owners.txt
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "tools", "esconvert", "src", "unnamed_strand_owners.txt")
LINE = re.compile(r"^replacet 88 ([0-9A-F]{16}) ([12]) converted\\r[12]\\(.+)__([0-9A-F]{16})\.strands$")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    rows = set()
    with open(sys.argv[1], encoding="utf-8", errors="replace") as f:
        for line in f:
            m = LINE.match(line.strip())
            if m and m.group(1) == m.group(4):
                rows.add((m.group(1), m.group(2), m.group(3).lower()))
    with open(OUT, "w", encoding="ascii", newline="\n") as o:
        for h, body, owner in sorted(rows, key=lambda r: (r[2], r[1], r[0])):
            o.write(f"{h} {body} {owner}\n")
    print(f"{len(rows)} unnamed strand parts with their style -> {os.path.relpath(OUT, ROOT)}")


if __name__ == "__main__":
    main()
