# Log codes

Part of [Logs and log codes](../logging.md).

A code never changes its meaning; a new problem gets a new number. `E` = error, `W` = warning.
The same table is in `src/game/log_codes.hpp`.

| Code | Meaning | Likely cause | Written in |
|---|---|---|---|
| `CORE-E01` | the game is not the version the mod was made for: the mod stays off | a game update or a runner with another game build | `src/plugin/plugin_main.cpp` |
| `CORE-E02` | the game crashed (an exception nobody handled); the line names the module and offset | the module named: ExtendedShops.asi = the mod, the game's exe = often a style or file the game cannot handle | `src/game/log.cpp` |
| `CORE-W01` | not every hook could be put in place: some features are off (the line names what, where the mod knows it) | another mod hooks the same game code in a way the mod cannot follow, or a game update moved it; the hook lines above it name the hook | `src/shop/native_hooks.cpp` |
| `CORE-W02` | VISE refused the mod's tick: settings window and messages do not run | VISE too old or failing | `src/plugin/plugin_main.cpp` |
| `CORE-W03` | the last game session did not end normally | the game crashed or was killed (Task Manager) | `src/game/log.cpp` |
| `CORE-W04` | the mod's tick ran longer than 3 s: the game waited for it | a slow step (named in the line) or a lock held by another thread | `src/game/safe_lock.cpp` |
| `CORE-W05` | a lock was asked for again by the thread holding it: the mod went on instead of waiting | a hook called back into the mod while it held its lock | `src/game/safe_lock.cpp` |
| `CORE-W06` | a thread of the mod did not stop in time at the unload: the unload went on without it | the thread waits on the network, a file or the game (named in the line) | `src/game/thread_stop.cpp` |
| `CORE-W07` | a file of an earlier version could not be moved into the mod's folders: it is used where it is | the file is open in another program, or no rights to write there | `src/plugin/folder_migration.cpp` |
| `CORE-W08` | a file with the player's own things (kept styles, look before a random one, play-as characters, play time, sorting) is there but could not be read; it is copied to `<name>.unread` before a new version replaces it | another program holds it, or no rights to read it | `src/game/saved_state.cpp` |
| `CORE-W09` | such a file could not be written: its last change is not on disk (told once per file; the kept styles are tried again every half minute) | the disk is full, the file is read-only or another program holds it | `src/game/saved_state.cpp` |
| `CORE-W10` | such a file was empty or held only zero bytes: it was put back from `<name>.bak`, its copy made when it was last read well | a power cut or a crash of Windows while it was being written | `src/game/saved_state.cpp` |
| `CORE-W11` | a part of the mod's data in the loaded save could not be read: it stays there as it is | the runner's save files are damaged or in use (only where the mod reads saves without VISE) | `src/game/own_save_writer.cpp` |
| `CORE-W12` | a part of the mod's data could not be written into a save: the save keeps the older one | the runner refused it (only where the mod writes saves without VISE) | `src/game/own_save_writer.cpp` |
| `CORE-W13` | a new game was begun, the mod's data of the save played before stays in it | VISE did not drop it (a VISE without that call, or it answered an error) | `src/game/save_data.cpp` |
| `CORE-W14` | the game's file loading waited 5 s for its work buffer, the game may stop now | a character swap mod loads a character's files at once while another thread keeps the buffer | `src/game/file_load_turn.cpp` |
| `SHOP-W01` | a style asks the shop for its own kits in a loop | how that style is sorted in the game's tables | `src/shop/native_aliases.cpp` |
| `SHOP-W02` | the mod's logo was dropped from the game's picture store | memory pressure in the game | `src/plugin/plugin_main.cpp` |
| `SHOP-W03` | no longer written (up to 1.2.2-dev.4264: the shop menu could not be moved off a tile) | kept so the code is never used again | - |
| `SHOP-W04` | NPC styles were left out of a shop row: their kind does not match the game's items of their kit category | a style filed under the wrong group, or a kit category the mod reads wrong | `src/shop/native_hooks_lists.cpp` |
| `SHOP-W05` | a purchase the shop started without a press of the player was refused | the game's menu took a confirm right after the mod's own menu keys or the click that brought the window back | `src/shop/native_aliases.cpp` |
| `SHOP-W06` | no longer written (up to 1.2.2-dev.4030: style pictures, the game's window read as one colour) | kept so the code is never used again | - |
| `SHOP-W07` | no longer written (up to 1.2.2-dev.4030: a style picture did not go into the picture store) | kept so the code is never used again | - |
| `SHOP-W08` | tile numbers: a numbered logo could not be put into the game's picture store; tiles from that number on show the plain logo | the game's texture code or memory | `src/shop/tile_numbers.cpp` |
| `SHOP-W09` | rack colours: the store script's copy of the rack list was not found; the tile keeps its colour | the store script keeps its tiles elsewhere (game update) or the rack closed during the search | `src/shop/rack_colours.cpp` |
| `SHOP-W10` | clothing rack: too little free script memory for a very long rack; it showed only its first tiles instead of stopping the game | a rack of over 1,317 tiles (each colour its own tile) while the game's 13 MB script memory is in use | `src/shop/native_hooks_lists.cpp` |
| `SHOP-W11` | wardrobe shelves: the game's shop catalog is not loaded; bought NPC clothing stays out of the wardrobe | the game did not load its catalog (catalog_shop_sp) within two minutes, or a game update changed it | `src/shop/wardrobe_shelves.cpp` |
| `SHOP-W12` | no longer written (up to 1.3.1-dev.4315: the item lookup hook was not back beside VISE's) | kept so the code is never used again | - |
| `SHOP-W13` | a hairstyle's variant could not be put on the barber's preview, the tile keeps the one before | the variant's kit or look did not load in time | `src/styles/hair_variants.cpp` |
| `SHOP-W14` | the wardrobe's check of the outfits is not watched: it may empty saved outfits with NPC pieces or refuse to save the current one | another mod holds one of the three outfit natives; the lines `PERSCHAR::...` and `MISC::_GET_ELEMENTS_OF_OUTFIT` in `ExtendedShops.log` say which | `src/shop/native_hooks.cpp` |
| `STYL-W01` | kept NPC styles could not be put back on after a load | the character was not ready or the kits were not loaded in time | `src/styles/kept_styles.cpp` |
| `STYL-W02` | the game's purchase record type was not found | first start without a shop visit yet | `src/styles/kept_styles.cpp` |
| `STYL-W03` | older NPC make-ups or nails could not be used up | the inventory did not answer | `src/styles/kept_styles.cpp` |
| `STYL-W04` | a style could not be removed | the game kept the item worn | `src/styles/kept_styles_removal.cpp` |
| `STYL-W05` | tied-back hair could not go into a shop preview | the hairstyle's kits were not loaded | `src/styles/kept_styles_tied_hair.cpp` |
| `STYL-W06` | the player's look could not be read for the worn styles list | loading screen or no player yet | `src/styles/worn_styles.cpp` |
| `STYL-W07` | the tattoo studio menu could not be moved off a tile | no direction reached another tile | `src/styles/tattoo_camera.cpp` |
| `STYL-W08` | a style was not taken into the inventory place the game named: booked by its pathset instead | the game refused the place (the style is held, but may not be worn after a load) | `src/styles/kept_styles.cpp` |
| `STYL-W09` | the scripts' use record type was not found in the game's memory | the save's scripts were not up yet; a removed style stays in the inventory until a shop shows the record | `src/styles/kept_styles.cpp` |
| `STYL-W10` | a removed style could not be taken out of the inventory | the use record type is not known yet: the style stays owned in this save | `src/styles/kept_styles_removal.cpp` |
| `STYL-W11` | no longer written (up to 1.2.2-dev.1892: the shop priority could not read the game's ped pool) | kept so the code is never used again | `src/styles/kept_styles.cpp` |
| `STYL-W12` | an NPC lost kits besides its old style when the mod gave it a stand-in: they are put back | the copy of the NPC's look the stand-in went into lacked them (the line names the kits) | `src/styles/kept_styles.cpp` |
| `STYL-W13` | the nail salon's camera on the feet could not be made | the game refused a scripted camera | `src/styles/kept_styles_toenail_camera.cpp` |
| `STYL-W14` | the loaded save plays a lead as a character the mod's file does not hold: the lead plays as itself | `data\play_as.txt` was deleted or comes from another PC; pick the character again | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W15` | the character picked (or the way back) could not be put into the save's data: the next save keeps the pick it had | VISE refused it (a save was being read, or its save data is off) | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W16` | a character was picked to play as, but VISE offers no save data: no pick is kept | VISE older than 0.5.2 (update it), or VISE does not reach the runner's saves (native runners before VISE 1.2.0) | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W17` | after a load, worn NPC garments were not put on again yet: their kits did not come (put on once they do) | the outfit of an NPC that wears them was not loaded within 10 s (the game busy, or the garment table changed) | `src/styles/kept_styles_character_steps.cpp` |
| `STYL-W18` | a lead without a head or body did not get the own base kits back | the game did not take the kits, or another mod takes them off again | `src/styles/kept_styles_missing_body.cpp` |
| `STYL-W19` | the styles worn could not be put into the save's data: that save shares the list of all saves | VISE refused it, or one save wears more than fits into its 4096 bytes | `src/styles/kept_styles_per_save.cpp` |
| `STYL-W20` | the saved outfits could not be put into the save's data whole: NPC clothing may leave them at a game start | VISE refused it, or the outfits need more than 4096 bytes | `src/styles/kept_styles_saved_outfits.cpp` |
| `STYL-W21` | the limit of NPC outfits held for the session (160) is reached and none of them can give its place up (worn, or wanted within the last minute): further NPC clothing is held only while it is wanted | something asked for far more NPC clothing at once than the leads wear and own, a fault of the mod or another mod walking through all garments | `src/styles/npc_outfits.cpp` |
| `STYL-W22` | a mask did not go back into a look behind the piercings: it is off | the game took it out of the look but did not take it again | `src/styles/kept_styles_masks.cpp` |
| `STYL-W23` | a lead wears bought styles (the line names them) without their worn mark: their tile cannot take them off, a load may leave them out. Piercings share one mark: told only when none has it | the game booked a look that names them otherwise (`shop/look_booking.hpp`), or another mod took the mark | `src/styles/kept_styles_worn_look.cpp` |
| `STYL-W24` | a look the mod built did not load in time and was not put on | the game was busy streaming, or a kit of the look cannot be loaded | `src/styles/kept_styles_dressing.cpp` |
| `STYL-W25` | a worn NPC garment did not come on after three dressings: left off until the next load | the game leaves the piece out of the look, or another mod takes it off | `src/styles/kept_styles_worn_look.cpp` |
| `STYL-W26` | the kit of the NPC garment bought last did not come: tried again after the next load | the outfit of its NPC could not be loaded | `src/styles/kept_styles_character_steps.cpp` |
| `STYL-W27` | the game did not take NPC clothing back into a saved outfit | the outfit is full or was replaced meanwhile | `src/styles/kept_styles_saved_outfits.cpp` |
| `STYL-W28` | a style looked at in a shop could not be fitted to the played body: shown as it is, with the "Not fitted" notice | the converter went through it without a result, or got nothing done for a minute: see convert_errors.txt | `src/styles/kept_styles_fit_wait.cpp` |
| `STYL-W29` | the game took worn NPC clothing off again after a load: put on once more | the clothing had no worn mark in the save, or another mod dressed the lead | `src/styles/kept_styles_worn_look.cpp` |
| `STYL-W30` | the tied-back hair of the tattoo studio did not come off after the visit: left on | the game refused the look with the own hair; the barber or a game restart helps | `src/styles/kept_styles_tied_hair.cpp` |
| `STYL-W31` | the look before a random look came back only in part at first: put right a moment later | the game was still loading the last roll as random mode ended | `src/styles/kept_styles_look_backup.cpp` |
| `STYL-W32` | the place that holds how high a played character stands was not found: it stands at the lead's own height, with bent knees or on tiptoe | the ped had no physics yet, or another version of the game | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W33` | the walk of a played character could not be set: it stands and walks as the lead | another version of the game | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W34` | the game puts an NPC garment (a mask) on the lead standing by, but its kit is not loaded: it stays off, the next time it is there | the outfit of an NPC that wears it was not held (issue 1084) | `src/styles/kept_styles_picked_garments.cpp` |
| `STYL-W35` | the game's record of a lead's weight was not found: a played character starts with its body, but the lead's own weight stays (and, on the way back, the one of the character) | another version of the game, or the records of two saves in memory: gone after a game restart | `src/styles/kept_styles_play_as.cpp` |
| `STYL-W36` | a lead's weight in the game could not be changed yet: tried again every half second | VISE refused the save's data, or the record moved at that moment | `src/styles/kept_styles_play_as.cpp` |
| `RAND-W01` | the random look's face camera could not be made | the game refused a scripted camera | `src/styles/kept_styles_face_camera.cpp` |
| `RAND-W02` | the clothes could not be saved: nothing was taken off for underwear | the outfit was not readable | `src/styles/kept_styles_underwear.cpp` |
| `RAND-W03` | no underwear of the lead is loaded: nothing was taken off | another game version | `src/styles/kept_styles_underwear.cpp` |
| `CONV-E01` | esconvert.exe could not be started | file missing (converter\esconvert.exe) or blocked by antivirus | `src/fit/converter_run.cpp` |
| `CONV-E02` | the game folder was not found: nothing can be converted | an unusual install (`looked_in=` lists the folders and drives tried); pick it in the window that asks for it, or set [Convert] game_folder= in the ini | `src/fit/convert.cpp` |
| `CONV-E03` | the conversion stopped with an error | see convert_errors.txt beside the ini | `src/fit/convert.cpp` |
| `CONV-E04` | convert_models.txt is missing or empty: no style can be fitted | a copied or damaged install; run the setup again to put `converter\convert_models.txt` back | `src/fit/convert.cpp` |
| `CONV-W01` | esconvert could not be tied to the game: it may outlive a game crash | Windows refused the job object | `src/fit/converter_run.cpp` |
| `CONV-W02` | measuring a kind of style failed | see convert_measure_errors.txt | `src/fit/convert.cpp` |
| `CONV-W03` | the short run for reported styles could not start | esconvert.exe missing or blocked | `src/fit/convert.cpp` |
| `CONV-W04` | esconvert stood still for 15 minutes and was ended (started again up to twice a session) | a damaged game file, a blocked disk or a converter bug: send convert_errors.txt | `src/fit/convert.cpp` |
| `CONV-W05` | fitting styles to a face another mod gave the lead stopped with an error: the normal set stays (not tried again this session) | see convert_errors.txt in `converter\faces\<head kit>\` | `src/fit/face_sets.cpp` |
| `CONV-W06` | fitting the lead's clothes to another body stopped with an error (playing as a big-body character; the garments of that run show without a fitted copy) | see convert_errors.txt in `converter\converted\body\` | `src/fit/copies_body.cpp` |
| `CONV-W07` | fitting styles to a face stood still for 15 minutes and was ended (not started again this session; its row in the mod's menu starts it again) | a damaged game file, a blocked disk or a converter bug: send convert_errors.txt in `converter\faces\<head kit>\` | `src/fit/face_sets.cpp` |
| `FIT-E01` | the game cannot open a converted file: the game's own model is used for it | the file is damaged or was deleted while the game ran | `src/fit/body_fit_guard.cpp` |
| `FIT-W01` | converted styles are off for this version: the last session crashed while a converted file was loading | a crash while the game loaded a converted file (up to 30 s after the mod switched one on, or inside one of the mod's converted-file hooks), or two sessions in a row that ended without a close or crash the mod saw | `src/plugin/plugin_main.cpp` |
| `FIT-W02` | no longer written (up to 1.2.2-dev.4196: the game's file opening was not found; now an info line in the Fit log, converted files are checked with Windows' own CreateFileW) | kept so the code is never used again | `src/fit/body_fit_guard.cpp` |
| `FIT-W03` | a copy of a converted style for the other character could not be registered: that character shows the game's own model of it | the original model has no entry in the game's asset list, or the game did not take the file | `src/fit/copies.cpp` |
| `FIT-W04` | the last session crashed or ended unseen, not while a converted file was loading: converted styles stay on | a crash elsewhere in the game or the mod, or the game was ended from outside (the second such unseen end in a row gives FIT-W01) | `src/plugin/plugin_main.cpp` |
| `FIT-W05` | no longer written (up to 1.2.2-dev.1892: per-character copies were paused after a crash in them) | - | `src/plugin/plugin_main.cpp` |
| `FIT-W06` | the last session crashed inside a per-character copies hook: nothing is switched off | a crash of the game while it registered or drew a copy of a fitted style (send the logs) | `src/plugin/plugin_main.cpp` |
| `FIT-W07` | the game's store of hair strand files is full: hair not shown yet this session keeps the game's shape | a long session with very many different hairstyles (45000 places, some 40000 used by the game, none given back): start the game again | `src/fit/copies.cpp` |
| `UI-W01` | the game's alert could not be shown: the message went to another place | a menu was open | `src/ui/notify.cpp` |
| `UI-W02` | the banner picture could not be decoded: the window shows without it | damaged mod file | `src/ui/mod_gui.cpp` |
| `UI-W03` | the mod's row could not be put into the pause menu beside the rows of another mod | another mod or runner (LarpCity) changed the pause list in a way not known, or a game update | `src/dev/ui_research.cpp` |
| `UI-W04` | the mod's window chosen in the pause menu opened late: the mod's tick did not run in between | the loader (VISE) did not run the mod's tick while the pause menu was open | `src/plugin/plugin_pause_menu.cpp` |
| `UI-W05` | the mod menu's camera could not be made or the game's camera read: the game's own camera stays | a game update changed the camera calls, or another mod or script holds the camera | `src/styles/kept_styles_menu_stage.cpp` |
| `UPD-W01` | GitHub could not be reached: no update check this time | offline, firewall or a timeout | `src/plugin/update_check.cpp` |
| `UPD-W02` | GitHub's answer had no release tag | GitHub changed its answer or limited the requests | `src/plugin/update_check.cpp` |
| `UPD-W03` | the update check's thread could not start | Windows refused a new thread | `src/plugin/update_check.cpp` |
| `UPD-W04` | the update's Setup was not downloaded | offline, GitHub busy, or the update folder not writable | `src/plugin/auto_update.cpp` |
| `UPD-W05` | the update was not downloaded: the release gives no SHA-256 or is not the mod's own | the release was made without GitHub's file hashes | `src/plugin/auto_update.cpp` |
| `UPD-W06` | the present files could not be backed up: the update was not started | a file is locked or the disk is full | `src/plugin/auto_update.cpp` |
| `UPD-W07` | an update chosen in the menu was not installed | the Setup could not write the files or was ended (see `update\install.log`) | `src/plugin/auto_update.cpp` |
| `UPD-W08` | the update could not be installed while the game runs: the old files were put back | a file was locked or the Setup failed (see `update\install.log`) | `src/plugin/auto_update.cpp` |
| `UPD-W09` | the update was installed while the game runs but VISE did not swap it in: restart the game | VISE's plugin watch did not react | `src/plugin/auto_update.cpp` |
| `UPD-E01` | the downloaded Setup does not match GitHub's SHA-256: deleted, nothing installed | a broken download, or the file was changed on the way or on disk | `src/plugin/auto_update.cpp` |
| `UPD-E02` | the Setup could not be started | the antivirus or Windows blocked it | `src/plugin/auto_update.cpp` |
| `INST-W01` | a mod known to clash with ExtendedShops is installed (the line names the file and why) | an old or second copy of the mod, or a loader that fights VISE (tools/installer/conflicts.ini) | `src/plugin/install_check.cpp` |
| `INST-W02` | the install check found a problem: VISE missing or too old, or a file of the mod missing | an install by hand that left a file out, or an old VISE | `src/plugin/install_check.cpp` |
| `INST-W03` | files of the fitted styles are missing | deleted or moved by hand, or a cut-off fitting | `src/plugin/install_check.cpp` |
