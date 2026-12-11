# ExtendedShops 🚧 WIP

**Every style in every shop.** Barbers, hair salons, nail salons and tattoo studios in GTA VI offer every
hairstyle, beard, hair colour, tattoo, piercing, nail and grillz style for Jason and Lucia, including the ones the
game locks behind magazines, story chapters, editions and packs, and the ones it only gives to NPCs.

Everything comes from the game's own data and shows up in the game's own shop menus. There is no extra menu: you
walk into a barber and the lists are simply longer.

> ⚠️ **Work in progress.** Expect bugs, missing styles and the occasional crash. **Back up your saves before
> testing.**

> Single-player mod. Not affiliated with or endorsed by Rockstar Games or Take-Two.

Version **0.21.0** · Game build **1.0.2.1** · Built for **VISE 0.4.0**

## Screenshots

| | |
|---|---|
| ![NPC hairstyle in the salon's Special section](docs/screenshots/shop-3.jpg) | ![Another NPC hairstyle in Special](docs/screenshots/shop-4.jpg) |
| NPC hairstyles in the salon's "Special" section | Over 200 hairstyles instead of the usual selection |
| ![Salon menu](docs/screenshots/shop-2.jpg) | ![Back tattoo in the tattoo studio](docs/screenshots/shop-1.jpg) |
| Lucia in the salon wearing an NPC hairstyle | Tattoo studio with the extended "Signature" list |

## Features

- **Locked styles open:** styles that need a magazine, a story chapter, an edition or a pack can be bought right away
- **Whole shop lists:** every shop offers everything any shop of its kind sells
- **NPC styles as shop items:** about 1,300 styles the game only puts on NPCs: hairstyles (in the barber's
  "Special" section), beards and moustaches, hair and beard colours, tattoos, piercings, make-up, brows, nails and
  grillz, each next to the shop items of the same kind, with the right camera and pose
- **Gang face tattoos:** the 30 NPC face tattoos appear in the tattoo studio under Head & Neck, "Signature"
- **Bought NPC styles stay:** they are booked into the inventory like real styles
- **Put back on after loading:** the mod also remembers what you bought and dresses you again after a save is
  loaded (can be switched off)
- **Settings in the F4 menu** (vise-menu) and in an ini file
- **Updates without restarting:** with VISE's plugin watch a new `ExtendedShops.asi` can be copied in while the
  game runs
- *(Experiment)* Jason's styles in Lucia's shops and the other way round

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running on a LarpCity-based emulator (tested with CNF / LarpCity v1.2.6)
- [VISE](https://github.com/letilav0/VISE) **0.4.0** or newer, with `vise-menu.asi` for the F4 menu page (optional)

## Installation

1. Download the latest release (or build it yourself, see below).
2. Copy the contents of the `bin` folder into your emulator's `bin` folder (the folder with `vise.ini`):

   ```
   bin\plugins\ExtendedShops.asi        the mod
   bin\plugins\ExtendedShops\logo.png   picture for the tiles of NPC styles
   bin\plugins\ExtendedShops\symbol.png the small mark on those tiles
   ```

3. Start the game. `bin\plugins\ExtendedShops\ExtendedShops.log` should start with `ExtendedShops 0.21.0`.
4. Visit a barber or a tattoo studio. The extra lists are complete about 30 seconds after the game has loaded;
   if a list looks short, leave the menu and open it again.

**Updating:** close the game and copy the new `ExtendedShops.asi` over the old one. With `enable_plugin_watch = true`
in `vise.ini` this also works while the game runs: VISE notices the change and swaps the new version in. The item
tables are only extended once per game session, so changes to them need a game restart.

**Coming from 0.16 or older:** the mod is a single file now. Close the game and delete
`bin\plugins\ExtendedShops\ExtendedShops_core.dll` and the folder `bin\plugins\ExtendedShops\live\`; your settings
and bought styles in `bin\plugins\ExtendedShops\` stay.

**Coming from AllStyles** (the mod's earlier name): close the game, delete `bin\plugins\AllStyles.asi`, install as
above. Your settings are taken over from `plugins\AllStyles\AllStyles.ini` on the first start; the old folder can be
deleted afterwards.

**Uninstalling:** delete `bin\plugins\ExtendedShops.asi` and the folder `bin\plugins\ExtendedShops\`.

## Settings

In game: **F4** → *Extensions & Custom Menus* → *ExtendedShops*. The same switches, and a few more, are in
`bin\plugins\ExtendedShops\ExtendedShops.ini`, which the mod writes with comments on the first start.

| Key | Default | Meaning |
|---|---|---|
| `enabled` | 1 | 0 switches the whole mod off |
| `unlock_locked_styles` | 1 | Magazine, chapter, edition and pack styles can be bought |
| `whole_shop_lists` | 1 | A shop offers every style its lists know, not only the known hair and tattoo items |
| `cross_character` | 1 | The other character's styles, in a tab of their own named after that character (some are made for one body and can look wrong on the other) |
| `npc_styles` | 1 | NPC styles as extra shop items |
| `logo` | 1 | Tiles of NPC styles, which have no picture in the game, show `logo.png` from the mod's folder (PNG, at most 512 x 512; your own picture works too) |
| `mod_symbol` | 0 | With the logo: `symbol.png` from the mod's folder is laid over the logo's bottom right corner. The game's yellow tag is still drawn at the same place. |
| `logo_size` | 75 | How much of the tile the logo fills, in percent (20 to 100). Takes effect after a game restart. |
| `npc_tab` | 1 | The barbers get a tab of their own for the NPC hairstyles (title: `npc_tab` in `[Texts]`); 0: they are in "Special" |
| `book_npc_styles` | 1 | A bought NPC style goes into the inventory like a real one |
| `redress_after_load` | 1 | Bought NPC styles are put back on after loading a save and after the game dresses the player again (shops, wardrobe) |
| `npc_outfits` | 1 | Keeps one outfit of about 130 NPC models loaded: together they hold every NPC style the game only has while such an NPC is around |
| `face_tattoos` | 1 | With `npc_outfits=0`: keeps at least the outfits loaded that hold the gang face tattoos |
| `missing_tabs` | 1 | With `cross_character=1`: a shop also gets the menu tabs only the other character's shop has (Lucia's barber: Facial Hair Style, Facial Hair Color; Jason's: Makeup) |
| `partner_tab` | 1 | With `missing_tabs=1`: the other character's styles are not mixed into a shop's own tabs; every row of tabs gets one more tab for them, named after that character (`jason_tab`, `lucia_tab` in `[Texts]`) |
| `remove_entry` | 1 | Barbers and tattoo studios get one more menu entry, "Remove Mod Styles", with one tile that takes every bought NPC style off the character again; nothing is charged (texts: `remove_entry`, `remove_tab`, `remove_tile`, `removed_message` in `[Texts]`) |
| `other_look_mods` | 1 | When another mod puts a look on the player (a character editor, a trainer's wardrobe), the mod stops putting bought NPC styles back on for the rest of the game session and says so in the shops (text: `other_mod_message` in `[Texts]`) |
| `start_message` | 1 | A few seconds after the game has loaded, one of the game's message cards with the logo says the mod is loaded (text: `start_message` in `[Texts]`); without the logo it is the game's hint box |
| `developer` | 0 | For development: extra diagnostic lines in the log and a menu action that writes the data the generators in `tools/` read |
| `groups` | all | Kinds of styles to open: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

Menu actions: **Put kept NPC styles on now** dresses you with the NPC styles you bought, **Forget kept NPC styles**
empties that list.

### Files in `bin\plugins\ExtendedShops\`

| File | Purpose |
|---|---|
| `ExtendedShops.ini` | Settings |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log of this and the last session. Please attach it to bug reports. |
| `KeptStyles.txt` | NPC styles you bought, per character (for putting them back on after loading) |
| `catalog.txt` | Shop lists and items the mod learned while you played |

## Known limitations

- **Saved games:** the save keeps bought NPC styles, but the game dresses the player before some of their kits
  are streamed in (hair colours, face tattoos). `redress_after_load` has the game load the look again a few
  seconds after loading and puts a kept style back on whenever the player no longer wears it.
- **Not every NPC style fits:** NPC hairstyles are made for NPC heads, some float or clip on Jason and Lucia.
- **NPC brows and make-up** have no shop item of their kind in the game, so they can't be bought.
- **Streamed content varies:** NPC styles whose kit the game has not loaded yet appear once it has.
- **Game build 1.0.2.1 only.** The mod checks every address it touches and switches the affected feature off
  when the code does not match, but it will not do anything useful on other builds.

## How it works

The shops ask the game a few questions through natives: which items does this list hold, is this item sold here,
is it unlocked. ExtendedShops hooks those natives, lets the game answer first and then turns a "no" into a "yes"
for style items, or hands back a longer list.

**NPC styles** are styles (kits) no shop sells. In this game an item's key is its kit hash, so an item with an NPC
kit's hash as key shows that NPC style, if the item database accepts it. The mod makes it accept it in two ways:

1. Every ITEMDATABASE, INVENTORY and UNLOCK native that gets an NPC style's key is answered for a real item of the
   same kind (the template) instead, and item info handed back names the NPC key again.
2. At game start, before a saved game is loaded, the mod copies the template's entries in the game's item tables
   for every NPC style, with the key changed. From then on the inventory books, saves and dresses an NPC style like
   a real one.

**Face tattoos** only exist in the game's kit store while an outfit that holds them is loaded. Nine NPC models
together hold all 30, so the mod asks the game to load one outfit of each and keeps those requests. No NPC is
created.

**Names:** an NPC style has no name in the game. The mod gives each one a numbered name of its own ("NPC Hairstyle
17", "NPC Face Tattoo 3") through UI data of its own in the item tables and a hook on the game's text lookup. The
badge above a mod item's name (where the game writes "EXCLUSIVE" or a pack's name) and the name in the line "Part
of ..." are `mod_name` in the `[Texts]` section of the ini. They are set per item where the menu binds its texts, so
the game's own Ultimate Edition items keep their texts.

**Putting styles back on** after loading works like the game's own shops do it: copy the player's look into an
outfit collection, put the kept styles into it, let the game load it and apply it to the player.

| File | Purpose |
|---|---|
| `plugin_main.cpp` | Plugin entry, log, vise-menu page, tick |
| `config.cpp` | The ini, taking over an old `AllStyles.ini` |
| `style_rules.cpp`, `catalog_file.cpp` | Which lists are style lists and which items they get (no game code) |
| `native_hooks.cpp` | Hooks on the shop natives and on the unlock checks and the item lookup |
| `native_aliases.cpp` | NPC style keys in the item natives, purchase and preview watch |
| `item_tables.cpp` | Copies template entries into the item tables for every NPC style |
| `kept_styles.cpp` | Remembers bought NPC styles and puts them back on after loading |
| `npc_outfits.cpp`, `npc_kit_models.hpp` | Keeps the NPC outfits loaded that hold NPC styles (which models: generated from the game's character kit files) |
| `start_message.cpp`, `hud_card.cpp` | The "mod is loaded" message after the game has loaded: a message card of the game with the logo, or the hint box (`VISE::_SHOW_HINT`) |
| `item_texts.cpp` | Names of the NPC styles ("NPC Hairstyle 17") and the game text lookup that shows them |
| `character_kit_scan.cpp` | Developer: lists the kits in extracted character kit files for `tools/` |
| `hook_times.cpp` | Developer: time spent in the mod's hooks, logged when it is noticeable |
| `game_calls.cpp`, `game_image.cpp` | Finding the game image, calling native handlers directly |
| `virtual_items.cpp` | Which NPC style borrows from which real item |
| `style_dump.cpp` | Developer data for the generators |
| `*_items.hpp`, `virtual_*.hpp`, `catalog_seed.hpp`, `alias_sites.hpp` | Generated tables (see `tools/`) |

## List of styles

The full list of styles the mod offers is in [docs/styles](docs/styles/README.md), by kind (the game's own items with the shops that get them, and every NPC style with the NPC models that wear it).

## Notes for other modders

Everything we learned on the way, with the exact hashes and offsets, is in
[`docs/modding-notes.md`](docs/modding-notes.md). The short version:

- **Shop lists** come from `_ITEMDATABASE_GET_ITEM_SOURCE_LIST` (a span of 8-byte entries) and the menu tree from
  `_ITEMDATABASE_GET_ITEM_SET_ENTRIES` (24-byte entries, item key first). Handing back your own span works, as long
  as the memory stays alive: scripts keep the view for a while.
- **Kit hash == item key.** A shop previews an item by putting `0x44E21C90 << 32 | key` into an outfit collection.
- **The shop menu filters entries** whose item record does not belong to the list. A virtual item has to borrow the
  record of an item from the same list, not just of the same kind.
- **Purchases** are refused by a transaction unlock check (RVA `0x2EC3CA0`) with `B1362542` (item not unlocked) or
  `1AE73071` (required pack missing). Forcing `_INVENTORY_VALIDATE_ITEM_LIST` alone books nothing.
- **Item tables** are sorted arrays with a 16-bit count: object A (`0xABB9AA8`) +0x18 items, +0x30 item extras,
  object B (`0xABB75A0`) +0x58 item definitions. A new item needs entries in all three. Extend them once at start;
  inserting while the game runs froze it.
- **Face tattoos and other NPC-only kits** are only in the kit store while an NPC wearing them exists.
  `REQUEST_MODEL` alone does not load character kits.

## Building

With MinGW-w64 (Linux, WSL or MSYS2):

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh       # -> build/ExtendedShops.asi
```

GitHub Actions builds every push and pull request and uploads a ready-to-copy `bin` folder as an artifact.

The tables in `src/*.hpp` are generated by the Python scripts in `tools/` from game data and from data the mod
writes with `developer=1`. Neither is part of this repository; a normal build doesn't need them.

## Kurzanleitung (Deutsch)

1. Inhalt des `bin`-Ordners aus dem Release in den `bin`-Ordner des Emulators kopieren (dort, wo `vise.ini` liegt).
2. Wer AllStyles hatte: vorher bei geschlossenem Spiel `bin\plugins\AllStyles.asi` löschen. Die Einstellungen
   werden übernommen.
3. Spiel starten, zu einem Friseur oder Tattoostudio gehen. Einstellungen: **F4** → *Extensions & Custom Menus* →
   *ExtendedShops*.

## Credits

Made by iMex6K, built with the help of Claude. Thanks to the authors of VISE, MinHook, the Z-ROX trainer data
and gta6-runtime-hashes. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Licensed under the [GNU General Public License v3.0](LICENSE) (the style tables are derived from GPL-3.0 data).
