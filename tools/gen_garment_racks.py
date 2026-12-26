#!/usr/bin/env python3
"""Generates src/generated/garment_racks.hpp: on which racks of the clothing stores the NPC garments hang.

A rack of the game can hold single pieces of another sort: Jason's tank top rack has a few sleeveless T-shirts. Until
2026-12-26 such a piece brought every NPC garment of its garment type along, all 1159 T-shirts. This table says for
each rack what it takes, so a garment hangs with its like, and a store offers it on one rack only.

Every garment belongs to a sort of clothes (FAMILIES):
  1. The game sells the same cut (type, body and number of the 3D model): the sort of the racks most of the cut's game
     pieces hang on. The game hangs sleeveless T-shirts with the tank tops and wide "crop" T-shirts with the T-shirts.
  2. Otherwise the sort of its garment type; a T-shirt without sleeves is a tank top, one with long sleeves a long
     sleeve top (the model's name says which).
A rack takes a garment when at least a quarter of the rack's game pieces are of the garment's sort and one of them is of
its type (a sort given by rule 1 or by the sleeves needs no such piece). FALLBACK: the sort whose racks take it where a
store has none of its own.
Of the racks of one store the best one gets the garment: first those that are no fallback, then by the share of the
sort, the share of the type and the number of pieces.

Inputs: npc_garments_all.tsv (as gen_npc_garments.py), src/generated/npc_garments.hpp (run this again when it changes),
and items/clothing.tsv, item_links/menu_items.tsv and item_links/stock_items.tsv of
github.com/shyncf-source/gta6-runtime-hashes (Xbox build 1.0.2.1); a rack's node in the store's tree is the menu label
of its items there (checked against 117 racks of the running game, 2026-12-26).
usage: gen_garment_racks.py <npc_garments_all.tsv> <runtime hashes data folder> [<out .hpp>]
"""
import os
import re
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_npc_garments import garment_type_of_item, read_tsv  # noqa: E402

GENERATED = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "generated")

# A sort of clothes and the starts of its garment types; the longest start that fits wins.
FAMILIES = {
    "tshirt": ("tshirt",), "tanktop": ("tanktop",), "crop": ("tshirtcrop", "tanktopcropped", "shirtcrop", "bodice",
                                                             "brastrapless", "brabustier"),
    "polo": ("tshirtpolo",), "sportstop": ("tshirtsports", "tanktopsports", "basetops"),
    "shirt": ("shirt",), "sweatshirt": ("sweatshirt",), "hoodie": ("hoodie",), "jacket": ("jacket",),
    "gilet": ("gilet",), "jeans": ("pantsjeans",), "pants": ("pants",), "sweatpants": ("pantstrack",),
    "leggings": ("pantsleggings", "basebottoms"), "shorts": ("shorts",), "skirt": ("skirt",), "dress": ("dress",),
    "onepiece": ("fullbody", "swimsuit", "lingeriebodysuit", "dressjumpsuit"), "bra": ("bra",),
    "swim": ("brabikini", "undies", "shortsswim"),
    "sneakers": ("shoessneakers", "shoescanvas"), "shoes": ("shoes",), "sandals": ("shoessandals", "shoesflipflops"),
    "boots": ("boots",), "hat": ("hat", "bandana"), "eyewear": ("shades", "specs"),
    "jewelry": ("bracelet", "necklace", "rings", "piercings"), "watch": ("watch",), "mask": ("mask", "wrap"),
}
SLEEVE = re.compile(r"_(non|cap|short|mid|roll|long)_")
FALLBACK = {"tshirtcrop": "tshirt", "tanktopcropped": "tanktop"}  # by garment type
MIN_SHARE = 0.25


def cut_of_model(name):
    m = re.match(r"(?:.*_)?([a-z]+)_([a-z]{2}\d)_(\d+)", name)
    return m.groups() if m else None


def cut_of_item(name):
    m = re.match(r"GARMENT_S\d+_([A-Z0-9]+)_([A-Z]{2}\d)_(\d+)", name)
    return tuple(x.lower() for x in m.groups()) if m else None


