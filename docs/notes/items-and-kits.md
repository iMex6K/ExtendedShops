# Items, kits and their files

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

## Items, kits and previews

- **Kit hash == item key.** A shop previews an item with `MISC::_INSERT_OUTFIT_COLLECTION_ITEM(collection,
  0x44E21C90 << 32 | key)` and puts the look on the ped with `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED`.
- `MISC::_GET_KIT_CATEGORY(kit)` (handler `0x03E862D0`) gives a kit's category; for tattoos it is the exact body
  position. It returns 0 while the kit is not streamed in, so cache only non-zero answers.
- Kit store: lookup `0x65FB0(u8 store, hash)` → `0x3E24460`. The store array pointer is at `0xAB566C0`, 0x30 bytes
  per store: +0x10 records (0x58 bytes, category at +0x18), +0x18 group count, +0x20 Swiss-table groups (0xD0
  bytes: 16 control bytes, 16 slots `{u32 hash, u32 record index, u32}`), +0x28 ready flag.
- A tattoo's pose and camera in the studio come from `MISC::_GET_KIT_PROPERTY_VALUES`. Answering it for an own
  item of the same list gives foreign tattoos the right pose.
- The shop menus write the focused tile's item into the player's blackboard (`PED::_SET_PED_BLACKBOARD_HASH(player,
  CC31EF4A, item, -1)`, shared.cs func_78577E; also 2C47B34C, FB84369B, 5DF47896 at a list change) and remove it when
  the menu closes. The nail salon has no camera of its own for the feet: the game sells only fingernails (kit category
  B7F3ECA1), no nail kit has property 002F77D9, and the barber/salon script makes no script camera. The mod's
  Toenails tab therefore renders a script camera on the feet while the key holds an NPC toenail
  (`kept_styles_toenail_camera.cpp`). The salon's view is the gameplay camera steered by a custom camera request
  (func_6FE56A, preset 94DA0DEB; target point via func_3A97DB), and its camera update calls
  `RENDER_SCRIPT_CAMS(false, ...)` every frame (func_3A9A7F, also func_063A05/func_0638EE): a script camera of the mod
  is never shown there unless those calls are skipped (dev.482 log: "rendering no, active no, gameplay camera yes").
- **NPC-only kits are streamed with NPCs.** The 30 "Tattoos/Face" kits (page 20) are only in the kit store while an NPC
  wearing them exists. Nine models together wear all of them: `g_m_m_m7mara_00`, `g_m_m_koltandassoc_00`,
  `cmp_weedg_f_00`, `csc_mom_msevn_m_00`, `g_m_m_koltandassoc_ldr_00`, `s_f_x_dt_tattoopatron_00`,
  `cmp_kdock_m_00`, `ie_gangi_f_00`, `s_f_x_pg_pearlhousesalon_00`. Ped model hash = first half of MurmurHash3 x64
  128 (seed 0) of the name; character kit = `joaat(name)`. `REQUEST_MODEL` loads the model but not its kits, and
  `_REQUEST_OUTFIT_FOR_BODY_TYPE_FROM_KIT` crashes when the kit is not in the store yet.
- Barber beard items are not appearance-table kits and have no kit category. Style pages for facial hair: 3 beards,
  4 beard colours, 5 moustaches, 6 moustache colours.

## Item tables

Sorted arrays of fixed-size entries, item key in the first 4 bytes, `{T* entries; u16 count}`:

| Object (pointer at) | Offset | Entry size | Used by |
|---|---|---|---|
| A (`0xABB9AA8`, read at `0x2ED2479`) | +0x18 items | 64 | transaction lookup `0x33397F0` `(db, key) -> record` |
| A | +0x30 item extras | 40 | purchase step |
| B (`0xABB75A0`, read at `0x20A075A`) | +0x58 item definitions | 0x68 | lookup `0xB1ED80` (130 callers: ITEMDATABASE natives, inventory, dressing) |

- A new item needs an entry in **all three**. Copy a real item's entries and replace every u32 equal to its key
  with the new key; with B missing, the inventory booked the template instead.
- Extend the tables **once, early**. Inserting entries while the game runs shifts entries that game code holds:
  it froze the game once. A saved game's inventory is checked against the tables while it loads, so the mod
  extends them from a start thread as soon as table B is built (count steady above 1000).
- Write the new array pointer first, then the larger count: a reader in between sees the old count on the
  longer array.
- VISE 0.9.5 and newer hook the lookup `0xB1ED80` too, for clothing other mods add (`VISE::_ITEM_INFO_ADD`): once a
  session, at the first call, and only while the function's first 16 bytes are the game's. The mod's hook therefore sits
  behind those bytes (`shop/item_lookup_stub.hpp`): push rsi, push rdi, `sub rsp, 28h`, key to esi, database to rdi and
  a call of the check `0x93E910`, whose answer (al) the code from byte 16 on tests. The stub undoes them and goes to the
  mod's lookup; the mod's call of the game's lookup does them again. VISE places its hook when a mod asks for it.
- Up to 1.3.1-dev.4315 (1.3.0 too) the mod took its hook off while a save was loading and had VISE place its five hooks.
  VISE stops every thread of the game for each and lists the threads anew while they are stopped. One of seven starts
  stood still there (2026-12-24, 12:41): the mod's last line was the call of `VISE::_ITEM_INFO_ADD`, VISE's log had no
  hook installed, 199 of 200 threads were stopped. Which lock VISE waited for is not known.
- Both sides publish new arrays: one that still holds the mod's entries counts as extended (`takes_over_grown_array`).
- `VISE::_ITEM_SET_ADD_TO_NODE` puts another mod's item into the game's own list of a clothing rack, at any time. The
  mod answers a rack from a list made once, so each ask looks for items that are new in the game's list
  (`take_items_other_mods_put_on_rack`). VISE's counter functions hook four `PLAYER::` interaction natives, again only
  on untouched code: the developer trace leaves those alone when VISE offers them (`wide_trace_leave_rack_natives`).
