<p align="center">
  <img src="docs/images/banner.jpg" alt="ExtendedShops for GTA VI" width="100%">
</p>

<h1 align="center">ExtendedShops for GTA VI</h1>

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="https://img.shields.io/github/v/release/iMex6K/ExtendedShops?style=for-the-badge&label=release&color=ff5c96" alt="Latest release"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/releases"><img src="https://img.shields.io/github/downloads/iMex6K/ExtendedShops/total?style=for-the-badge&label=downloads&color=ffb347" alt="Downloads"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/iMex6K/ExtendedShops/build.yml?branch=main&style=for-the-badge&label=build" alt="Build status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/iMex6K/ExtendedShops?style=for-the-badge&color=8a5cff" alt="License"></a>
  <br>
  <img src="https://img.shields.io/badge/GTA%20VI-1.0.2.1-1f1f2e?style=for-the-badge" alt="GTA VI 1.0.2.1">
  <a href="https://github.com/letilav0/VISE"><img src="https://img.shields.io/badge/VISE-0.4.0%2B-1f1f2e?style=for-the-badge" alt="VISE 0.4.0+"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/stargazers"><img src="https://img.shields.io/github/stars/iMex6K/ExtendedShops?style=for-the-badge&color=ffd678" alt="Stars"></a>
</p>

<p align="center"><b>English</b> | <a href="README.de.md">Deutsch</a></p>

<p align="center"><b>Wear what the NPCs wear.</b> 1,630 hairstyles, beards, colours, make-up, tattoos, piercings,
nails and grillz that GTA VI only ever puts on NPCs, now for sale in the barber, the tattoo studio and the nail salon,
for Jason and Lucia.</p>

The streets of Leonida are full of looks you can't get: the gang members' face tattoos, the hairstyles of the people
on the street, beards, brows and make-up no shop sells. **ExtendedShops turns every one of them into a normal
shop item.** They sit next to the game's own styles, with their own **NPCs** tab at the barber, a name, the mod's logo
on their tile, the right camera, and they stay on your character like anything you bought.

**Made to feel like part of the original game.** There is no complicated extra menu: everything lives in the real
shops, looks and works like the game's own, and is designed to blend into normal play instead of feeling like a
cheat.

On top of that the mod opens up everything the game itself hides in its shops: styles locked behind magazines, story
chapters, editions and packs, the selection of every other branch, and the other character's half of the styles.

- 💇 **NPC styles for you:** 1,630 looks that were NPC-only, bought, kept and saved like any other style.
- 🛍️ **Built into the game's own shops:** no overlay, no extra menu, no hotkeys. You sit down in the chair and the
  lists are longer, with new tabs that look and work like the game's own.
- 🤝 **Made to live next to other mods:** when a character editor or trainer dresses your character, ExtendedShops
  notices it and steps back instead of fighting it. Hooks that other mods already placed are chained, not replaced.

<p align="center">
  <a href="#install">Install</a> · <a href="#your-choice">Your choice</a> · <a href="#settings">Settings</a> · <a href="#known-issues">Known issues</a> · <a href="#found-a-bug">Report a bug</a> · <a href="#for-modders">For modders</a>
</p>

> Single-player mod. Not affiliated with or endorsed by Rockstar Games or Take-Two.

## Contents