def family_of_kind(kind):
    fits = [(len(start), family) for family, starts in FAMILIES.items() for start in starts if kind.startswith(start)]
    return max(fits)[1] if fits else sys.exit(f"{kind}: no sort of clothes")


def plain_family(kind, sleeve):
    """The sort by garment type and sleeves alone."""
    family = family_of_kind(kind)
    if family == "tshirt":
        return {"non": "tanktop", "long": "longsleeve"}.get(sleeve, family)
    return family


def table(header, name):
    start = header.index(name + "[")
    return header[start:header.index("\n};", start)]


class Racks:
    """The racks of one store tree (one body): node -> its game pieces."""

    def __init__(self, items_of_rack, cut_of, kind_of, sleeve_of):
        items_of_rack = {node: sorted(items) for node, items in items_of_rack.items()}
        self.items = items_of_rack
        self.cut_of, self.kind_of = cut_of, kind_of
        plain = {i: plain_family(kind_of[i], sleeve_of.get(cut_of[i])) for i in kind_of}
        self.family_of_cut = {}
        votes = defaultdict(Counter)
        for items in items_of_rack.values():
            families = Counter(plain[i] for i in items if i in plain)
            if not families:
                continue
            main, n = families.most_common(1)[0]
            if n * 2 >= len(items):
                for i in items:
                    if i in plain:
                        votes[cut_of[i]][main] += 1
        for cut, v in votes.items():
            main, n = max(sorted(v.items()), key=lambda x: x[1])
            if n * 2 > sum(v.values()):
                self.family_of_cut[cut] = main
        self.families, self.kinds = {}, {}
        for node, items in items_of_rack.items():
            self.families[node] = Counter(self.family(cut_of[i], kind_of[i], sleeve_of.get(cut_of[i]))
                                          for i in items if i in plain)
            self.kinds[node] = Counter(kind_of[i] for i in items if i in plain)

    def family(self, cut, kind, sleeve):
        return self.family_of_cut.get(cut) or plain_family(kind, sleeve)

    def rank(self, node, family, kind):
        """How well a rack suits a garment (higher is better), None = it does not take it."""
        size = len(self.items[node])
        share = self.families[node][family] / size
        of_kind = self.kinds[node][kind] / size
        moved = family != family_of_kind(kind)
        if share >= MIN_SHARE and (of_kind or moved):
            return 1, share, of_kind, size
        other = "tshirt" if family == "longsleeve" else FALLBACK.get(kind) if not moved else None
        if other and of_kind:
            share = self.families[node][other] / size
            if share >= MIN_SHARE:
                return 0, share, of_kind, size
        return None


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    garments_tsv, data = sys.argv[1:3]
    out = sys.argv[3] if len(sys.argv) == 4 else os.path.join(GENERATED, "garment_racks.hpp")
    with open(os.path.join(GENERATED, "npc_garments.hpp"), encoding="utf-8") as f:
        header = f.read()
    kind_names = re.findall(r'"(\w+)"', table(header, "kGarmentKindNames"))
    garments = [(int(kit, 16), kind_names[int(kind)], "fr1" if female == "true" else "mr1") for kit, kind, female in
                re.findall(r"\{0x(\w{8})u, 0x\w{8}u, (\d+), \d+, \d+, (true|false)\}", table(header, "kNpcGarments"))]
    model_of = {int(r["kit"], 16): r["model_name"] for r in read_tsv(garments_tsv)}
    sleeve_of = {}
    for name in model_of.values():
        cut, sleeve = cut_of_model(name), SLEEVE.search(name)
        if cut and sleeve:
            sleeve_of[cut] = sleeve.group(1)

    item_names = {int(r["hash"], 16): r["item"] for r in read_tsv(os.path.join(data, "items", "clothing.tsv"))}
    sold = {i: garment_type_of_item(n) for i, n in item_names.items() if garment_type_of_item(n)}
    known = set(kind_names)
    trees = {}
    menu = read_tsv(os.path.join(data, "item_links", "menu_items.tsv"))
    stock = [r for r in read_tsv(os.path.join(data, "item_links", "stock_items.tsv"))
             if r["shop_type"].startswith("st_clothing_") and r["menu_label"] and int(r["hash"], 16) in sold]
    for rig in ("mr1", "fr1"):
        of_rack = defaultdict(set)
        for r in menu:
            items = {i for i in (int(h, 16) for h in r["item_hashes"].split(",") if h) if sold.get(i, ("", ""))[1] == rig}
            if items:
                of_rack[int(r["menu_label"], 16)] = items
        for r in stock:  # the two tabs of the bikini rack are in no menu list
            if sold[int(r["hash"], 16)][1] == rig:
                of_rack[int(r["menu_label"], 16)].add(int(r["hash"], 16))
        kind_of = {i: k for i, (k, r) in sold.items() if r == rig and k in known}
        trees[rig] = Racks(of_rack, {i: cut_of_item(item_names[i]) for i in kind_of}, kind_of, sleeve_of)

    # A shelf: the garments that hang on the same racks (body, sort, type)
    shelf_of, shelves = [], {}
    for kit, kind, rig in garments:
        cut = cut_of_model(model_of[kit])
        key = (rig, trees[rig].family(cut, kind, sleeve_of.get(cut)), kind)
        shelf_of.append(shelves.setdefault(key, len(shelves)))
    ranks = []
    for (rig, family, kind), shelf in shelves.items():
        fits = [(trees[rig].rank(node, family, kind), node) for node in trees[rig].items]
        fits = sorted((x for x in fits if x[0]), key=lambda x: ([-v for v in x[0]], x[1]))
        if not fits:
            sys.exit(f"{rig} {family} {kind}: no rack takes it")
        ranks += [(rig == "fr1", node, shelf, place) for place, (_, node) in enumerate(fits)]
    in_store = sorted({(int(r["stock_list"], 16), int(r["menu_label"], 16)) for r in stock})
    write_table(out, shelves, shelf_of, sorted(ranks), in_store)
    print(f"{len(garments)} garments, {len(shelves)} shelves, {len(ranks)} places on racks, "
          f"{len(in_store)} racks in stores")