- Larp More Better 0.9.1 brings its own version of 452 functions (`larp.exe`: jmp rel32 to an import stub `FF 25`) and
  ends its start ("misdirected extra detour") when one of those jumps has been changed. VISE 1.2 loads the mod about
  1.5 s before that check, VISE 1.1 after it. Two natives of the developer trace are such places
  (`_RESET_WEATHER_OVERRIDES` `0x3E8FC40`, `PLAYER_PED_ID` `0x4504480`): it leaves them alone
  (`starts_with_runner_jump`, 2026-12-30).

## The kit store counts its holders (2026-12-24)

- Store 0 (`[0xAB566C0]`): a slot is 12 bytes, hash, record index and at +8 a 16-bit count. Every loaded outfit that
  names a kit counts once; at 0 the kit leaves and the store's last record moves into the gap, so neither a record's
  address nor its index may be kept.
- Insert `0x3E4A090(store, const u32* kit)`: a kit that is there only gets its count raised and nothing but the hash is
  read; for one that is not there a whole record is copied from the caller. Remove `0x3E4A410(0xAB566B0, store, hash)`
  takes the lock itself. Lock `0x4B40` / unlock `0x4D9DAB0` on `0x98D4618`, one thread may take it more than once.
  Larp More Better from 0.9 (which converts the game to a `larp.exe` of its own) puts jumps to its own code on 567
  places, listed in its `tools\*.json`. Of the mod's places three are among them: this lock, the text lookup `0x37580D0`
  and the texture maker `0x34BEB0`. A jump there is followed (`may_be_called`, `game/hook_target.hpp`); the log then says
  "kit hold: lock: called through another one's jump" (2026-12-26). The runner checks its jumps while the plugins are
  loaded and stops the start when one leads elsewhere ("misdirected extra detour" in its `play.log.err`), so a hook on
  one of these places goes in at the first tick (`install_hooks_of_the_first_tick`), not in `install_hooks`.
- NPC outfits given back took the kits of worn tattoos and garments along: tattoos came and went, and the game's own
  dressing after a load found no kit. `fit/kit_hold.cpp` counts the mod as one holder more for what the leads keep or
  wear, only while the kit is in the store and under the lock. Nothing is given back during a session.
- Of five worn NPC garments a load brought back two or three (issue 839, logs of 1.3.0). The mod remembered the one put
  on last; the others came back only where the inventory still marked them worn, and an older pair of boots that had
  kept its mark came back instead of the ones worn. The game filled the rest with clothes of its own. The
  marks go with the look: the booking (below) takes the mark of every garment the look it reads does not hold, and a
  garment whose kit is not there yet is left out of the look. Since then the save holds the whole look
  (`styles/worn_look.hpp`). The piece put on last is the record's newest NPC garment (`worn_garment_of`), no list of
  its own; a lone one (`KeptLists::only_piece_known`, save line `g`) is read from saves of 1.3.0 and older and written
  only where the whole look does not fit. As a list of its own it stayed set at the load of a save without lists.
- The game saves 1 to 2 s after the wardrobe closes (2026-12-24, dev.4311). Taking a garment off or putting an outfit on
  there takes the worn marks off at once, before the lead is dressed anew, so the marks count for the save. A game
  start dropped three of five marks without a line in the log.
- After a load the game's scripts can work an item transaction off (`_INVENTORY_APPLY_ITEM_COLLECTION`, reason
  `C2BB4AFA`, no key pressed) and dress the lead with `_ADD_INVENTORY_ITEM_TO_PED`: NPC glasses lost their mark and came
  off (2026-12-24, 6 s after the loading screen; at another load of the same day it came before the mod's dressing and
  did no harm). What the transaction is for is not known. The mod looks once, 6 s after its dressing.
- Where the save has the lead wear nothing (NPC trousers and shoes, no top), the game may put clothing of its own on at a
  load. It is told by its place, which nothing in the worn look dresses (`put_on_where_bare`), and comes off with the
  mod's dressing; it does not enter the worn look. From the first look at the dressed lead on, or once a clothing store
  or the wardrobe was open, what is put there counts as worn.
  With those clothes comes a bracelet of the game's (`6539DB49` on Lucia, dev.4316), which goes too
  (`game_extras_on`). Lucia keeps a top on when she would have no bra under it (`kept_for_decency`). The wardrobe takes
  off no trousers or shoes, and Lucia's tank top stays under what she takes off.
- An NPC shirt put on and taken off again in one wardrobe visit was put on again as it closed (dev.4316, 2 of 2): at the
  second press the wardrobe asks for no garment any more, so the press was not seen. The worn mark goes at once and
  counts now (`note_picked_garment_taken_off`).
- A look names a garment with its way of wearing (part tag: trousers `1AB6387F` as `0CA9532A` without a belt, as
  `44E21C90` with one). The mod's dressing named the plain way, so after a load the trousers had a belt, though the
  saved outfit held the right tag (dev.4317, 3 of 4 starts). The way is read off a copy of the lead's look and kept
  beside the worn look (`kept_styles_worn_ways.cpp`, save line `a`, `way` in KeptStyles.txt); a garment without a known
  one goes on in the first way it lists, as the stores put it on (`garment_first_way`).
- Lucia's piercing set `022B34A7` went off for good as the styles were put on anew 20 s after a start with her save
  (2 of 2, dev.4317): taken off and applied in one tick, the game left it off, though the look named it. Why this one and
  none of Jason's is not known. What such a renewal loses goes on once more (`put_back_what_a_renewal_lost`).
- The game can give the lead standing by other clothes than the save's before the first switch to them (Lucia,
  2026-12-26 03:45:33: jeans, top and the NPC garment `01DBA7AB` in place of the save's). The mod took the clothes for
  stand-ins and put the save's NPC hat and glasses on beside them. Told apart by the game's own clothes of the record
  (`game_dressed_anew`): the game can always draw those, so a stand-in never replaces all of them.
- The game's dressing at a character switch looks like a wardrobe that closes (outfit "Nightwear", 5 s before the mod
  dresses the lead). Until the mod's dressing after a load is through, it says nothing about what is worn.

## Character kit files

