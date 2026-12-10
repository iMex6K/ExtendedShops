# ExtendedShops (AllStyles) 🚧 WIP

> ⚠️ **Work in progress.** This mod is experimental and under active development. Expect bugs, missing styles
> and the occasional crash. **Back up your saves before testing.**

A plugin for the **VISE loader** (Vice Script Engine) that makes every barber, hair salon and tattoo studio in
GTA VI offer every hairstyle, beard, hair colour, tattoo, piercing, nail and grillz style, including styles the
game normally locks or only gives to NPCs.

Current version: **0.9.3** · Game build **1.0.2.1** · Tested with **VISE 0.3.2**

## Screenshots

| | |
|---|---|
| ![NPC hairstyle in the salon's Special section](docs/screenshots/shop-3.jpg) | ![Another NPC hairstyle in Special](docs/screenshots/shop-4.jpg) |
| NPC hairstyles in the salon's "Special" section | A list of over 200 hairstyles instead of the usual selection |
| ![Salon menu](docs/screenshots/shop-2.jpg) | ![Back tattoo in the tattoo studio](docs/screenshots/shop-1.jpg) |
| Lucia in the salon wearing an NPC hairstyle | Tattoo studio with the extended "Signature" list |

## Features

- **Unlock locked styles**: styles that need a magazine, a story chapter or an edition can be bought right away.
- **Whole shop lists**: every shop shows all entries its lists know, not just the usual ones.
- **NPC styles in shops**: styles the game only puts on NPCs (hairstyles, beards, tattoos, make-up, brows, nails,
  grillz, hair colours) show up as extra entries. NPC hairstyles are in the barber's "Special" section, everything
  else sits next to items of the same kind.
- **Gang face tattoos**: nine invisible NPCs are spawned below the player so the game loads the 30 face tattoos.
  They then appear in the tattoo studio under "Signature".
- **NPC piercings** in the tattoo studios' piercing sections.
- **Bought NPC styles stay on**: for each NPC style the mod creates a copy of a real item of the same kind, so the
  game treats it like a purchased style.
- **Hot reload**: `AllStyles_core.dll` can be replaced while the game is running; the small loader picks up the
  new version automatically.
- **Menu**: toggles in the VISE menu (**F4** → *Extensions & Custom Menus* → *AllStyles*).
- *(Experimental)* Jason's styles in Lucia's shops and vice versa.

## Installation

Requirements: GTA VI 1.0.2.1 with a working **VISE loader** (≥ 0.3.1, 0.3.2 recommended) including the
`vise-menu.asi` plugin (for the F4 menu).

1. Download `AllStyles.asi` and `AllStyles_core.dll` from the [Releases page](../../releases).
2. Copy them into your game's VISE `bin\` folder:

   ```
   bin\
   └─ plugins\
      ├─ AllStyles.asi            ← small loader (loaded by VISE)
      └─ AllStyles\
         └─ AllStyles_core.dll    ← the actual mod
   ```

3. Start the game. On first start the mod creates `plugins\AllStyles\AllStyles.ini`.
4. Load into the game, press **F4** → *Extensions & Custom Menus* → *AllStyles* and set the toggles as you like.
5. Visit a barber or tattoo studio. The extra lists are built about 30 seconds after loading. If you opened a shop
   too early, just close it and open it again.

**Updating:** copy the new `AllStyles_core.dll` over the old one, even while the game is running. Changes to the
item tables (new NPC styles, templates) only take effect after restarting the game.

**Uninstalling:** delete `plugins\AllStyles.asi` and the `plugins\AllStyles\` folder.

### Files in `plugins\AllStyles\`

| File | Purpose |
|---|---|
| `AllStyles.ini` | Settings (read when the game starts) |
| `AllStyles.log` / `AllStyles.previous.log` | Log of the current and the previous session; please include it with bug reports |
| `AllStyles_templates.txt` | Written by the mod: which template each bought NPC style uses |
| `live\` | Working copy of the core DLL (hot reload), can be ignored |

### Settings (`AllStyles.ini`)

| Key | Default | Meaning |
|---|---|---|
| `enabled` | 1 | 0 turns the whole mod off |
| `unlock_locked_styles` | 1 | Magazine/story/edition styles can be bought |
| `whole_shop_lists` | 1 | Every shop shows all items of its lists |
| `cross_character` | 0 | *Experimental*: the other character's styles (many look wrong) |
| `npc_hair` | 1 | NPC styles as extra shop entries |
| `keep_npc_hair` | 1 | A chosen NPC hairstyle stays on |
| `book_npc_hair` | 1 | Bought NPC styles are booked into the inventory |
| `force_npc_purchase` | 0 | *Experimental, may crash*: let NPC styles pass the purchase check |
| `face_tattoo_npcs` | 1 | Spawn invisible NPCs for the face tattoos |
| `groups` | all | Which kinds to open: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

## Known limitations

- **Most NPC hairstyles are not real items.** The game has no shop entry for them, so the mod adds copies of real
  items. Not every NPC hairstyle fits the player character (floating or clipped hair happens).
- **Saving/loading of NPC styles is still being fixed.** Bought NPC hairstyles, beards and face tattoos may be gone
  after loading a save.
- **NPC beards** are partly still hidden in the barber lists; only the beard colours show reliably.
- **NPC brows and make-up** have no real items in the game and can't be bought.
- **Streamed content varies**: which NPC styles are available depends on what the game has loaded in that session.
- The nine invisible face-tattoo NPCs exist for the whole session. If missions misbehave, set
  `face_tattoo_npcs=0`.
- Game build **1.0.2.1** only: the mod uses fixed addresses in the game and won't work with other versions.

## Building

With MinGW-w64 on Linux, WSL or MSYS2:

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh
```

Output: `build/AllStyles.asi` (loader) and `build/AllStyles_core.dll` (mod).

The scripts in `tools/` generate the tables in `src/*.hpp` from game data dumps. Those dumps (and the game data
itself) are not part of this repository. A normal build doesn't need them; the generated headers are checked in.

| Folder | Contents |
|---|---|
| `src/` | The mod (hooks, rules, virtual items, menu) |
| `loader/` | Small VISE plugin loader for hot reload |
| `tools/` | Python generator scripts for the style tables |
| `research/` | Research code, not part of the build |
| `third_party/` | MinHook and VISE SDK headers |

## Third-party

- [MinHook](https://github.com/TsudaKageyu/minhook): BSD-2-Clause, see `third_party/minhook/LICENSE.txt`
- [VISE](https://github.com/letilav0/VISE) SDK headers: MIT, see `third_party/vise/LICENSE`. The method used to
  spawn the invisible NPCs follows the approach of VISE's `vise-menu`.