def write_table(out, shelves, shelf_of, ranks, in_store):
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        w = f.write
        w("// GENERATED by tools/gen_garment_racks.py from the offline garment table and the runtime hash data of game\n")
        w("// build 1.0.2.1 - do not edit. The racks of the clothing stores the NPC garments hang on.\n")
        w("#pragma once\n\n#include <cstdint>\n\nnamespace extshops {\n\n")
        w("// The garments that hang on the same racks: body, sort of clothes, garment type (for the log).\n")
        w(f"inline constexpr const char* kGarmentShelfNames[{len(shelves)}] = {{\n")
        for key in shelves:
            w(f'    "{" ".join(key)}",\n')
        w("};\n\n// Per garment of kNpcGarments, in its order: its shelf.\n")
        w(f"inline constexpr uint16_t kGarmentShelfOf[{len(shelf_of)}] = {{\n")
        for i in range(0, len(shelf_of), 20):
            w("    " + ", ".join(str(s) for s in shelf_of[i:i + 20]) + ",\n")
        w("};\n\n// What a rack takes, sorted. place: 0 is the shelf's best rack; a store offers it on the best one it has.\n")
        w("struct RackShelf {\n    bool female;\n    uint32_t rack;\n    uint16_t shelf;\n    uint16_t place;\n};\n")
        w(f"inline constexpr RackShelf kRackShelves[{len(ranks)}] = {{\n")
        for female, node, shelf, place in ranks:
            w(f"    {{{str(female).lower()}, 0x{node:08X}u, {shelf}, {place}}},\n")
        w("};\n\n// The racks a clothing store has, by its stock list, sorted.\n")
        w("struct StoreRack {\n    uint32_t list;\n    uint32_t rack;\n};\n")
        w(f"inline constexpr StoreRack kStoreRacks[{len(in_store)}] = {{\n")
        for stock_list, node in in_store:
            w(f"    {{0x{stock_list:08X}u, 0x{node:08X}u}},\n")
        w("};\n\n} // namespace extshops\n")


if __name__ == "__main__":
    main()