`packs.rpf/packs/base/data/character_kits_streamed.rpf` holds one file per ped model (file name = model name, or 16
hex digits = model hash): the kits the model's outfits can use. Records are 0x58 bytes: kit hash at `+0`, a count
twice at `+8` / `+0xC`, kit category at `+0x18`. A second kind of record is a **variant** `{kit, base kit, 24 zero
bytes, ...}` with no category of its own (it takes the base kit's). Loading a model's first outfit (see above) brings
all of its kits into the kit store. `tools/gen_npc_styles.py` turns a scan of these files into the mod's tables.

## Hair strand parts (type 88)

A hairstyle's strands are type 88 resources named `<model name without _full><suffix>` (`_base`, `_nape`, ...,
each with `_lod1`..`_lod3`). The game's model data lists a model's parts by their hashes (dressing.md, 0x694620); no
file read so far does, so the converter tries the suffixes in `tools/esconvert/src/hair_suffixes.txt`, and since
1.3.3-dev.4355 the mod names it the listed parts too (`<model> <kit> parts <hash> ...` in `convert_priority.txt`). A
short run knew the others only from a table of guessed owners: some 15 of about 100 hairstyles looked at on 2026-12-26
lacked parts, which hung in Jason's face or at his temples in Lucia's shape. A model without all its listed parts
counts as not fitted. A part under an unknown suffix is placed by its points alone ("all88"), and
a part that lies near both base heads or far from both stays as it is (`convert_unplaced.txt`). Most of those were
male parts at the neck and lower edge (male neck height is where the female head sits): on Lucia they floated 9 cm
too high. Names were found by hashing known model names with suffixes built from the words of hair names in
`names.txt` (MurmurHash3 x64 h1, seed 0, lower case): `_nape2`, `_base_bottom`, `_bottom_transition`,
`_dreads_bottom`, `_shortlocks`, `_pony_ends`, `_backextra`, `_base_burnt`, `_fringe_braids`, `_stubble2`,
`_moustache`, `_mustache_base`, `_beard_hairline`, `_dreads_ponytail` (47 of 217 unplaced parts, 46 of them male).
The rest take the body of a known part they lie on (LOD siblings share their points), checked first on named parts.
The mod streams fitted files only for the models the player wears or looks at and finds a model's strand parts by
the name prefix, so a part written as `<hash>.strands` never got its fitted file. Since 1.1.0-dev.137 such a part is
written as `<model base>__<hash>.strands` when a known part of that model covers it; 381 more suffixes (`_topfill`,
`_fade3`, `_base_back`, ...) came from a second hash search over all placed unnamed parts (395 of 1214 named).

## Teeth and grillz

- Every adult ped wears the same teeth: `teethmodular_fr1_000_regular_ws00_full` (female) and
  `teethmodular_mr1_000_regular_ws00_full` (male), with `+hi` (about 3,600 vertices) and `+lo`; Jason and Lucia have no
  teeth or mouth model of their own. The female teeth sit 2.2 mm farther back and 1.9 mm lower than the male ones moved
  by the male-to-female head move.
- Upper teeth hang on bone `B724BD57`, the lower ones on the jaw `B995B182`; single teeth have bones of their own. The
  grillz use the same bones (`fr1_001` / `mr1_001` upper row only, `mr1_004` both rows), so a fit in the bind pose holds
  when the mouth opens.
- The four grill models (`teethaccsgrills_fr1_001`, `mr1_001`, `mr1_002`, `mr1_004`, `_regular_ws00_full`) lie on the
  tooth surface itself: `mr1_002` and `mr1_004` are behind the tooth front in 20 and 30 of 100 places (up to 6 mm),
  `fr1_001` and `mr1_001` up to 0.7 mm. The converter lays them over the wearer's teeth
  (`tools/esconvert/src/teeth.rs`).
- Grill parts (184 bytes, kit file `character_kits_streamed.zmt`) carry either a real texture set of their model
  (`fr1_001`: `DB74B933...` / `6EB9DCFF...`, `mr1_001`: `010BEF70...`; the set of the other body draws black) or the
  palette set `D2288F45 13B3A5B9 8DC90D48` with a palette name at part +0x40 (`fr1_001` `C31870ED`, `mr1_001`
  `D23C8F39`, lists in `kit_settings.zmt`). A palette part is coloured by the kit record's tint bytes (+0x20, three
  bytes; +0x1C goes with them, `2071BB12` on the game's grills). NPC Grillz `3B367C8F` and `9CB0EAB2` are the
  game's templates with tints `FF FF FF` (unset) and draw nothing when worn alone; the game's own grills are kits
  made from them (`5E8B3D38`, `11E6C54D` and their children) with real sets or tints. Kit records are 0x58 bytes:
  kit, base, part count twice, parts pointer, category, +0x1C, tints.
- Kit properties: record +0x30 points to entries of 24 bytes sorted by key (key, 0, u32 count twice, pointer to
  u32 values), +0x38 two u16 counts. `2D497CDB` (joaat `kittype`) is `3AA5D196` (`garment`) on the kits the game
  puts on and `F68E1EC3` on 103 templates its own kits are made from; `1C65C1AA` lists the part slots a kit shows
  (`5E8B3D38`, made from `3B367C8F`, lists the template's five part slots); templates have none. The look build
  leaves a template out on every ped: copies loop test 1.1.3-dev.401 put `3B367C8F` and `9CB0EAB2` on Jason and four
  NPCs of both bodies, all missing, while `2D949F89` and `052BB0D0` (made from them) stayed on; kittype `garment`
  alone (dev.406) did not keep them on, nor did the shown-slot list (407), the colour (408), all properties of
  `11E6C54D` or palette names 0 (probe dev.409). With the whole record of `5E8B3D38` the template stayed on all six
  peds. Taking away the parts' map of hidden zones `35FF19D7` (part +0x58, reference +0x60, u16 counts +0x68, only on the 1271
  kits other kits are made from) and the store's field +0x54, with the real grill's properties and colour, was still
  not enough (dev.433). The cause is the parts' materials (dev.441, 2026-12-16 16:45): templates draw with the
  palette set `D2288F45` / `13B3A5B9` / `8DC90D48` and a palette name at part +0x40 (fr1 `C31870ED`); only the 601
  kits other kits are made from use it, the kits made from them name real materials. With the materials of
  `5E8B3D38` / `11E6C54D` in each slot, both templates stayed on Jason and four NPCs. `fit/kit_templates.cpp` writes
  the materials of their game grill into the store's own parts, sets +0x54 0 and gives them the colour of the game's
  grill made from them (1.1.3-dev.492; in place since 1.2.2-dev.1861).
