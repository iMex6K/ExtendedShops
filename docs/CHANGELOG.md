# Changelog

All notable changes for players are documented in this file.

Each version lists its highlights, then the changes by area and the bug fixes. This project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). Every released version has a matching entry under
[Releases](https://github.com/iMex6K/ExtendedShops/releases). Test builds between releases (`1.1.0-dev.N`) get no
entry of their own: what they change waits under [Unreleased] for the next release.

## [Unreleased]

### Highlights

- **New mod menu:** the game stays visible in the middle; Ctrl+M or R3 + D-pad right opens it anywhere
- **Fitting without the game:** right after the install in the Setup, or later with ExtendedShops Converter
- **Faces from other mods:** NPC hairstyles, beards and piercings fit faces from mods such as Modmee
- Brows and lashes of all NPCs at the barber
- 32 new two-tone grillz
- Less stutter in shop tabs, no bald first preview

Restart needed: yes

### General

- Styles can be fitted to the body without the game running: the Setup offers it after the install, ExtendedShops
  Converter.exe in the mod's converter folder (or a double click on esconvert.exe) opens it later
- Fitting shows a spinner and the time left, does the quick styles first, and the game takes it over where it stopped
- When the mod does not find the game folder, fitting asks for it in a folder window; the Conversion page can change it
- Faces another mod gives Jason or Lucia: the mod asks once whether to fit the styles to it, then fits them in the
  background; each style is worn as soon as it is done
- Faces from other mods can also be fitted before playing, in the Setup and the converter
- A style reported in a shop while you wear another mod's face is fitted again to that face
- Swap mods (e.g. Protagonist Swap): bought styles go back on when Jason or Lucia gets another character's look, the
  styles you wore go onto the new character, and the face fitting names the character (e.g. "for Raul")
- Fitted styles come only from each character's own copy: NPCs nearby keep their styles while you shop
- A crash while a fitted style loads no longer switches fitted styles off; the log notes it

### Shops

- Added the brows and lashes of all NPCs at the barber: the make-up tab Brow Makeup is now Brows, and the Brows and
  Lashes tabs hold them beside the brow and lash make-ups (one brows and one lashes worn at a time)
- Brows and lashes made for Lucia show Jason's own on him (and the other way round)
- Added 32 two-tone grillz in the studio: gold with coloured stones, and white with gold stones
- NPC grillz in the studio show the open mouth with the grill camera
- Grill colours list only the designs of the character played
- A grill added by the mod shows its set and colour; an NPC grill just its name
- A notice with a spinner shows while an NPC style loads for its preview
- A short notice on NPC styles not yet fitted to the played body
- A shop tile says when its style is not fitted yet to the face you wear
- The Piercing Sets tab lists each set once (79 sets were copies of six others)
- NPC Grillz 12 is left out: it looked exactly like the grill colour Beige Bejeweled
- Remove Mod Piercings and Remove Mod Grillz only take off what you wear; owned pieces can be put on again with EQUIP

### Mod Menu

- New layout: pages in a bar on the left, the game visible in the middle, help for each row at the bottom right
- Pages are now Start, Settings, Controls, Conversion, Styles and Help: Faces moved to Conversion, Remove styles and
  Sort & check to Styles, Status, Logs and About to Help
- Ctrl+M or R3 + D-pad right opens the menu anywhere in the game; each key and controller combo on the Controls page
  can be switched off
- Opening the menu from the pause menu closes the pause menu
- The D-pad moves through rows, columns and the page bar; LB / RB and the column button are no longer used
- Start shows your play stats: play time in total and per character, styles bought, random looks, favourite shop
- Settings holds all update rows
- The Faces page (under Conversion) lists every face, its state and a start
- The menu plays the game's menu sounds; Settings > Menu sounds turns them off
- The menu uses Roboto for all its text, with smoother slanted edges
- The notice "New underwear set found" is gone; new sets are still learned in shops
- The mod's name in its messages is written like the logo, in white over the pink brush

### Updates and Setup

- The Setup shows an Overview before it installs: other mods in the runner folder and whether they work with
  ExtendedShops, and what is in the way (game still running, no write access, too little space)
- The Setup shows each runner's own save folder (AmericasLauncher, Vodka launcher, VILauncher); **Change save folder**
  in every runner row picks another
- Runner rows are shorter; **Show details** opens the rest
- The Setup shows when a newer VISE is out and can update it
- The Setup checks its own files before it installs them

### For Mod Authors

- Other mods can ask ExtendedShops for its style names and kinds, the styles bought and worn, whether two items take
  the same spot and whether anything changed, and can take over a spot the player cleared in their menu
  ([mod API](guide.md#mod-api))

### Bug Fixes

- **Shops**
  - Fixed a bald preview on the first NPC hairstyle looked at in a session
  - Fixed stutter while a shop tab builds the previews of its tiles
  - Fixed every barber offering every NPC hairstyle model with "Every shop has every style" off
  - Fixed a hairstyle bought while it was still loading being paid for but not received
  - Fixed some beards from the game's list (e.g. Pencil Mustache, Half Horseshoe Mustache) being paid for but not
    applied
  - Fixed leaving the barber bald after looking at several remove tiles without buying one
  - Fixed only looking at a remove tile taking off your bought NPC hairstyle after the shop
  - Fixed styles flickering off and on while resting on a remove tile
  - Fixed the Remove Makeup prompt disappearing from a worn make-up tile after a purchase
  - Fixed the character's own brows and lashes missing after buying and removing a brow or lash style
  - Fixed the character's own lashes flickering after a barber visit
  - Fixed two pairs of brows or lashes with NPC make-ups and brows that bring their own
  - Fixed NPC make-up previews taking your own lashes away
- **Tattoo studio**
  - Fixed Lucia leaving the studio bald when a kept hairstyle was not in the current save
  - Fixed the own hair popping in between tiles while tied back for Head & Neck
  - Fixed the piercings flickering in the Piercings tab while the hair is tied back
  - Fixed the tied-back hair staying on after standing up from the chair
  - Fixed the tied-back hair panel disappearing when the mod updated during a visit
  - Fixed Remove Mod Tattoos taking a piercing off in its preview
  - Fixed a worn style of the other character reading "Owned" instead of "Applied"
- **Piercings and grillz**
  - Fixed NPC piercings and grillz reading "Owned" right after their purchase and coming off at the next removal
  - Fixed EQUIP on an owned NPC piercing or grill not putting it on
  - Fixed putting on an owned NPC piercing or grill taking the other one of its slot out of the save
  - Fixed grillz added by the mod all reading "Gold & Pink Bejeweled"
  - Fixed Lucia's grill colours of Panels, Bejeweled, Window Frame and Canine Panels all looking the same gold
  - Fixed piercing sets that showed nothing in the studio
  - Fixed NPC piercings showing black
  - Fixed grillz and piercings of the other character sitting off the teeth or face close up
- **Hair**
  - Fixed hairstyles of the other character's tabs showing strands shaped for the wrong body
  - Fixed flat pieces of hair floating above the head on hairstyles of the other character
- **Fitting styles**
  - Fixed the game crashing in shops on runners that load the game another way (e.g. CNF)
  - Fixed "game folder not found" when the runner sits in a folder inside the game folder (e.g. LarpCity)
  - Fixed the counter going past the total (e.g. 2702 of 2564)
  - Fixed fitting never finishing because the same styles were fitted again at every game start
  - Fixed the folders of fitted files growing with every run
  - Fixed fitting running twice at once; a run that stands still is restarted
- **Other mods**
  - Fixed the ExtendedShops row missing from the pause menu in LarpCity
  - Fixed bought styles coming off when another mod's menu puts an item on, such as glasses
  - Fixed bought styles no longer being put on for the rest of the session once another mod changed the look (the
    setting `other_look_mods` is gone)
  - A spot another mod fills with its own item (hair, beard, make-up ...) now stays with that mod, also after loading,
    until you put a style there in a shop
  - Fixed a face from another mod being saved as Jason's or Lucia's own look, so that mod could not switch back
  - Fixed Jason ending up naked after switching back from another mod's look that had lent him its clothes
  - Fixed make-up and nails another mod put on you being taken off in a shop
  - Fixed an NPC's own brows staying on under bought brows or make-up when another mod makes you that NPC
  - Fixed toenail previews showing the feet in the floor when another mod makes you taller
  - Fixed a remove tile giving you the hairstyle of a character played before with a swap mod; remove tiles now give
    the played character their own hairstyle, beard and make-up back
- **Random look**
  - Fixed "Underwear only" sometimes not switching while a new random look was still loading

## [1.2.1] - 2026-12-16

### Highlights

- Works together with Wardrobe Studio
- NPC styles no longer sold out when another mod adds the same items
- Items of other mods keep their own names

Restart needed: yes

### Bug Fixes

- **Shops**
  - Fixed NPC styles showing "Currently sold out" when another mod adds items with the same IDs (Wardrobe Studio)
  - Fixed items of other mods getting ExtendedShops names

## [1.2.0] - 2026-12-16

### Highlights

- **Converted styles per character:** Jason, Lucia and NPCs can wear the same style at once, each fitted to their own
  body
- **New website:** [imex6k.github.io/ExtendedShops](https://imex6k.github.io/ExtendedShops/)
- **New licence:** PolyForm Strict 1.0.0
- New look for the mod menu, its panels and messages
- 80 new grillz in bright colours
- Fingernails and toenails at the same time, with a camera on the feet in the Toenails tab

Restart needed: yes

### General

- Converted styles now exist once per character:
  - Before: a converted style had one fitted version. When Jason and Lucia (or an NPC) wore the same hairstyle, beard,
    brows or lashes, both got the same version, so it floated or sank on one of them.
  - Now: every body gets its own copy of the style, fitted to it. Jason, Lucia and NPCs can wear the same style at
    the same time and it sits right on each of them.
- The conversion runs once more after the update to make these copies
- New website with features, screenshots, install guide and release notes:
  [imex6k.github.io/ExtendedShops](https://imex6k.github.io/ExtendedShops/)
- From 1.2.0 the mod is under PolyForm Strict 1.0.0: free to play, source to read, no re-uploads or reuse (terms of
  use: `docs/TERMS.md`). Versions up to 1.1.2 were under GPL-3.0
- The log says why bought styles left the character's look and what put them back on
- After a crash, converted styles are switched off only if the game crashed while loading one; the message says what
  happened and how to switch them on again

### Shops

- Added 80 grillz: every grill design of the game in White, Gunmetal, Orange, Pink, Cyan, Lime, Red and Beige
- Remove Makeup at the barber only shows in a make-up tab while that tab has a make-up on, and only removes that one
- After Remove Makeup the tile shows the character without the make-up until you leave the tile
- Fingernails and toenails can be worn at the same time: buying one no longer takes off the other; the game's own nails
  only replace fingernails
- The nail salon's Toenails tab has a camera on the feet, so the toenail colours show while you pick them

### Mod Menu

- The mod menu, the first-start setup and the update window have a new look: logo at the top, titles in marker
  letters, slanted tabs and buttons, cards with cut corners
- The random look panel and the tattoo camera panel have the same new look
- The random look also changes the brows: a chance of its own in the style settings, and Brows under Randomizes
- The random look combines make-up as the barber sells it: lipstick, eyeshadow, eyeliner, blush, brow make-up,
  lashes and other make-up each have their own chance, and the style presets set them
- Messages are coloured by kind: pink for news, teal when something is finished, orange for a problem
- New picture on the mod's shop tiles and a new icon for the mod's row in the pause menu

### Updates and Setup

- The Setup checks GitHub for a newer Setup at the start and offers to update itself
- The Setup and the uninstaller have the look of the mod's page: its logo, titles and buttons
- When the Setup finds no saves, it asks for their folder (type it in or browse) and remembers it for the save backup

### Bug Fixes

- **General**
  - Fixed the automatic loading of the last save at game start failing with "couldn't load" now and then
  - Fixed a short stutter every few seconds while the other character wears mod styles
  - Fixed hitches after loading a save and while the random look rolls hairstyles
- **Shops**
  - Fixed stutter while browsing styles whose look is still loading
  - Fixed a short freeze when looking at a style that NPCs nearby also wear
  - Fixed the hair flickering at the first tile after tying it back or letting it down in the tattoo studio
  - Fixed Remove Makeup at the barber taking off the make-up of another tab (Lipstick, Eyeshadow, ...)
  - Fixed "Remove Makeup" staying in the corner on hairstyle and beard tiles
  - Fixed a style that was removed once and worn again later (such as a hair colour) missing from shop previews
  - Fixed a removed NPC make-up staying in the save
  - Fixed styles staying on when two remove tiles were used one right after the other
  - Fixed two NPC Grillz that were bought and marked worn but never showed on the character
  - Fixed NPCs in the street losing clothes or their head after a visit to the barber
  - Fixed shop previews showing an old hair colour or hairstyle after buying a new one
  - Fixed make-up removed with Remove Mod Make-up showing again on the next tile until the shop closed
  - Fixed the tied-back hair of the tattoo studio, or styles a remove tile preview took off, staying that way when the
    mod updated itself during a shop visit
- **Mod Menu**
  - Fixed the random look taking off the character's own eyebrows
  - Fixed the own eyebrows and lashes coming back only seconds after removing make-up in the mod window

## [1.1.2] - 2026-12-15

### Highlights

- Buying locked and NPC styles works next to mods that use the same game function
- Jason and Lucia keep their own eyebrows and lashes after removing make-up

Restart needed: no

### Bug Fixes

- **Shops**
  - Fixed purchases of locked styles and NPC styles failing, and the Remove tiles not working, when another mod was
    installed that hooks the same game function
  - Fixed Jason and Lucia losing their own eyebrows or lashes for good after a Remove tile in the make-up tabs
  - Fixed the hairstyle going off while looking at another Remove tile at the barber after Remove Mod Styles was
    bought once
- **General**
  - The warning about failed hooks now says what does not work

## [1.1.1] - 2026-12-15

### Highlights

- Smoother tab switching in shops

Restart needed: no

### Bug Fixes

- **Shops**
  - Fixed stutter when switching shop tabs after previewing many hairstyles

## [1.1.0] - 2026-12-15

### Highlights

- **New save system:** styles are saved and loaded like the game's own items
- **Compatible with other mods:** looks from other mods are no longer overridden
- **Better performance:** less stutter after start and load, in shop tabs and previews
- **Help sort styles:** sort NPC styles in the mod menu and send in your export
- **Optimized NPC styles:** about 860 new, 336 duplicates removed
- **Automatic updates** in game

Restart needed: yes

### General

- Bought styles are now stored in the save like the game's own items.
- The mod no longer puts its styles back when another mod or a shop changes your look.
- Less stutter after starting the game, loading a save and in shop tabs.
- Version numbers now follow [Semantic Versioning](https://semver.org).

### Shops

- Added about 860 NPC styles: beards, moustaches, beard and hair colours, make-ups, nails and tattoos.
- Removed 336 NPC styles that looked exactly like another style.
- NPC styles now have a tab per type: hair by length and style, make-up, nails, piercings, beards and colours.
- NPC make-ups can now be combined (lipstick, eyeshadow, eyeliner, blush and more).
- Remove Mod Styles at the barber now has one tile each for hair, beards and make-up.

### Mod Menu

- Added the Sort & check page: move NPC styles to the right tab, mark duplicates, export. Exports sent in become the default in the next update.
- Added the Status, Logs and Install pages.
- Added an Open mod folder button on the About page.
- Report a problem now packs all logs into one zip and opens the GitHub bug form.
- Fewer tabs, two columns, buttons at the top.

### Updates and Setup

- The mod checks for updates at game start and installs them while you play.
- The Setup backs up your saves and finds many more runners.
- The mod folder is sorted into subfolders at the first start. Nothing is lost.
- One log file per part of the mod, an error code for every warning and error, old log files removed.
- Crash reports show what the mod was doing.

### Bug Fixes

- **Controls**
  - Fixed R3 and L3 not working in game while the mod was running (Focus mode L3 + R3 works again).
- **Hair and beards**
  - Fixed Lucia's beards sitting too high, reaching into her neck or showing as a bar over the lip.
  - Fixed floating hair plates and hair strands in the face of the other character.
  - Fixed hair of the other character not sitting on the scalp, also right after buying it.
  - Fixed the braids of NPC Hairstyle 245 hanging in Jason's face.
  - Fixed Jason and Lucia getting the same fitted version of a style.
  - Fixed bald moments after starting the game, loading a save or long previews.
  - Fixed 447 NPC moustache colours missing at the barber.
- **Make-up and grillz**
  - Fixed brow and lash make-ups drawing a line across Jason's cheek.
  - Fixed grillz not sitting over the teeth. Three invisible NPC grillz now show.
- **Shops**
  - Fixed shops buying tiles on their own.
  - Fixed removing a style taking it out of every save instead of only the current one.
  - Fixed hairstyle previews freezing briefly or loading slowly.
  - Fixed hair and beard flickering between tattoo studio tiles.
  - Fixed a Remove Mod Styles preview leaving your hairstyle off without buying.
  - Fixed 26 NPC body tattoos (Alligator, Cherub) missing from every tab.
- **Stability**
  - Fixed crashes when a converted file is missing or after a game update.
  - Fixed conflicts with other look mods such as Modmee.
  - Fixed converted styles switching off after a normal game close.
  - Fixed a style bought just before closing the game being forgotten.

## [1.0.31] - 2026-12-14

### Changed

- When the fitted (converted) styles are off, because their folder is missing or the last session ended while
  they were on, the mod says so in its own dark window in the middle of the screen once the world is up. It stays
  until you press Enter or A; other keys do nothing while it is up.
- Fewer messages on screen: styles put back after loading, after a character switch or after a cutscene, booking a
  random look for the save, and make-ups/nails that could not be cleared now only go into `ExtendedShops.log`.

### Fixed

- No crash after the start when the folder `converted` is missing while the last conversion was cut off: the mod
  no longer uses that run's files, it converts everything anew.
- Bought styles go on again after loading a save, also when another mod (a VISE script or plugin) put a look on
  the player earlier in the session. Before, one such look stopped the mod from putting them back until a restart.
- Picked-up cash, jewelry and other loot are booked again, and valuables can be sold to fences, also after a visit to
  a style shop (issue 150). The mod's own purchase lock is gone (ini `purchase_guard` no longer exists).
- A converted style file the game cannot open no longer crashes the game: the style keeps the game's own model and
  `body_fit_files.log` names the file. If a game session still ends while converted styles are on, the next start
  leaves them off (with a message) instead of crashing again; switching "Use the game's own model for this body
  first" on in the mod's window tries again.
- If the folder with the fitted styles' files goes missing while `converted.txt` still lists them, the game's own
  models are used and the styles are fitted again in the background, instead of a crash at load.

## [1.0.22] - 2026-12-14

### Fixed

- The game no longer crashes while loading a save on the first start after the conversion of the shop styles has
  finished. The mod used to point every converted style of the character at its converted file at once in the
  loading screen; now only the styles the character actually wears switch, once the character is in the game.
- The style conversion finds a game installed straight on a drive (such as `D:\Grand Theft Auto VI`) without
  setting `game_folder` in the ini.

## [1.0.21] - 2026-12-14

### Fixed

- A hairstyle of the game bought at the barber stays on after leaving the shop; the hairstyle worn before no
  longer comes back a few seconds later (issue #146).

## [1.0.20] - 2026-12-14

### Changed

- Tattoo studio, Head & Neck: tying the hair back also takes the beard off for the previews; it comes back with the
  own hairstyle.
- Tattoo studio: no message any more when the camera of an NPC tattoo is changed, and the panel no longer names the
  camera.
- **Fewer messages:** no "Version loaded" message on the first start (the setup window opens then), no message after
  closing the setup, no hint about the style conversion 90 seconds after the start, no "fitting started" message (the
  progress window says it), no message for each style that got fitted and none when a style goes back on after
  fitting. The setup's last page names the pause menu row instead of the VISE menu.
- Random look: the style is **Random** by default (every new look takes another preset).
- Random look: no bald head and no wrong hairstyle after a rolled hairstyle had to wait for its fitted files.
- A hairstyle bought at the barber that first had to be fitted to the body no longer turns back into the own
  hairstyle once the fitted files are in.

### Fixed

- A bought NPC beard (or other style) no longer goes off and on again every few seconds while NPCs are around or a
  conversion runs.
- Tattoo studio, Head & Neck: the hair switch (T / L3) acts at once, also when the visit began with the own
  hairstyle; before, it only showed after moving to another tile.
- A kept random look keeps its hairstyle after saving and loading, also when no barber was visited yet (both
  characters were bald after a fresh install).
- NPC hairstyles know their place in the inventory from the first start, not only after a barber visit.
- A character is never left bald: when no hairstyle is worn outside shops and the random look, the own hairstyle
  goes on.
- A random look kept right after a roll keeps the hairstyle that is on, also when the rolled one was not on yet.
- A bought NPC make-up no longer lies over every other make-up looked at in the barber's preview.
- The notice "New underwear set found" no longer comes again and again for pieces that are in a set already.
- The tattoo studio no longer leaves the character bald when the tied-back hairstyle is the only hair they have.
- A character switched to right after a tattoo studio visit keeps their own hairstyle.
- Lucia's (and Jason's) own eyebrows come back after a random look or make-up with brows of its own, also while
  an NPC brow colour is worn. Before, many make-ups showed her without eyebrows.
- **NPC styles cost money again with prices on** (preset Complete or Immersive): most NPC hairstyles stand on a style
  the game gives away with the Ultimate Edition and were free. Such a style now costs what one of the game's priced
  styles of its kind costs.
- A style looked at in a shop before the game had loaded it is fitted to the body right away, not only after buying.

## [1.0.0] - 2026-12-14

The first public release.

- **Every style in every shop:** barbers, tattoo studios and nail salons sell all hairstyles, beards, hair colours,
  make-up, tattoos, piercings, grillz and nails of the game, not only the few each shop had.
- **Jason and Lucia:** each of them can buy the other one's styles.
- **Over 5,000 NPC styles**, unlocked and converted to fit Jason and Lucia, in their own tabs in the normal shop menus.
- **Fitted to your body:** a converter fits the styles to your character's head and body once, in the background.
- **Random look:** a new look at the push of a button, or in a loop, with your own rules for what may change.
- **Your rules:** a setup on the first start (presets such as Immersive) and the mod's own menu, also from the pause
  menu, for every setting.
- **Feels like the original:** bought styles follow the game's own flow (buy, tick, save, remove) and stay in your save.
- **Off again any time:** "Remove Mod Styles" tiles in the shops, and a setup program with an uninstaller.

[Unreleased]: https://github.com/iMex6K/ExtendedShops/compare/v1.2.1...HEAD
[1.2.1]: https://github.com/iMex6K/ExtendedShops/compare/v1.2.0...v1.2.1
[1.2.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.2...v1.2.0
[1.1.2]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.1...v1.1.2
[1.1.1]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.31...v1.1.0
[1.0.31]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.22...v1.0.31
[1.0.22]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.21...v1.0.22
[1.0.21]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.20...v1.0.21
[1.0.20]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.0...v1.0.20
[1.0.0]: https://github.com/iMex6K/ExtendedShops/releases/tag/v1.0.0