- [In numbers](#in-numbers)
- [Your choice](#your-choice)
- [Screenshots](#screenshots)
- [Features](#features)
- [Installation](#installation)
  - [Requirements](#requirements)
  - [Install](#install)
  - [Updating](#updating)
  - [Uninstalling](#uninstalling)
- [Using it in game](#using-it-in-game)
  - [Removing the mod's styles again](#removing-the-mods-styles-again)
- [Settings](#settings)
  - [Switches](#switches)
  - [Texts](#texts)
  - [Logo and symbol](#logo-and-symbol)
  - [Files](#files)
- [Other mods](#other-mods)
- [Known issues](#known-issues)
- [Found a bug?](#found-a-bug)
- [All styles at a glance](#all-styles-at-a-glance)
- [For modders](#for-modders)
  - [How it works](#how-it-works)
  - [Notes for other modders](#notes-for-other-modders)
  - [Building](#building)
- [Copyright and notes](#copyright-and-notes)
- [Credits and license](#credits-and-license)

## In numbers

| | |
|---|---:|
| **NPC styles as new shop items** | **1,630** |
| &nbsp;&nbsp;Hairstyles | 298 |
| &nbsp;&nbsp;Piercings | 255 |
| &nbsp;&nbsp;Make-up | 218 |
| &nbsp;&nbsp;Nails | 190 |
| &nbsp;&nbsp;Hair colours | 184 |
| &nbsp;&nbsp;Brows | 158 |
| &nbsp;&nbsp;Beard colours | 118 |
| &nbsp;&nbsp;Beards and moustaches | 98 |
| &nbsp;&nbsp;Tattoos | 75 |
| &nbsp;&nbsp;Gang face tattoos | 30 |
| &nbsp;&nbsp;Grillz | 6 |
| **Game styles added to shops that did not sell them** (other character's styles, styles no shop sells) | **1,337** |
| **New in the shops, in all** | **almost 3,000** |

Plus every magazine, chapter, edition and pack style unlocked. The full lists are in [`docs/styles`](docs/styles).

## Your choice

Out of the box every shop sells every new style, and they cost money like the game's own. The settings let you change
that, for example to give every shop its own range like in the original game:

| | Default | Your choice |
|---|---|---|
| **Shop spread** | Every shop sells every style the mod adds | `all_styles_everywhere=0`: like in the original game, each shop sells a fixed part (about 40 %), chosen by where the shop is and always the same, so it pays to visit other shops |
| **Prices** | An NPC style costs what the game's own style it is based on costs, so prices stay close to the originals | `prices=0`: NPC styles are free |
| **Jason ↔ Lucia** | The other character's styles are in your shops, in a tab of their own | `partner_tab=0`: mixed into your own tabs; `cross_character=0`: kept separate |
| **Remove Mod Styles** | An entry in the shops takes the mod's styles off again in one go (see [below](#removing-the-mods-styles-again)) | `remove_entry=0`: no extra entries |

Change these in the <kbd>F4</kbd> menu (*Extensions & Custom Menus* → *ExtendedShops*) or in `ExtendedShops.ini`; every switch is listed under [Settings](#settings).

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/shop-3.jpg" alt="NPC hairstyle in the hair salon"><br><sub>An NPC hairstyle in the hair salon</sub></td>
    <td width="50%"><img src="docs/screenshots/shop-4.jpg" alt="Another NPC hairstyle"><br><sub>Another NPC hairstyle</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/shop-2.jpg" alt="Hair salon menu"><br><sub>Over 200 hairstyles instead of the usual selection</sub></td>
    <td width="50%"><img src="docs/screenshots/shop-1.jpg" alt="Back tattoo in the tattoo studio"><br><sub>The extended tattoo lists</sub></td>
  </tr>
</table>

<!-- More screenshots to add: the NPCs tab with the logo tiles, a gang face tattoo, the "Remove Mod Styles" entry,
     the Jason / Lucia partner tab, the F4 menu page. -->

## Features

- **1,630 NPC styles as shop items:** hairstyles, beards and moustaches, hair and beard colours, brows, make-up,
  tattoos, piercings, nails and grillz that the game only puts on NPCs. Each sits next to the shop items of the same
  kind, with the right camera and pose. NPC hairstyles, hair colours, make-up, nails, piercings and the tattoos of
  each body zone get tabs of their own (**NPCs**)
- **Gang face tattoos:** the 30 NPC face tattoos in the tattoo studio under Head & Neck
- **Always available:** the mod keeps one outfit of about 200 NPC models loaded, so NPC styles are in the shop even
  when no NPC wearing them is around (no NPC is spawned for that)
- **Names, logo and badge:** NPC styles get readable names ("NPC Hairstyle 12"), the ExtendedShops logo on their tile
  instead of an empty picture, and the mod's name where the game shows a pack name
- **Locked styles open:** styles that need a magazine, a story chapter, an edition or a pack can be bought right away
- **Every style in every shop,** or, if you prefer, shops with their own range like in the original game: each sells
  its own fixed part of the new styles
- **Real prices:** NPC styles cost what the game's own style they are based on costs (or nothing, if you prefer)
- **Whole shop lists:** every branch offers everything any shop of its kind sells
- **Both characters' styles:** Jason's styles in Lucia's shops and the other way round, with the menu tabs only the
  other character's shop has (Lucia gets Facial Hair and Shaves, Jason gets Makeup) and an extra **Jason** / **Lucia**
  tab per row, so the other character's styles don't get mixed into your own lists
- **Bought styles stay:** NPC styles are booked into the inventory like real ones, and the mod puts them back on after
  a save is loaded and after the game dresses the player again
- **Compatible with other mods:** when a character editor or trainer dresses the player, ExtendedShops stops
  putting its styles back on for that session instead of fighting it, and hooks other mods placed are chained
- **Everything inside the normal shop menus:** no overlay or extra window; new tabs and tiles look like the game's own
- **"Remove Mod Styles":** entries of the mod's own in the barbers', tattoo studios' and nail salon's menus that take
  the mod's styles off your character again (handy after one tattoo too many)
- **Settings in the F4 menu** (vise-menu) and in a commented ini file; every text the mod shows can be changed
- **Updates while the game runs** with VISE's plugin watch

## Installation

### Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running on a LarpCity-based emulator (tested with CNF / LarpCity v1.2.6)
- [VISE](https://github.com/letilav0/VISE) **0.4.0** or newer
- Optional: `vise-menu.asi` (comes with VISE) for the settings page in the F4 menu

### Install

1. Download the latest [release](https://github.com/iMex6K/ExtendedShops/releases/latest) (or build it yourself,
   see [Building](#building)).
2. Copy the contents of the `bin` folder into your emulator's `bin` folder (the folder with `vise.ini`):

   ```
   bin\plugins\ExtendedShops.asi                 the mod, loaded by VISE
   bin\plugins\ExtendedShops\logo.png            picture for the tiles of NPC styles
   bin\plugins\ExtendedShops\symbol.png          optional small symbol over the logo
   ```

3. Start the game. A few seconds after loading, the game's hint box says that ExtendedShops is loaded, and
   `bin\plugins\ExtendedShops\ExtendedShops.log` starts with the version number. If neither happens, check
   `bin\vise.log`: it lists the plugins VISE loaded, so you can see whether `ExtendedShops.asi` was among them.
4. Visit a barber, hair salon, nail salon or tattoo studio. The NPC styles are complete about a minute after the game
   has loaded; if a list looks short, leave the menu and open it again.

The mod writes `ExtendedShops.ini` with comments into `bin\plugins\ExtendedShops\` on the first start.

> [!TIP]
> Something not working? `ExtendedShops.log` in the same folder says what the mod did and why. See
> [Found a bug?](#found-a-bug) for what to send.

### Updating

Close the game and copy the new `ExtendedShops.asi` over the old one. With `enable_plugin_watch = true` in `vise.ini`
you can also replace it while the game runs; VISE swaps the new version in. The game's item tables are only extended
once per session, so new styles need a game restart either way.

### Uninstalling

1. Recommended: in game, use [Remove Mod Styles](#removing-the-mods-styles-again) in the barber and the tattoo studio
   for Jason and for Lucia and save, so your saves don't keep NPC styles that the game can't show without the mod.
2. Close the game and delete `bin\plugins\ExtendedShops.asi` and the folder `bin\plugins\ExtendedShops\`.

## Using it in game

There is no extra menu to learn. Walk into a shop, sit down and browse:

| Shop | What's new |
|---|---|
| Barber / hair salon | Every hairstyle, beard, colour and make-up of the game, an **NPCs** tab with the NPC hairstyles, NPC colours, brows, beards and make-up next to the real ones, a **Jason** or **Lucia** tab for the other character's styles, **Remove Mod Styles** in the main list |
| Tattoo studio | Every tattoo, piercing and grillz, NPC tattoos and piercings, the gang face tattoos under Head & Neck, the other character's tattoos, **Remove Mod Tattoos / Piercings / Grillz** beside Grillz |
| Nail salon | Every nail style, plus an **NPCs** tab with the NPC nails |

NPC styles show the mod's logo on their tile and its name as badge, so you can always tell them from the game's own.
By default every shop has all of them. With `all_styles_everywhere=0` every shop has its own part: another branch of
the same shop has others.

### Removing the mod's styles again

The shops get entries of the mod's own, each with a single tile (`remove_entry=0` switches them off from the next game
start):

| Shop | Entry | Takes off |
|---|---|---|
| Barber / hair salon | **Remove Mod Styles**, in the main list | hair, beards, brows and make-up |
| Tattoo studio | **Remove Mod Tattoos**, **Remove Mod Piercings**, **Remove Mod Grillz**, beside Grillz | one kind each; tattoos and piercings have a second tile that takes off **all** of them, the game's own too |
| Nail salon | **Remove Mod Nails**, a tab (also needs `remove_nails_entry=1`) | nails |

Highlight the tile to preview yourself without those styles, buy it (free) to take them off. NPC styles leave the
mod's list for this character; the other character's styles stay in your inventory but are taken off (the game never
deletes a style it sold you). NPC styles your character wears without the mod knowing them (from an older save, for
example) come off too. Real shop items of your own character are only taken off by the second tile in the tattoo
studio (**Remove All Tattoos**, **Remove All Piercings**); they stay yours.

## Settings

In game: <kbd>F4</kbd> → *Extensions & Custom Menus*. ExtendedShops has two pages there:

- **ExtendedShops**: the shop switches (**ExtendedShops is on**, **Shops sell locked styles**, **Shops sell NPC styles**,
  **Shops sell the other character's styles**, **NPC styles have prices**, **Every shop has every style**) and the random look
  (**Random look**, **Random look: new look now**, **Random look changes on its own**, **Random look includes a beard**).
- **ExtendedShops - Debug & Developer**: **Worn styles panel is shown** (lists everything you wear, for bug reports). With
  `developer=1` in the ini it also has the developer tools (**Dev: ...**).

Everything else is in `bin\plugins\ExtendedShops\ExtendedShops.ini`. Changes in the ini are read at the next game
start.

### Switches

Section `[ExtendedShops]`. `1` = on, `0` = off.

| Key | Default | Meaning |
|---|:---:|---|
| `enabled` | 1 | `0` switches the whole mod off |
| `unlock_locked_styles` | 1 | Magazine, chapter, edition and pack styles can be bought |
| `whole_shop_lists` | 1 | Every branch offers every style of its kind |
| `cross_character` | 1 | Jason's styles in Lucia's shops and the other way round. Some styles are made for one body and can look wrong |
| `missing_tabs` | 1 | With `cross_character`: a shop also gets the tabs only the other character's shop has |
| `partner_tab` | 1 | With `missing_tabs`: the other character's styles go into an extra tab per row (**Jason** / **Lucia**) instead of being mixed in |
| `npc_styles` | 1 | NPC styles as extra shop items |
| `npc_tab` | 1 | NPC hairstyles (barber) and NPC nails (nail salon) get a tab of their own; `0` puts them into *Special* and the salon's own tabs |
| `npc_kind_tabs` | 1 | More NPC tabs: hair colours and make-up at the barber, every tattoo zone and the piercings in the tattoo studio. The NPC styles then leave the game's own tabs. Grillz and beard colours have no NPC tab yet |
| `npc_outfits` | 1 | Keeps one outfit of about 200 NPC models loaded so every NPC style is available. `0` saves memory, but many NPC styles only appear when an NPC wearing them is nearby |
| `face_tattoos` | 1 | Keeps the outfits loaded that hold the 30 gang face tattoos |
| `book_npc_styles` | 1 | A bought NPC style goes into the inventory like a real one |
| `redress_after_load` | 1 | The mod remembers bought NPC styles itself and puts them back on after loading a save |
| `all_styles_everywhere` | 1 | 0: like in the game itself, every shop has its own range. Each shop sells a fixed part (about 40 %) of the styles the mod adds, chosen by where the shop is, the same in every session. 1: every shop sells all of them. The game's own styles are not changed |
| `prices` | 1 | An NPC style costs what the shop item it stands on costs. 0: NPC styles are free. The game's own styles keep their prices |
| `price_range` | 0 | Experimental. With prices on, an NPC style costs what one fixed game style of the same kind costs, so prices differ. |
| `remove_entry` | 1 | Menu entries that take the mod's styles off the current character again, one at the barbers (hair, beards, brows, make-up) and three in the tattoo studios (tattoos, piercings, grillz) |
| `remove_all_tiles` | 1 | With `remove_entry`: **Remove Mod Tattoos** and **Remove Mod Piercings** get a second tile that takes off every tattoo or piercing, the game's own too (they stay in your inventory) |
| `remove_nails_entry` | 0 | In test: with `remove_entry` on, the nail salon gets such an entry too (a tab with one tile) |
| `other_look_mods` | 1 | Steps back when another mod dresses the player (see [Other mods](#other-mods)) |
| `logo` | 1 | Tiles of NPC styles show `logo.png` |
| `mod_symbol` | 0 | Lays `symbol.png` over the logo's bottom right corner |
| `start_message` | 1 | Hint box a few seconds after loading that says the mod is loaded |
| `ready_message` | 1 | A second message once all NPC styles are loaded after the game start |
| `developer` | 0 | For development: extra log lines and a menu action that writes data for the generators in `tools/` |
| `groups` | all | Kinds of styles to open: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

### Texts

Section `[Texts]`. Every text the mod shows in the game can be changed here, for example to translate it or to give
the mod another name.

<details>
<summary>All texts and their defaults</summary>

| Key | Default |
|---|---|
| `mod_name` | `ExtendedShops` (badge and source line of NPC styles, title of the start message) |
| `npc_tab` | `NPCs` |
| `jason_tab`, `lucia_tab` | `Jason`, `Lucia` |
| `remove_entry`, `remove_tile` | `Remove Mod Styles` (barber's menu entry), `Remove all mod styles` (its tile) |
| `remove_tattoos`, `remove_piercings`, `remove_grillz` | `Remove Mod Tattoos`, `Remove Mod Piercings`, `Remove Mod Grillz` (tattoo studio's menu entries) |
| `remove_nails` | `Remove Mod Nails` (nail salon's tab) |
| `remove_all_tattoos`, `remove_all_piercings` | `Remove All Tattoos`, `Remove All Piercings` (the second tiles) |
| `removed_message` | `The mod's styles were taken off this character.` |
| `start_message` | `Version {version} loaded` (`{version}` = the mod's version) |
| `ready_message` | `All {count} NPC styles are ready` (`{count}` = number of NPC styles loaded) |
| `other_mod_message` | `Another mod changes the character's look. Bought NPC styles are not put back on until the game is restarted.` |

</details>

### Logo and symbol

`logo.png` and `symbol.png` in `bin\plugins\ExtendedShops\` can be replaced with your own pictures (PNG, square,
transparent, at most 512 × 512). A changed file is used from the next game start. The logo's source and generator are
in [`assets/logo`](assets/logo).

### Files

All in `bin\plugins\ExtendedShops\`:

<details>
<summary>All files</summary>

| File | Purpose |
|---|---|
| `ExtendedShops.ini` | Settings |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log of this and the last session. **Please attach it to bug reports.** |
| `KeptStyles.txt` | NPC styles you bought, per character (for putting them back on after loading) |
| `catalog.txt` | Shop lists and items the mod learned while you played |
| `logo.png`, `symbol.png` | Tile picture and symbol |

</details>

## Other mods

- **Character editors and trainers** (for example the Modmee Character Editor): work side by side. As soon as another
  mod dresses the player, ExtendedShops notices it, stops putting its own styles back on for the rest of the session
  and shows a short message. It notices it in two ways: the other mod uses the game's dressing natives, or a bought NPC
  style is taken off again three times within a minute after ExtendedShops put it back on. Set `other_look_mods=0` if you want ExtendedShops to keep re-dressing.
- **Other mods that hook the game's text lookup** are chained, not replaced.
- **vise-menu** is optional; without it, use the ini.

## Known issues

- **Not every style fits every character model.** NPC styles were made for NPC heads and bodies, and some of the other
  character's styles for the other body. On Jason or Lucia hair can float above the head or clip through it, and grillz
  can sit in the wrong place. Preview a style before you buy it.
- **Loading a save:** the save keeps bought NPC styles in the inventory, but the game does not always put all of them
  back on when it loads (face tattoos for example, since their kits are only loaded a little later). With
  `redress_after_load` the mod puts them on a few seconds after loading, so for a moment you can see your character
  without them.
- **Game restart for new styles:** the item tables are extended once per session, so new styles from an update only
  appear after a restart.
- **Menus can lose their pictures:** in some sessions the shop menus suddenly show no pictures, and the game crashes a
  little later. The cause is still being looked into. If it happens to you, please send the log (see
  [Found a bug?](#found-a-bug)).
- **New NPC tabs and Remove All tiles** (`npc_kind_tabs`, `remove_all_tiles`) are new in this version and not
  tested much in game yet.
- **Remove Mod Nails** in the nail salon is still in test (off by default, `remove_nails_entry`); it crashed the game
  once. New menu entries only show after a game start.
- **Badge after switching items:** the mod's badge is only refreshed when the game refreshes it, so right after a hot
  reload, or when you move from a game item to a mod item, the badge of the previous item can stay for a moment.
- **Other look mods** that only add things and never take off one of your NPC styles are not noticed. They don't get
  in each other's way either.
- **Memory:** `npc_outfits` keeps about 200 NPC outfits loaded. If you notice stutter or crashes in busy areas, try
  `npc_outfits=0`.
- **Game build 1.0.2.1 only.** The mod checks every address it touches and switches the affected feature off when the
  code does not match, but it will not do anything useful on other builds.

## Found a bug?

[Open an issue](https://github.com/iMex6K/ExtendedShops/issues/new) and add:

1. `ExtendedShops.log` from `bin\plugins\ExtendedShops\` (after a crash also `ExtendedShops.previous.log`, since the
   next start begins a new log) and `bin\vise.log`.
2. The mod's version (first line of the log) and the other mods and scripts you use.
3. What you did, what you expected, and a screenshot if it is about something you see.

Look at [Known issues](#known-issues) first; floating hair or misplaced grillz are known and depend on the style.

## All styles at a glance

[`docs/styles`](docs/styles) lists everything the mod offers, generated from the game's files: 1,466 of the game's own
style items (with the shops that sell them and the shops the mod adds them to) and 1,630 NPC styles (kind, shop and
which NPC models wear them). GitHub shows the CSV files as searchable tables.

## For modders

How the mod works inside, what we found out about the game and how to build it.

### How it works

The shops ask the game a few questions through natives: which items does this list hold, is this item sold here, is
it unlocked. ExtendedShops hooks those natives, lets the game answer first and then turns a "no" into a "yes" for
style items, or hands back a longer list.

**NPC styles** are styles (kits) no shop sells. In this game an item's key is its kit hash, so an item with an NPC
kit's hash as key shows that NPC style, if the item database accepts it. The mod makes it accept it in two ways:

1. Every ITEMDATABASE, INVENTORY and UNLOCK native that gets an NPC style's key is answered for a real item of the
   same kind (the template) instead, and item info handed back names the NPC key again.
2. At game start, before a saved game is loaded, the mod copies the template's entries in the game's item tables for
   every NPC style, with the key changed. From then on the inventory books, saves and dresses an NPC style like a
   real one.

**NPC outfits:** many NPC styles only exist in the game's kit store while an NPC that wears them is around. Loading the
first outfit of an NPC model brings all its kits along, so the mod asks the game to keep one outfit each of a small
set of models loaded that together hold every such style. No NPC is created.

**Own tabs and entries** (NPCs, Jason / Lucia, Remove Mod Styles) are extra nodes in the shop's menu tree, answered in
the hooks of the menu natives; their titles and item names come from a hook on the game's text lookup.

**Putting styles back on** after loading works like the game's own shops do it: copy the player's look into an outfit
collection, put the kept styles into it, let the game load it and apply it to the player.

| File | Purpose |
|---|---|
| `plugin_main.cpp` | Plugin entry, log, vise-menu page, tick |
| `config.cpp` | The ini |
| `style_rules.cpp`, `catalog_file.cpp` | Which lists are style lists and which items they get (no game code) |
| `native_hooks.cpp` | Hooks on the shop natives, the unlock checks and the item lookup |
| `native_aliases.cpp` | NPC style keys in the item natives, purchase and preview watch, other look mods |
| `item_tables.cpp` | Copies template entries into the item tables for every NPC style |
| `item_texts.cpp`, `item_marks.cpp` | Names, badge and source line of the mod's items |
| `shop_tabs.cpp`, `mod_actions.hpp` | Own tabs and the Remove Mod Styles entry |
| `kept_styles.cpp` | Remembers bought NPC styles and puts them back on after loading |
| `npc_outfits.cpp` | Keeps the NPC outfits loaded that bring NPC styles and face tattoos |
| `mod_picture.cpp`, `hud_card.cpp`, `start_message.cpp` | Logo on the tiles, the start message card |
| `game_calls.cpp`, `game_image.cpp` | Finding the game image, calling native handlers directly |
| `virtual_items.cpp` | Which NPC style borrows from which real item |
| `style_dump.cpp`, `character_kit_scan.cpp`, `ui_research.cpp`, `hook_times.cpp` | Developer tools (only with `developer=1`) |
| `*_items.hpp`, `virtual_*.hpp`, `catalog_seed.hpp`, `alias_sites.hpp`, `npc_kit_models.hpp` | Generated tables (see `tools/`) |

### Notes for other modders

Everything we learned on the way, with the exact hashes and offsets, is in
[`docs/modding-notes.md`](docs/modding-notes.md), including how we did the visible parts:

- [the logo on the item tiles and the message card](docs/modding-notes.md#pictures-and-message-cards)
- [own tabs and the Remove Mod Styles tile](docs/modding-notes.md#own-menu-entries-and-action-tiles)
- [item names, badges and texts](docs/modding-notes.md#item-names-badges-and-texts)
- [loading NPC styles without NPCs](docs/modding-notes.md#loading-an-npcs-outfit-without-the-npc) and
  [the character kit files](docs/modding-notes.md#character-kit-files)

**Style and item list:** [`docs/styles`](docs/styles) has every style item of the game
([`shop_items.csv`](docs/styles/shop_items.csv): 1,466 items with name, kind and which shops sell them) and every NPC
style ([`npc_styles.csv`](docs/styles/npc_styles.csv): 1,630 kits with kind, shop and the NPC models that wear them),
generated from the game files by `tools/gen_style_list.py`.

The short version:

- **Shop lists** come from `_ITEMDATABASE_GET_ITEM_SOURCE_LIST` (a span of 8-byte entries) and the menu tree from
  `_ITEMDATABASE_GET_ITEM_SET_ENTRIES` (24-byte entries, item key first). Handing back your own span works, as long as
  the memory stays alive: scripts keep the view for a while.
- **Tabs** come from `_ITEMDATABASE_GET_ITEM_SUBSETS`. A tab's title is the text whose label is the node key.
- **Kit hash == item key.** A shop previews an item by putting `0x44E21C90 << 32 | key` into an outfit collection.
- **The shop menu filters entries** whose item record does not belong to the list. A virtual item has to borrow the
  record of an item from the same list, not just of the same kind.
- **Purchases** are refused by a transaction unlock check (RVA `0x2EC3CA0`) with `B1362542` (item not unlocked) or
  `1AE73071` (required pack missing). Forcing `_INVENTORY_VALIDATE_ITEM_LIST` alone books nothing.
- **Item tables** are sorted arrays with a 16-bit count: object A (`0xABB9AA8`) +0x18 items, +0x30 item extras,
  object B (`0xABB75A0`) +0x58 item definitions. A new item needs entries in all three. Extend them once at start;
  inserting while the game runs froze it.
- **NPC-only kits** (face tattoos and more) are only in the kit store while an outfit that holds them is loaded.
  `REQUEST_MODEL` alone does not load character kits; requesting the model's first outfit does.
- **Own texts** for any number of items: answer unknown labels in the game's text lookup (RVA `0x37580D0`).
  `VISE::_SET_TEXT_LABEL` only overrides up to 64 existing labels.
- **Badges and edition lines** are labels shared by all items; to change them per item, swap the label in the menu's
  data binding step (RVA `0x100B0C0`), not in the text lookup.
- **Saved games keep NPC items** that are in the item tables, but the game only equips at load what it can dress right
  away.

### Building

With MinGW-w64 (Linux, WSL or MSYS2):

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh                                     # -> build/ExtendedShops.asi
```

GitHub Actions builds every push and pull request and uploads a ready-to-copy `bin` folder (with logo and symbol) as
an artifact.

The tables in `src/*.hpp` are generated by the Python scripts in `tools/` from game data and from data the mod writes
with `developer=1`. Neither is part of this repository; a normal build doesn't need them.

## Copyright and notes

- **No game files included.** The download contains no models, textures or other files from GTA VI. Every style,
  name and picture you see in the shops comes from your own copy of the game at runtime.
- The screenshots show content of GTA VI, © Rockstar Games / Take-Two Interactive. GTA and Grand Theft Auto are
  trademarks of Take-Two Interactive. This project is not affiliated with or endorsed by them.
- Made for single player.
- The logo is the project's own artwork, drawn with the Anton font (SIL Open Font License).

## Credits and license

Made by iMex6K, built with the help of Claude. Thanks to the authors of VISE, MinHook, the Z-ROX trainer data and
gta6-runtime-hashes. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Licensed under the [GNU General Public License v3.0](LICENSE) (the style tables are derived from GPL-3.0 data).