- Part +0x40 is the part's own layer and the map `35FF19D7` the zones it hides, per layer (u32 layer, 32 bytes of zone
  bits; a vertex names its zone in the first byte of slot 26). Only templates name them, the kits made from them
  inherit both. Piercing sets and grills hold every piece in one model and hide zones of layer `275822C4`: each part
  slot (way of wearing) leaves out other pieces. Set `piercingsmulti_fr1_020` (template `D1BDBEB4`): ears 0, 1, 11, 33,
  34, nostrils 10 and 16/17, brows 21 and 26, bridge 31, septum 32 (the brow and nose pieces are only in the `+hi`
  model); an NPC wears it in way `C259C4D2`, which hides all but 0, 10 and 16. The mod cleared both fields in the
  shared templates up to 1.3.0, so NPCs showed every piece (issue 848, read from the files 2026-12-24).
- The kit store owns a record's parts array and frees it: when it removes a record it moves the last one into its
  slot (+0x3E4A894, the 184-byte part array assign +0x55682B0 frees the old parts and their lists through +0x3AB0).
  +0x3AB0 asks each of the game's allocators whether it owns the pointer and stops at `int3` +0x3BF4 when none does.
  Parts the mod allocated itself (`VirtualAlloc`, 1.1.3-dev.492 to 1.2.2-dev.1832) crashed CNF there 2026-12-18
  00:32 while NPC outfits were given back in the Piercing Sets tab (freed pointer page-aligned, its parts in the
  piercing template material `D01C36CA...`). Never point a store record at memory the game did not allocate.
- The game leaves a piercing off when a look holds a piercing set (`1B2AE76C`) and an ear lobe piercing (`CC2298F7`),
  although their categories differ; upper ear, nose, brow and lip go with a set. With a lobe piercing worn all 62 set
  tiles showed nothing (2026-12-23). The mod counts both as one place (`styles/piercing_places.hpp`).
- Body piercings (read from the files 2026-12-26, issue 747): one model per body (`bodypiercingsmulti_fr1_000`,
  `..._mr1_000`) and one chain of kits, category `800930D2` (`bodypiercings`), which no shop item has. Women: template
  `41B72B4D`, made from it `A6F78952` (metal `99DACB59...`), from that the worn `809A989F`; men `07552547`,
  `BC14197F`, `7797ABFF`. The template's 21 (22) ways each hide all pieces but one design, by the second byte of vertex
  slot 26 minus 1: navel 14 to 18 (ways `AEFFA9B4 04AD5512 1370F299 E91A9DED 67E81B86`, the second is Bae-Luxe's),
  nipple pairs 0 to 13, the other ways combine two or three of them. `80D01CDE` and `DAECEEB7`
  (`piercingsmulti_?r1_026`) have the category of the face sets and hold three more pairs. A shop names no way, so
  `fit/body_piercings.cpp` answers the lookup for a kit of the mod's own per design: the template's record with that
  way's part as the plain one and the metal of the kits made from it, all in the mod's memory.
  `800930D2` takes off itself, so the breast designs have `1D6C8B51` instead (game test 2026-12-27: before, the second
  piercing pushed the first off). It is the garment category the game gives `B468CDA8`, made from `80D01CDE`. That kit and
  `5D33CB22` are black; the metal is in `1A342614` and `1886794A`, made from them.
- Pieces hidden under `275822C4` count for a layer, not for a part (game test 2026-12-27): of all worn parts with the
  same own layer (+0x40) one list is used for all. A navel and a breast piercing on `BC768C55` showed only the one put on
  last; the pairs of `80D01CDE` / `DAECEEB7`, on `8FF4334D` like the face sets, showed the pieces 0 and 10 for every way
  while a face set that leaves those (`08CD164A`) was worn. So the breast designs are on `036191EA`, one of the 64 layers of
  `kit_settings.zmt` that no part of the game has or hides (counted over all kit files). Beside each layer the file
  lists the kit categories on it (`8FF4334D`: `1B2AE76C`, `BC768C55`: `800930D2`).
- The same between a set and the single piercings, which have the sets' layer too (2026-12-29). An NPC wears a set in a way that
  hides most of its pieces: Vicki's `222A479C` shows only ear rings and hides piece 31 in most of its ways. Nearly all nose
  piercings and the lip piercing `B2327D3B` are zone 31, so a lip piercing bought as Protagonist Swap's Vicki was never drawn, in
  its fitted copy, drawn out to a 13 mm pin or as the game holds it. Lucia wears the same set in the plain way, which leaves 31, and shows
  both. Zones of the single models: nose 31 (`nosehoop_fr1_004` 0), lip 31, 36 and 0, upper ear 0, 2 and 12, lobe 1 and 11, brow 21,
  26 and 27. `fit/single_piercings.cpp` puts those of nose, lip and the upper ear ones of zone 2 and 12 on layer `4B46CDA3`, which
  no part has or hides. Headgear hides 0, 1, 10, 11, 20, 25, 26, 27, 30 and 35 of the sets' layer, so the others stay on it.
- A tattoo studio fills a tile's look from the tile's own look and a copy of the lead that lasts the whole visit (look trail
  2026-12-28, dev.4386). The mod's kept styles were in that copy, and the fill takes both body piercings of a place (`E57D682A`
  and the worn `E57D6829`); the ped then shows the worn one on every tile. So a piercing or grill leaves the copy once a tile's
  own look holds another for its place, and goes back in for a look with none (`shop/look_sources.hpp`). `_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION` holds no
  piercings.
- `copies_hooks` detours the kit lookup `0x65FB0` at the jump that ends it (`0x65FC1`, to the search `0x3E24460` with the
  store's place in rcx), so its first 17 bytes stay the game's. On the first bytes the hook switched off whoever checks
  them: our own step that gives NPC piercings their metal (2026-12-23) and Mandy's ReLove, which then knew no slot of
  a piece and left the mod's hairstyles off its Lucia (2026-12-28).
- NPC piercing sets have templates too (2026-12-18): 25 NPC piercings draw with the palette set `D2288F45` and a
  palette name `8FF4334D`, tints `FF FF FF`, and showed nothing in the studio. The kits made from them name
  `D01C36CA...` or `2E679672...` materials (per model), either on every part slot or only on the slots of their
  `1C65C1AA` list (most list one, `44E21C90`). `tools/gen_identical_styles.py` gives each template the material of
  a kit made from it whose look no listed style shows on every slot (`generated/piercing_templates.hpp`, worn
  through `fit/kit_templates.cpp`); where only a listed kit showing every slot is left, the template is its proven
  copy (1.2.2-dev.1831).
- The game's grills are colour variants of two kits made from the templates, `5E8B3D38` (Lucia's `fr1_001`, five
  parts in real materials) and `11E6C54D` (Jason's `mr1_001`, fifteen parts): each sold grill names one of them as
  its base, has no parts of its own (`2D949F89` / `052BB0D0` add two gem parts) and differs only in its properties
  (the shown part slots `1C65C1AA` pick the design) and its three tint bytes at +0x20 (palette indices 0x00-0x3F):
  Lucia's Gold Panels `14A3ED98` `22 3B 34`, Gold & Diamond Bejeweled `E267091F` `13 3B 13`, Gold Window Frame
  `F33AAAC6` `1D 3B 1D`, Gold Canine Panels `492B56B6` `31 3B 31`, Gold & Pink Bejeweled `2D949F89` `3B 1D 3B`;
  Jason's Gold Panels `27DAF62E` `3B 22 3F`, Gold & Pink Bejeweled `052BB0D0` `3B 1D 3F`, Diamond Bejeweled
  `3FC7A60F`, Window Frame `AD01C06A` and Canine Panels `B29F0BB8` `3B 3F 3F` (+0x1C `2071BB12` on Jason's, 0 on most
  of Lucia's). The palettes are named in `kit_settings.zmt` (`C31870ED` 182 entries, `D23C8F39` 272; an entry is a
  name hash and an index byte, no colour). The mod's own grill colours are such kits under a name of their own
  (`fit/grill_colours.cpp`, `tools/grill_colours.tsv`): the game grill's record with other tint bytes, answered at the
  kit store lookup `0x65FB0` like the per-character copies.
- The three tint bytes are colour zones (test 1.2.2-dev.961 on Panels and Bejeweled of both bodies): the first
  colours the grill's body, the second its stones, the third showed nothing on those designs (maybe used by another
  design). Two-tone grills are therefore body and stones in different palette colours.
- The tints colour a grill only with `2071BB12` at record +0x1C: every one of Jason's grills has it, of Lucia's only
  Gold & Pink Bejeweled `2D949F89` (which also draws its body slot in `6EB9DCFF`, the others in `DB74B933`). Lucia's
  own colours made from her other grills (+0x1C 0) all looked the same gold in game (1.2.2-dev.1741); the mod's own
  colours now carry `2071BB12` (unconfirmed in game whether the texture matters too).
  Jason's Bejeweled drawn with Lucia's texture `DB74B933` stayed gold and white (2026-12-23), so the colours come from
  the tints. The test tiles are gone; their numbers 113 to 119 stay unused.
- A kit part's words at +0x10 are 64-bit texture names (diffuse, then normal and a third map) that override the
  drawable's shader parameters: the grill drawable names its five textures by such hashes only (shader parameters
  of type 6) and holds no texture data. Textures live in the `.ttpf` stores. A kit made from a base can override one
  slot's textures with a part of model 0 (`2D949F89`).
- A game beard item names an outfit, and the kit in it can be one the NPC style tables list too: Pencil Mustache
  `013D77F8` puts on kit `9CE0FB76` ("NPC Beard 196"), Half Horseshoe Mustache `078C943A` kit `7BF39BA2`
  ("NPC Moustache 6"), Horseshoe & Growth `D34B1C10` kit `24ADB8C0`. Dressing a ped from a look also books the
  inventory: every item whose kit the look holds is added and marked worn. An NPC style's kit is its item, so the
  engine added that item to the single beard slot and the bought game beard left the save (count 0, paid). While the
  game dresses from a look (1.5 s from `_ADD_INVENTORY_ITEM_TO_PED`), the item lookups answer "no item" for the
  kits of the game beard worn (`set_kits_of_worn_game_items`, `shop/look_booking.cpp`).
  Most of the game's beards have such a kit (33 NPC styles, with the 20 of the make-ups in `npc_styles_in_game_items`,
  `shop/style_copies.cpp`), as Unkempt Full Beard `34AF6B37` with `E8E55D0E`. A load books the save's look itself, 8 s after the loading screen comes
  up and before any look goes on a ped: `03E8FCBA` -> `03E971B8` -> `027C6B8E`, which asks the item definition lookup
  about each kit first and puts the item into the inventory. The inventory cannot be asked by then which beard is worn,
  so that one caller gets "no item" for all of them during a load, except those a lead bought as NPC styles. Not the
  other callers: `0288B4EB` reads the save's inventory and drops what has no definition.
  Nearly all game make-ups (49 of the 54 the shops show) have the same fault with their brows and lashes: EA0CE93C puts
  on DC1FC815 and BB0A7FD4, both NPC styles. 0.1 s after the purchase the lashes took the worn mark, and the shop's
  remove took only them off. A look is booked by a native of its own at `03E8FC80` (ped, collection, kits), which the
  game's scripts call after a dressing, and only through `027C6B8E` (the whole code searched). So for these kits only
  that caller gets "no item" (`shop/look_booking_hook.cpp`): they have tiles of their own the menus look up. As they are no
  items then, two more places know them: `take_off_unbought_previews` leaves the kits of a worn game item alone (a try
  without that, 2026-12-24, took the lashes off after the shop), and `on_item_used_up` takes them off with the make-up,
  as the game takes off the item alone.
  The booking `027C65E0` (ped, flags, slots) copies the ped's look at `027C660F` and then works on the copy: worn items
  of most slots whose kit is missing lose the mark; each kit's item is marked worn, or added if the inventory lacks it;
  last, an item with a record at `03E479A0` (kits at +0x3C / +0x40: make-ups, beards, game hair) is marked worn when all of its
  kits are in the look and not worn when one is missing (`027C7B1F`, reason `058D61C1`). Two faults came from there
  (logs of 2026-12-26): Jason wears the mod's own kits `A355B400` and `C44003C1` in place of DC1FC815 and BB0A7FD4,
  so EA0CE93C lost its mark for good; and a purchase for the lead who only stands by booked the two as items of their
  own. The booking now reads own kits under the game's names, and the kits of a game make-up or beard the look shows in
  full are no items for that one booking (`plan_look_booking`). Nor are those of a worn one it shows in part: bought
  in place of another, a make-up is worn before all its kits are in the look, and a look with only some of them is booked
  in between (Lucia, 2026-12-26 13:05: DC1FC815 and 18C412D7 went into the inventory that way, and the next purchase
  took one of them out in place of the make-up it replaced).
  The game's own make-up cannot be bought again on its tile right after its remove: the press does nothing until another
  tile was looked at (seen before as the game's own way, again on 2026-12-26 13:05:18).
  The same goes for everything the lead wears through an own kit of the mod (a copy fitted to the body), read in the
  code on 2026-12-26. First pass (`027C68DF` to `027C6ADE`): each worn item loses its mark unless a kit of the look has the
  name at +0x28 of the item's definition. Left out are the slots 1E13E02C (tattoos), 68146FBF (hair), C428C925 (its
  colour), D1845892 (make-up), 1EEEB258 (beards), 20F5CBCB, 57C0879C, 104DDB0A, 9FD13851, A2539C60; so it hits clothing,
  piercings and grills. Second pass: each kit of the look is asked for the item of its name, and an owned one is marked
  worn. An own kit's name fits in neither. Jason's piercing `AAEE7116` (own kit `D5A40D03`) was on him without a mark while
  `BF4F47CE`, without a copy, had one (07:38:42); a grill lost its mark 150 ms after the purchase, and Lucia's beard
  `34AF6B37` after a night's sleep. The booking reads the own kits of all items the lead owns under the game's names now
  (`plan_look_booking`), so the game marks them itself and nothing asks for marks afterwards. `STYL-W23` tells of a style
  worn without its mark. Clothing has own kits while a lead plays
  as somebody of another body, and since 1.3.5 while another mod changes the lead's body.
  UNEQUIP in the tattoo studio clears the item's mark, takes the kit out of the tile's look with
  `_REMOVE_OUTFIT_COLLECTION_ITEM` and puts a look on the lead that `_FILL_OUTFIT_COLLECTION_WITH_FILTER_ASYNC` makes from
  the tile's look and the studio's copy of the lead (shops.md). An own kit was in both: left in either, it went back on and
  the booking of that look marked the piercing worn again (Jason, `08CD164A` as `77876A5F`, 2026-12-26 16:54 and 17:02).
  `_REMOVE_OUTFIT_COLLECTION_ITEM` and `_REMOVE_OUTFIT_KIT_FROM_PED` of a script take the own kits along
  (`shop/own_kit_calls.hpp`), and own kits of jewellery and clothes stay out of the lead's appearance, the other source
  of these looks (`shop/appearance_copy.hpp`): a copy for a neighbour tile, the stored outfit `3DB5F65A` for the lead's own
  look after UNEQUIP.
  The item wheel (script `5B5EEFFE`) reads what is worn from `_GET_EQUIPPED_ITEM_KIT_DATA_FOR_PED(ped)`: a pointer to an
  array object (count +0x08, entry size +0x10, entries from +0x28: kit, way of being worn, ...), asks each kit's tags and
  then `_ITEMDATABASE_IS_KEY_VALID`. Under the own name `F14C057A` armour `AA9DECEF` was no item: no ON / OFF, no TAKE OFF,
  and bucket hat `0913B88F` (`52C2511A`) was called "Unsaved Headwear" (issue 1149, seen with dev.4487 on Lucia as a dancer
  of her own body type, 2027-01-01). Since 1.3.5 clothes are fitted to a body another mod gives the lead as well, so it
  also came without Play as. The list names the game's kits now, and `_GET_ITEMSLOT_KIT_FOR_PED(ped, kit)` (the way a
  kit is worn in) answers for them (`shop/worn_kit_names.hpp`). The armour protected all along (150 in both cases). At home
  the game itself greys TAKE OFF out for armour.
  Hair has one place in the inventory: booking a look with another hairstyle takes the bought one out (count 0), and the
  next look with it puts it in again, by its name. Lying down does both within 70 ms: first the look stored with the
  bed's clothes, which holds the hairstyle worn when it was stored, then the look worn. A bought hairstyle drawn by an
  own kit named no item in the second one and was gone with the next save (Jason, 2026-12-26 16:04:52 and 16:17:35). So
  the bought styles count as owned there while the inventory lacks them (`bought_styles_drawn`).
  The short hair the studio ties the hair back to is an item as well (`BF6FF707`): booked, it held the place of the
  bought hairstyle until the studio was left. The game saves by itself about 30 s after a purchase, in the studio too,
  and a game ended there after that had lost the hairstyle (Lucia, 2026-12-30 17:16). `own_hair_while_tied_back` names
  the own one for that time, and any other hair a look shows is no item then (`leave_stand_in_hair_out`).
  The save still holds the tied-back hair as the look, and at the game's start that look is booked 0.3 s before the
  loading screen is seen (17:43:38.255): the start counts as a load as well (`g_load_dresses_until`).
  That guards bought NPC hairstyles only. Jason lost a hairstyle of the game and his beard the same way (18:00:54). So
  a save made in that moment names them in the mod's own data (`KeptLists::hair_tied_back`, `beard_off_with_it`), and
  after the load they go back on as after a visit; the look booked then brings the items back.
  A game beard of several kits came back with one of them after a load (Jason, `8C5B9DDA`, 2026-12-30): right after the
  purchase the game copies the ped's appearance and stores it, and there `put_game_kits_into` swaps the fitted copy for
  the game's kit `E8E55D0E`. That kit is an NPC style as well, so the insert passed for a style looked at and the worn
  beard's kits left the look. The swap is marked as the mod's own calls now (`detour_copy_to_stored`).
  Taking a kit off a ped has the game book its look some 20 ms later. Lucia bought the NPC brows `06A6DFCF` and took them
  off 1.6 s later, 4 ms after the mod had taken the brows before them off her: the count went to 0, and 23 ms later it was
  1 again and worn (2026-12-26 18:44:44.536 to .577), as she still had them on in the look booked then. What a shop's
  remove took off is no item for a booking until it is bought again or the visit ends (`leave_removed_styles_out`).
  So a worn kit that only has to be drawn anew is never taken off first: the game answers that booking with a look of its
  own, which races the mod's. Taken off in the tick the look goes on it was no better: the answer came 90 to 420 ms later
  without the pieces and the lashes of a bought make-up were gone (beside Mandy's ReLove, 2026-12-29 22:40:48, 22:51:48
  and 23:00:31; no such answer after a dressing that took nothing off). It gets another name in the look instead
  (`copies_name_to_draw_anew`): the game's where the ped draws the fitted copy, the copy's where it draws the game's. Only
  a piece without a fitted copy (a grill whose parts were changed in place) still comes off (`g_renew_on_apply`).
  The booking's last pass (`0x27C77FD`) goes through the items of make-ups, beards and hairstyles: the worn mark is set
  while the look shows each kit of the item's list in the listed way (`{kit, way}`, 8 bytes each), else taken off. The
  pass before it (`0x27C6B31`) marks the item of each kit in the look that is not marked yet. A look's entry points to a
  kit object, name at `+0x50`; the store's record of the kit is as big (0x58) and has the name at `+0x00`.
  Mandy's ReLove puts Mandy's brows and lashes in place of those of a game make-up (`17401627` and `0EE54B75` of
  D7286217), so the look never shows it in full: the booking takes its mark, the save drops its colours and a cold start
  its lashes. It also puts each tile's look on the lead, and its default look over a tile once fewer than 26 of its 39
  pieces are left, hair included. The game books what the lead wears. That is that mod's to change (docs/mod-api.md), the
  guide names it.
  `MISC::_GET_ELEMENTS_OF_OUTFIT` with a last argument of 0 does not list hair and make-up, though the outfit holds them.
  With 1 it does.
  A shop takes the lead's appearance from the stored outfit `3DB5F65A` and copies the ped only when that is empty (shared
  script, `func_39B841`). A load drops NPC styles from it, so the mod stores the look anew after its dressing. Beside
  another mod's face it did not (that face would get into the save): a clothing store left the lead bald after a load, or
  brought back the tied-back hair the studio had stored (Mandy's ReLove, 2026-12-28 08:35 and 08:45). Then the mod puts
  only its worn styles into the stored outfit (`styles/stored_appearance.hpp`), and the bought clothes into the stored
  outfit of clothes: a necklace bought later brought the top worn before back (2026-12-28 18:02:29).
  Beside Mandy's ReLove and Protagonist Swap the look a dressing asks for is not always on the ped when that booking
  comes: they answer with a look of their own and wait for its files, while the script books 10 ms later. The top just
  bought is booked as not worn, the one before as worn (2026-12-29 03:40:34), and the previews that follow end that mod's
  second try. With Mandy's own look on, the looks of the shop's preview ped go on the player too and are booked: a style
  only looked at is owned then. Both are left to those mods.
  `STYL-W01` beside that mod says it answered a dressing before its own look was loaded; the next try 1.5 s later takes.
  `_REMOVE_OUTFIT_COLLECTION_ITEM` always answers 1, also for a kit that is not in the look (1093 of 1093 calls,
  2026-12-29): whether one was there has to be read from the look first (`kits_in_look`). Into its shop looks the game
  copies what the ped wears by its own name, so beside a swap mod's face our fitted copies come in as pieces of their
  own; `style_named_as_the_games` puts the game's kit in their place.
  Mandy's ReLove takes an outfit as its character's only while two thirds of her pieces are in it (26 of 39), known by
  the kits' names. Under the names of the mod's fitted copies four of them were missing, so it put her whole default
  look over the tile (after a cold start, 2026-12-28 17:11:48). Beside another mod's face the copy of the appearance
  names the game's kits (`name_kits_for_another_mods_face`), and so do the looks the mod copies from the ped itself: a
  cap put on the preview in place showed the default look for a moment (2026-12-28 22:39:53, 25 of 39). These inserts
  count as the mod's own, else the shop's look takes the first of them for the style looked at.
  Of the lead's own clothes none is among her pieces, so their names do not matter; her toenails are (`F2399373`). Ten or
  eleven of the 39 are her clothes, so 28 or 29 are left with the lead's on, and bought make-up, brows or nails take the
  place of more. With 26 left one own name was one too many: a remove in the barber gave 25, her default look and then
  that mod's "everyday clothes" went on, and the lead's trousers and jewellery were booked away (2026-12-29 07:54:48,
  the figure's look with a piercing's relief). So nails keep the game's name when worn clothes get their other name
  (`fit/clothes_names.hpp`), and looks copied from the shop's ped are named as the game's too. Taking worn clothes off
  the ped instead, to have them drawn anew under the same name, loses them: that mod asks for its own look in between
  (socks and trousers, two cold starts, 2026-12-29).
  Three more pieces go after a remove in the barber: the game brings the lead's own brows, brow colour and lashes for it
  (`2E50B2E8 776B20B8 5305781B`), and that mod's default look follows. That is left to it.
  `_REMOVE_OUTFIT_KIT_FROM_PED` makes the game dress the ped anew from the kits it draws, by the fitted copies' names. A
  style only looked at was taken off the shop's ped that way: 24 and 25 of her pieces, her default look on the figure, and the
  player got that as the shop closed (2026-12-29 22:44:02, 2026-12-30 00:00:52). Beside another mod's face the
  figure's own look without the style goes on instead (`kept_styles_shown_off.cpp`). The game's copy of the player for the
  shop's figure (`_CLONE_PED_ALT_ASYNC`) has the copies' names too; that mod puts the worn look on it, so nothing is lost.
  `_GET_ELEMENTS_OF_OUTFIT` never named nails in the logs, with hair and make-up asked for too: her toenails kept our name in every
  look the mod copied without naming clothes anew, and a cold start with a bought game make-up (her lipstick, brows and
  lashes out for it) had 25 (2026-12-29 16:21:49). They are named from the kits the ped draws.
  Once the player's purchases alone leave fewer than 26, no name helps. A bought brow make-up is put on by the mod and
  taken off again by that mod within a second: it puts its composed look on anew, with her own brows (10:05:21).
  That mod's character brings make-up, brows and lashes of its own, some of them NPC styles the shops sell, and the
  game books them in the lead's inventory: owned and worn is no sign of a purchase there.
  Every game make-up brings brows and lashes, so the game takes the lead's own out for it and never puts them back by
  itself. An NPC make-up brings none: after EA0CE93C the tile of `063E4C97` and the lead who bought it had no brows
  (2026-12-28). `complete_own_face_in_parts` puts the own ones into the copy of the worn look before the shop makes the
  tile's look from it, `take_out_of_stored_appearance` into the stored outfit at a purchase. Put into the finished look
  right before it goes on they were not drawn (2026-12-29 12:26:05).
  Mandy's ReLove leaves `5A8E7E54`, one kit of the make-up `6F7E211C`, on the player when that tile was only looked at,
  and takes Mandy's own lipstick off beside any make-up that paints lips. That is left to it.
  Five make-ups name Lucia's face set (`2E50B2E8 776B20B8 5305781B 72C83830`) for either lead. In Jason's shop look they
  took the place of his `025F155A` and `5D08BCE5`; `keep_own_face_with_game_makeup` puts his back.
  The shops leave such an NPC style out (`game_item_of_kit`, `shop/style_copies.cpp`); all shop
  items were asked for their kits, these three pairs are the whole list.

## What is worn together: the garment category
- A garment's category is the property `D4A5BD74` of its kit in the way it is worn (`0x3E49490`: out, store, kit, way),
  else the category in the kit's record (+0x18). `0x2778000` adds the categories that come off for one, from a table by
  category. The look build asks both, and so does `MISC::_GET_GARMENT_CATEGORY_AND_CONFLICTS` (`0x3EB1D10`; its third
  argument has to be an array of a script, a null one crashes the game).
- Game swimsuits name `6EA295D5` there, polos `B83A569E`; most T-shirts name none. Many NPC garments lack the property:
  the swimsuit `07A0507C` and a T-shirt left each other on. `shop/garment_category.cpp` answers for them with the
  category all game garments of the kind share (`generated/garment_categories.hpp`).
- Tops over each other (2026-12-30, read from the kit files): T-shirts are `B7174333`, long-sleeved ones often `072C7253`,
  fitted ones `DF53B6D5`; shirts (`1B3E549C`), sweatshirts (`690FFEE0`, not over fitted ones) and hoodies (`70D4BE6A`,
  `B70A8435`, zipped `43E94BE9`, `F9DB3235`) leave them on. Hoodies `E4928B96` go over nothing. The NPC tops have the same
  categories, crop tops too (most `B7174333`): about 5,900 of 6,200 tops are listed in `generated/top_layers.hpp`. The
  mod left one single top beside an NPC top until then, so a long-sleeved shirt was gone from under an NPC hoodie at the
  next dressing.
- The table of what comes off is in `kit_settings.zmt` (2069 categories, 40-byte entries of block type `0x108`: category,
  count at +0x10, list at +0x18). The motocross suit is worn as a whole there: chest guard `84FA8D2E`, jersey `54FC4306`,
  trousers `0E825D83` and boots `BC4489B3` each take off 233 categories, tops, trousers and shoes included. So the look
  build refused the chest guard `078920DD` beside the lead's trousers (answer 0, all 28 times in one visit, no other tile),
  the store put no look on, and the mod's dressing in place took all other clothes off: Jason stood there naked
  (2026-12-27, 1.3.5-dev.4364). NPC garments with such a category go by the one in their kit's record (armour
  `F8BB65BE`: takes off armour and coats only).
- Underwear has no rules of its own (2026-12-31, read from the kit files, the full set): bras are `A997270C`, `E9D037BD`
  and `4AAC0254` (sports), briefs `768BC00A`. Trousers `1D4C528A`, shorts `917311A8` and dresses leave the briefs on;
  leggings and compression shorts (`2F063534 0E08B774 E8EED549 6D8881F0 AFBC0048`), swimsuits and jumpsuits take them
  off. Dresses `E067789F` and `71D534F0` take bras off, `C8BDBE8D` leaves them on. Stockings (`9356AF00`, `7B420F92`) take
  off only each other. `generated/garment_cover.hpp` lists what covers less than its kind says.
- Pasties (`B4489362`) take off only pasties, bib overalls (`D6BF1AD0`) bra and briefs but no T-shirt. No game garment has
  either category; `garment_category_worn` answers with a bra's and with trousers'.
- The store takes the worn piece of the tile's rack out of a look, whatever the tile's garment covers, and leaves worn
  overalls in under a jumpsuit, which was then never drawn. `complete_store_look` puts that right just before the look
  goes on (`shop/store_look_cover.hpp`); underwear it adds to a bought look is marked worn in the inventory.
- The net dress `F05984F3` (`dressmini_fr1_011`) lies up to 10 mm inside the strapless bra `28D00594` in the game's own
  models, in the rest pose as on the club dancer; fitting moves no vertex on `fr1`.
