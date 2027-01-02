# Dressing peds and outfits

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

## Dressing a ped from an outfit collection

The route VISE documents for `VISE::_LOAD_OUTFIT_COLLECTION` works from a native plugin too:

1. `MISC::_REQUEST_OUTFIT_COLLECTION()` → collection handle
2. `MISC::_COPY_PED_OUTFIT_TO_COLLECTION(ped, coll)` (ped is a 16-byte handle, two cells). Both copy natives end in
   `0x1AD8E10(ped, coll, mode)`, which empties the collection first: mode 2 (`_COPY_PED_OUTFIT_TO_COLLECTION`) copies
   everything, mode 0 (`_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION`) only appearance items (hair, tattoos ...),
   mode 1 (`_COPY_PED_BASE_OUTFIT_TO_COLLECTION`) only the rest. A look applied from an appearance-only copy leaves
   the ped naked.
3. `MISC::_INSERT_OUTFIT_COLLECTION_ITEM(coll, 0x44E21C90 << 32 | kit)` / `MISC::_REMOVE_OUTFIT_COLLECTION_ITEM`
4. `VISE::_LOAD_OUTFIT_COLLECTION(coll)` (VISE 0.4.0); underneath it is the game's collection load
   `0x27993D0(u32 coll, u8 owner = 6, delegate* on_loaded, delegate* on_failed)` with two zeroed 32-byte delegates,
   which the mod still calls itself on an older VISE
5. `MISC::_GET_APPEARANCE_OF_OUTFIT_COLLECTION(coll)` → 12-byte request (two cells), poll
   `MISC::_HAS_OUTFIT_REQUEST_LOADED(request)`
6. `INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED(ped, request, false)`, then `MISC::_RELEASE_OUTFIT_COLLECTION`

Our first own dressing attempt (`REQUEST` / `COPY` / `INSERT` / `_ADD_INVENTORY_ITEM_TO_PED` straight after a
purchase) crashed the game; skipping the load step is the likely reason.

### Scene looks (2026-12-16, not proven in game)

The shared script builds a look for a ped in `func_75F1E8` (shared.cs ~1340870): from the ped's base outfit
(`_COPY_PED_BASE_OUTFIT_TO_COLLECTION`, which leaves out appearance items such as hair), from one of the character's
stored outfits (`_GET_HANDLE_OF_PERSCHAR_OUTFIT` + `_GET_ELEMENTS_OF_OUTFIT`), or from the ped's appearance only;
then removes items by tag and puts it on with `MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` or
`..._AND_OVERRIDES_...` (`func_75FA62`). Argument cells of those handlers: `_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED`
(u32 collection, cell, ped in cells 2-3, u32 flags), `..._AND_OVERRIDES_...` (collection, cell, ped 2-3, two override
collections, flags), `PED::_SET_PRESET_OUTFIT_FOR_PED` and `PED::_REMOVE_PED_RESTRICTED_OUTFIT_ITEMS` (ped in cells
0-1). A player report (1.1.x): bought styles were gone for a while after sleeping. The sleep's own script is not in
shared.cs, so which route it takes is unknown; the "left the look" line in `logs\styles.log` names it.

The lead who is not played is dressed from their stored outfit too (`_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT` fills
it). What it holds is booked into the inventory again: an old hair colour in it takes the only place there, and the
bought or kept one drops to count 0 (2026-12-22, a random look kept 3.4 s before a switch). So a look must be stored
before the switch, not after it.

## Loading an NPC's outfit without the NPC

Kits that only NPCs wear (the gang face tattoos) are in the kit store only while an outfit holding them is loaded.
1947 of the 5054 styles have no outfit in the mod's table: the game keeps most of them, but some come and go (tattoo
`02CFD548` was out for minutes, 2026-12-23) and the mod cannot ask for them. A dressing waits for a worn kit out of the
store; for a character picked in Play as it goes on without the tattoos and the like, which follow once their kit is back.

`MISC::_REQUEST_OUTFIT_FROM_MODEL(model, outfit, 0, type)` does that for scripts, but wraps the request in a script
object. Its engine side can be called directly (`src/styles/npc_outfits.cpp`):

1. model info `0x00FB4C70(u64 model)` → info; outfit count at `+4`, 32-byte outfit entries at `+8`, outfit hash first
2. outfit id `0x027946F0(out, model, outfit hash)` → 12-byte request. It only names the outfit.
3. request load `0x007A0E80(out, request, owner 6, 16 zero bytes, on loaded, on failed)` → the request when taken.
   Every outfit load ends here, the collection load above too. All-zero 32-byte delegates mean no callback.

Five seconds later `MISC::_HAS_OUTFIT_REQUEST_LOADED` is true and the model's kits are in the kit store. Building
the id without step 3 loads nothing, and `MISC::_REQUEST_OUTFIT_PRELOAD` with a model name or kit hash hands out a
request that never loads.

A loaded save empties the kit store although the requests made before it still count as held: the outfit has to be given
back and asked for anew once one of its kits is missing (rack garments and the characters a lead plays as, 2026-12-22).
Until then such a kit is there only while another outfit happens to bring it.

## The ped pool (2026-12-15, dev.167)

- The entity pool table at 0xABBE7C0 holds 32 pools; an entity id names its pool by `(id >> 17) & 0x1F` and its
  index by `id & 0x1FFFF`. Pool: +0 items, +8 item size (u32), +0xC and +0x10 two size fields (the pool statistics
  at 0x88AE4A read both), +0x28 one u32 per index (bits 17..26 the generation, `(word & [+0x30]) == [+0x30]` in
  use). The player's own id gives the ped pool. `peds_in_pool_of` (`src/game/game_calls.cpp`) walks it up to the
  larger size field, after `readable()` of the words and the items.
- The game also keeps per-type lists of used indices (u32 count + u16 array, e.g. 0x77D8E5C / 0x77D8E60 for pool 1,
  loop at 0x33AE66); not used yet.

## Per-character copies (2026-12-16, 1.1.3-dev.205 to dev.362)

One model streams one file for everyone, so a style converted for the other body was either right on Jason or on
Lucia. A copy is a model of its own: the converted file renamed with the same length (`_mr1_` -> `_fx1_` for the
female copy, `_fr1_` -> `_mx1_` for the male one), its `<name>.#dr` string and the u32 `joaat(name)` key in the
file patched (4-aligned; `hairbuzzcut_fx1` key at 0x6C0). Strand files stay as they are and are registered under the
copy's hash. What the game asks of a copy, each answered by a hook in `src/fit/copies_hooks.cpp`:

- Asset registry, lookup 0x257FE90 (groups, table, hash), table at `[0x9DC62C8]`: value `{drawable, lo, hi, word}`.
  Its 16 bytes only change the order of the arguments and jump to the search 0x257FEA0 (hash, groups, table), which
  nothing else calls. The hook sits on the search, because Modmee compares the first 14 bytes of the lookup.
  The copy gets the original's value with the copy's own names (dev.205, dev.222).
- Model data 0x694620 (hash, flags): object 0x40 bytes, +0x10 the list of a hair model's strand parts (u32 header,
  count `(hdr >> 3) + (hdr & 7)`, then qword hashes; 0x110 bytes copied). The copy's list names the copied strands.
- Strand LODs 0x2BD1980 (out `{pointer, count}`, strand hash): three LOD hashes (dev.231). A LOD without a copy of its
  own is answered with the copy of the whole part.
- Files: `RegisterStreamingFile` 0x258E220 for the model (raw entry via the RawStreamer 0x7BC7FC0 vtable +0x2A8);
  strands are refused there and go into store 88 with AddSlot (GetModule 0x55AEC90, vt+0xE0), SetObjectHandle
  0x5561790 and SetResourceFlag 0x55AEC40. A store is a pool of a fixed size: size +0x44, used +0x48, first free
  place +0x58 (-2: none). AddSlot on a full one stops the game (int3 at +0x6397B6, crash of 2026-12-23 after an hour
  of random looks). Store 88 holds 45000, the game itself uses some 40000, the mod lists 11500 copies and gives no
  place back; `store_has_room` asks first.
- Everything handed to the game for a copy lives in never-freed VirtualAlloc memory: after a hot reload the DLL's
  globals are gone while the copy stays loaded (dev.307: bald).
- A look's body: the look object of the build 0x2795BD0 holds at +0xB0 female `3639210EAB791B13` or male
  `AE1C116888BE974A`. Each kit object of the look is filled by 0x3E4AB30 (store, kit, part, kit object; only caller
  0x2792EEE). Swapping the kit there is not enough: the look's kit list (+0x190, u32 count +0x18C, 24-byte entries:
  +0 kit, +8 part) and its items (u32 count +0x350, block pointers from +0x358, 16 entries of 8 bytes: u8 kind 4,
  u32 item at +4) must name the same kit (dev.303, dev.308).
- An own kit is the game kit's hash XOR `9E3779B9` (female) / `7F4A7C15` (male), its record the game's with the
  copies in its parts and, where the base kit draws one, the own base kit at +4 (a variant drawn with the game's base
  kit showed the base's parts, dev.233). The kit store's lookup 0x65FB0 answers it when the game's lookup misses.
  Such a name can be a real kit's hash: the NPC glasses `07545FCB` are the game's `5C85B65E` with the bits of body 5. Asked
  for before their models were in, they were read as its own kit, stored in the worn outfit as `5C85B65E`, and the watch
  bought next took them off (2026-12-29). A hash in the mod's tables is never an own name (`fit/own_kit_names.hpp`); an own
  name that would be one gets further bits flipped.
  Two pairs of game kit and body can also come to one name: `9AE7D2B2` was the bikini top `84B51295` on body 16 and the dog's
  head mask `3A91CFD7` on body 8. The lookup takes the lowest body, so the figure in the tattoo studio wore the mask
  (2026-12-30 13:15:11). The 114 names of this kind are in `generated/shared_kit_names.hpp`; each pair gets one of its own.
  Never put an own kit into the store's slots: the store rebuilds its record array when NPC outfits come and go, and
  a slot's record index then points into nothing (dev.341 crash at 0x3E47955).
- A piece of the face made for the lead's own body (beard, moustache, brow, lash, grill; piercings only for a foreign head) is
  fitted to the lead's head too. Until esconvert 1322 it had only a "replace" line, which nothing draws since 1.1.3:
  male beards kept the base head's shape on Jason and on everyone he plays. Its copy (`_fs1_` / `_ms1_`, lines "copyo"
  and "copyot") has rigs of its own (`own_face_rig`), because rig 1 and 2 are drawn on every NPC of that body as well:
  only a look that shows the head it was fitted to gets it (`look_shows_the_fitted_head`: the lead's own head kit, or
  the head of the face set in use). An older list gets the copies with the first short run that a wanted piece starts.
- Which head a face piece was modelled on (measured 2026-12-28, median distance of the strand roots to the skin):
  general beards, brows, lashes and hair lie on the shared base head (0.08 to 0.26 mm). Of 27 beards named after a
  character 23 lie on that character's own head (Cal's stubble 0.05 mm against 5.0 from the base head) and 4 on the
  base head (Billy, Doug, Kordell, Tower Able). 9 of the 10 general moustaches and chin goatees are made for Jason's
  head (0.6 to 0.76 mm against 1.7 to 2.9; `mustachechevron_mr1_002` on the base head): fitted from the base head they
  sank 2 mm under his skin. So are 14 other general beards (`beardstubble_mr1_003` to `_007`, `beardgoatee_mr1_019`
  ...), and 5 women's brows lie on Lucia's head (`browsround_fr1_000` to `_002`, `browsflat_fr1_007`, `_008`). The hair of named characters lies about as near to both. Since esconvert 1341 the converter
  measures it for every beard, brow and lash (`made_on.rs`: base head, the lead's, the named character's) and fits the
  piece from the head it lies on.
- 19,936 of the game's 39,938 strand files (type 88) have no physical part and no points; what they hold is unknown. A
  style can list one beside its real parts (`BB713DECE1422553` in Isabella's headband hair, kit `0226B5BE`). It gets no
  copy; the converter's list names it (`nostrands <hash>`), so that the style counts as fitted without it.
- The original model's slots keep the game's file from the start of the game; marking them later came too late once
  a look held the slot (dev.341).
- Worn-kit reads map an own kit back to the game kit (`copies_game_kit_of`), or the mod's own-hair rule dressed the
  player again every 0.6 s (dev.261).
- Since 1.2.2-dev.1911 the copies are the only way a style reaches the other body: no slot of the game's models gets
  another file, no NPC is parked or redressed for a slot, the kit store's records are never given other models. A
  face piece made for the other body that has no copy (the leads' own `player_story000` brows and lashes, a few
  `fr1` lashes) is drawn in the own kit by a stand-in (`src/fit/stand_ins.cpp`): the rig pair, else the body's own
  brows or lashes. Only looks of that body see it, so women around Jason keep their own pieces.
- Strand LODs are asked of the game only inside its own call to 0x2BD1980 for a copy's strand (the mod's
  tick never calls into the game's streaming); until all three LODs have a ready copy, the answer lives
  in one small buffer per strand and the waiting LODs are registered by the next tick.

## Special styles: hairstyles of the mod's own (2026-12-17, 1.2.2-dev.1131)

Taken out again in 1.2.2-dev.1621 (the logo as hair and the shaved logo did not look right). What the tests
showed stays below; the code (special.rs, shaved.rs, fit/special_styles, the Special tab entry) is in the history
before that build.

- A hair model's strand parts can be replaced by files with other points: a male topknot's bun and bun2 laid along
  ropes in letter shapes rendered as braided ropes on Lucia (game test 12-17 13:40, written over the converted files).
- Physics is per strand part file: the rope from the hanging part (bun2) fell, the one from the bun stood. Both letters
  are made from the bun now (tools/esconvert/src/special.rs).
- Strand file (type 88) words, offsets from the virtual block: 6 roots (12 B), 12 per-strand f16 length, 13 two f16 per
  point (first unknown; second how firmly the point keeps its place: bun 9.9 at the root down to 0.07 from the
  middle, bun2 20 down to 0.02 from point 6), 14 per point f16 (the strand's length, then each segment's rest length; already up to 25 %
  off the real segment in game files), 15 per segment 4 B (rest direction, below), 16 triangles over the roots, 17/18 points
  (4 x f16), 23 points per strand; body 0x30/0x40 roots box, 0x50/0x60 points box.
- Every point gets the root's firmness (word 13). special\recipe.txt holds the recipe, a set with an older one is made again by one short run.
- Word 15 per segment: the direction the strand keeps at rest (3 B, b/127.5-1, then a 0/1 byte): drawn from the root
  these directions give a smooth shape the game pulls the strand back into (the bun's rise from the crown and curl).
  Left as the bun's, the letters became two horns (dev.1231/1281) and loose curls (dev.1361, strands rooted along the
  letter). Since dev.1362 written from the letter's own segments.
- Placement: the male bun sits at the back of the crown, under the head's top, so letters laid there were hidden
  behind the head seen from the front (dev.1231-1362: "horns"). The letters now stand in the middle over the head
  (7.5 cm forward of the bun, 7 cm over its roots), SCALE 4 (huge, out of proportion, clearly readable).
- Length: the game draws a strand only about as long as it was; lengthened strands (dev.1281, dev.1391) showed only
  their first part. dev.1431: strands keep their length (words 12/14 untouched) and their roots move along the
  letter (in the air), each stroke getting strands by its length, starts spread evenly; word 15 from the letter.
- dev.1431 in game: loose loops from the crown. The game binds each strand's root to the scalp (word 6, 12 B a
  strand, looks like six u16: scalp mesh references, not a position), so roots in the air go back to the bun; the
  bun's 25 strands are 8 to 22 cm, game strands at most about 35 cm. Strands cannot hold a letter bigger than that.
- dev.1511: the letters are a solid model. Source: `cs_kent_legacyhaircs_mr1_000_regular_ws00_full`, an NPC's old
  style hair of plain triangles (916 vertices, 514 triangles: a cap and 189 single triangles). The single triangles
  become the letters' front and back faces (50 cm high, 9 cm strokes, 6 cm deep), taking the look of quads at the
  top of the cap; the cap folds into one point inside the head, so the topknot's strands (the kit's own parts, kept
  from the game) show under the letters. Index data: meshlets (layout in special.rs); their cone bytes are set so they
  are never culled; drawable box/sphere and the geometry boxes grow to the letters.
- The game keeps what it read of a loose file it opened once (size, layout): the special model rewritten with
  another size by the short run while the game ran stopped it at the barber (dev.1511, int3 in the loader's pointer
  check at +0x4DA6315, pointer 0x50000D70 past the old file). Each recipe now writes into special\r<rig>\<recipe>\.
- A special style is a model of its own (`_mr1_` -> `_es2_` Jason, `_es1_` Lucia) registered like a copy (until dev.1431 with
  strand parts under their own hashes, every LOD of the game part pointing at them); no +lo/+hi (they would draw the game
  style). Its kit E57D7000+n is answered with the game kit's record drawing Jason's special model; Lucia's looks swap
  it for hers through the copies' own kits (model_of_original[1] keyed by Jason's special model).
- dev.1591 (RECIPE 9, tools/esconvert/src/shaved.rs): "ExtendedShops Shaved Logo" (kit E57D7002, game kit 02469F79,
  crew cut `haircrew_mr1_000_wavy_l03_non_sl_n`). Strands whose root lies in a letter stroke on a side of the head
  (|x - middle| > 4.5 cm; letters 5 cm high, strokes 1.3 cm, foot 11.5 cm under the highest root) are folded into the
  head: short, pointing inside, length tables (words 12, 14) and rest directions (word 15) to match. Every part gets a
  specialt line. Seen from the +x side the viewer's right is +y (the back of the head; the bun sits at +y). Untested in
  game: whether the game's sparse guide strands (a bob has 273) draw the letters sharply enough.

## Other player models and body controls (2026-12-17, 1.2.2-dev.561)

- A swap mod's look on Jason or Lucia (Protagonist Swap default mode) keeps the lead's model, `IS_PED_MALE` and
  played character; only the worn kits change (about 30 to 40). Its "Body: theirs" changes the model only after a
  save and load (e.g. `E4A0783A`), and the played character stays the lead's (`D058819F` for Lucia).
- After such a swap the lead's worn garments go onto the new look, but a top alone does not replace a dress of it
  (`kept_off_by_whole_pieces`): Kat stood there in a top and underwear (2026-12-28).
- Fitted as needed, a set for such a face takes the pieces made for the lead's own body too (`convert_is_own_face_piece`):
  they never had a copy, so nothing asked for one and a lip piercing lay under Vicki's skin (2026-12-28).
- The head kits (category `378AD10C`) of Lucia (`144E6EE3`, the head the game puts on her) and a story woman
  (`E76EE9CC`; taken for Lucia's until 1.2.2-dev.1121) carry the same model
  `CABDB7BFF241A3EC` = `head_fr1_base_000_m_full`; Jason's (`1FFA54DC`) carries `512D17003DF0721D`. The model part is
  the shared base head only; the character's own shape is a second head model that the kit names (below).
- Body controls: shape values keyed by hash, about 150 to 190 a ped, read by `ped_body_controls`
  (`src/game/game_calls.cpp`, path through the entity object described there). The value setter is at `0x4F95310`
  (body, control hash, float).

### The skeleton a face is shaped on (2026-12-17, 1.2.2-dev.631 to dev.671, CNF)

- The ped's virtual function at vtable + 0xA8 gives the skeleton object (the player's ped, also found at
  game + 0xAB56E38). `[+0]` is the pose list, `[+8]` points back into the ped (not the skeleton data).
- `[+0x14]` is the number of skeleton pieces, their skeleton data at `+0x18 + 8 * i`: the body first (560 bones on
  Jason), then pieces of hair and clothes (5 to 69 bones each; one data can be listed twice). Each piece is laid out
  as the skeleton in the files: bones at `[+0x28]`, 0x50 bytes each, name hash (joaat of the lower-case name) at
  bone + 0x1C, the count as u16 at +0x6C. `+0x1D0` is the body's bone count, `+0x1D4` and `+0x1D8` the pose count.
- The pose list holds `2n + 1` entries of 0x30 bytes (rotation x y z w, position x y z, w, size x y z, w): first the
  n local poses (the pieces one after another), then one entry that stays the identity, then the n poses in the
  ped's space, in the same order.
- A face from a look mod (Modmee, same model, other head kit with the same base head mesh `512D17003DF0721D`)
  changes about 160 bone sizes and 330 bone positions; the values still move for about a second after the switch.
  Back on the lead's own face they are exactly as before. The bones are not the whole shape: about 78 % of the base
  head's weight hangs on `SKEL_Head`, over 80 saved faces its front moves 0 to 3 mm, all over alike.
- The shape itself (2026-12-28): the head kit's property `4BFD27DD` is the joaat of the character's own head model
  (`FCB53480` its `_lod`, `EFE31ADC` `_lod2`, `2138FD87` `_lod3`). Jason's `1FFA54DC` names
  `player_story000_01_head_mr1_cau_000_m`, Lucia's `144E6EE3` `player_story000_00_head_fr1_lat_000_m`, the models the
  leads' styles were always fitted to; Cal's `cs_cal_head_mr1_cau_000_m_full`. 592 of 610 head kits have it, most
  not in their own record but in that of the kit they are made from (`144E6EE3` from `202CC73F`). Cal's
  model lies 18 mm (beard) and 23 mm (hair) from Jason's at the 95 % distance. All fr1/mr1 heads share one vertex
  layout but not its order: pair them by the texture coordinates.
- 324 of the 1483 fr1/mr1 heads have the base head's front; only 5 of them are used by the characters whose files we
  can name. `packs/base/facial_identity` (234 entries) is named by none of them.
- Measured offline (2026-12-28, all parts against the character's own model, median of the 90 % distance): beards on
  Cal 7.1 -> 0.6 mm, on Vicki 9.6 -> 0.7; hair 7.1 -> 1.2 and 5.4 -> 0.8; brows 4.7 -> 0.8 and 3.7 -> 0.6.
- The heads of the bodies `fb1`, `mb1`, `fo1` and `mo1` stand in the same place and pair with the others; `mo1` has 8988
  vertices instead of 8983. Eleven heads have a layout of their own (`cs_ghost_*`, an alien, a demon, six of the crowd):
  they are fitted by the bones as before.
- The mod uses this since 1.2.2-dev.981 (`src/fit/face_sets.cpp`): a head kit other than the lead's own (Jason
  `1FFA54DC`, Lucia `144E6EE3`) gets a set of the lead's styles fitted to its face (esconvert `--rig --face --face-own --face-head`). Since
  esconvert 1319 the target is the character's own head model, the bones only where the kit names none.
- Protagonist Swap keeps clothes for each character it offers and changes them with the character. What the lead wore
  before the change stays off where the new character wears clothes of its own (`kept_off_by_swapped_look`).
- Playing as a character, the look keeps the lead's own head kit and draws the character's (aliases, below), so the
  worn head kit names the lead's own face. Until dev.3912 the face sets took that for the own face: styles stayed
  fitted to Jason's face on Cal, and `faces\own_<rig>.txt` was written with Cal's face shape. Since then the face check
  takes the character's head kit once its look and body controls are on (`play_as_face`), and an own face file
  without the line `# own face` is put back from `src/generated/own_faces.hpp`.
- A face set's copies have the same name, and so the same hash, as the normal set's copy of a model. The game keeps
  one file per hash for the session, so a style drawn once with the normal copy kept that shape after its face copy
  came (barber as Cal, 12-19: "Being fitted to Cal's face" for good). Strand part copy lines of a face set get a hash
  of their own (`own_copy_hash`, the copy hash mixed with the head kit; the mod registers strand files under the hash
  it gives). A model file is registered by its file name: a model copy under another hash was refused by the game
  (FIT-W03 "the game did not take the file", dev.4014), so model copies keep the converter's hash. A face set's copy
  takes the original's place in the copy list; while such a face is worn and its set is not done, styles not fitted
  to the body go straight to the face's run.
- After an on-demand fit the shop shows the new shape when the tile is previewed again. The mod's own tile hop for
  that (right, then left) moved the player's focus; since 12-19 the notice asks to look at the tile again instead.

## Playing as another character (2026-12-18 and 19, 1.2.2-dev.1941 to dev.2311)

- The lead keeps its model, character, inventory and save; only kits change. A character's face is its eyes kit
  (category `EA24B45E`), head kits (its own of category `378AD10C`, like the leads', and beside it often a
  general one of `F87BA513` that many people share, `ADB206B7` on Shanese, Raina and Vicki: `head_among` takes the own
  one, the general one names no head model), brows and lashes; its body is the
  hands kit (`3817131D`, torso and arms) and the feet kit (`44925BFD`, legs). With the body kits of a big character
  the lead's skeleton grows from 617 to 934 bones: the body shape comes with the kits, the body controls refine it.
- Big bodies: the skeleton fragment in `metapeds.zmt` (+0x10 of a model's 384-byte record, the name hash of
  `ambient_femalebb` / `ambient_malebb`); their torso models are `hand_fb1_000_nude_cull` /
  `hand_mb1_000_nude_cull`. A garment made for the lead's body does not follow such a body: esconvert
  `--reskin-list` writes copies (`fit/copies_body.cpp`), drawn only in looks that hold the character's torso kit.
  A part model without a copy is drawn as the game has it.
- Characters of the lead's own body type (`hand_fr1_000_nude_cull` / `hand_mr1_000_nude_cull`) have the lead's mesh and
  differ by their body controls. The game's denim jacket (`A1EB6D94`) hangs wholly on garment bones around the trunk
  and kept Lucia's shape on Bailey Moore (2026-12-26). esconvert 1305 makes copies for them too (`fr1`, `mr1`): the
  garment stays in place and only takes the body's skin. By the nearest point of the body alone that skin jumps where
  cloth spans a fold: under Bailey's breasts jackets broke into a ledge and their pockets stood off (game, 2026-12-26).
  esconvert 1306 (body fit 5) gives cloth that hangs free the skin of the body around it.
- Cloth of fitted garments (2027-01-02, esconvert 1352, body fit 36): loose cloth hangs on garment bones (`GM_*`) that
  only its cloth parts move (format: [Cloth parts](#cloth-parts-2027-01-02)). Until then every copy took the body's skin as
  a whole and lost those parts, so a fitted jacket was rigid. Copies now keep the weight on the bones the cloth moves
  wherever it is simulated (`reskin/hang.rs`); the rest of each vertex takes the body's skin. Such a copy lies in the
  folder `cloth` and keeps its cloth parts (`copy_keeps_cloth`; the game knows a file by its name and took none that ended
  in `.cloth.zdd`).
  - The simulation pulls its particles to places on the ped's skeleton, as the lead's body moves. A character's body moves
    on other bones: on recorded bones of Lucia as Bailey Moore simulation and body parted by up to 22 mm, and up to 30 of
    1390 points of the torso came out of a denim jacket. So each copy has copies of its cloth parts too
    (`<copy>_cloth<n>.strands`, named in its list instead of the game's), pulled to the bones the fitted garment takes from
    the body (`reskin/cloth_parts.rs`): 0 to 3 points come out.
  - On a body of another mesh the particles also move as the nearest vertices of the garment do, and the springs grow with
    the way between their ends.
  - The garment goes over from the cloth's bones to the body's skin among the pinned particles, 6 to 14 cm from the next
    simulated one (`GOES_OVER`): there the two lie together. Where it went over among the simulated ones it broke into a
    hard step as soon as the cloth moved against the body: flared jeans under the knee in a jump (kept only where the cloth
    lies 10 to 22 mm off the body, dev.4499 and 4500; from half simulated on, dev.4503, 1 of 7 jumps). Dev.4505: none in 12
    jumps of Bailey Moore, as in 12 of Lucia herself.
  - The XXL bodies keep rigid clothes (`cloth_hangs_on`): a blazer had a hard edge under the breast of `fo1`, also with the
    place of the change moved (dev.4505). A guess: the cloth falls in there, held off by the capsules of the lead's slim
    body only. Naming the shapes that keep hair off such a body in the garment's list did not help (dev.4504). `fb1`
    (Raina) has no such edge; `mb1` was not seen in the game.
- XXL bodies (`hand_fo1_000_nude_cull` `018F2EBA7C1F31C3`, `hand_mo1_000_nude_cull` `A8559B5958DBF836`; skeletons
  `ambient_femalexxl` / `ambient_malexxl`; 13 women and 14 men, none in the Play as list without the search): esconvert
  1317, body fit 11 (2026-12-28). `mo1` pairs with `mr1` vertex by vertex by the whole key. Of the `fo1` torso only 9 %
  do; the last UV set, the layout of the skin, is the same on both (at most 1 of 8192 apart), so a part with few equal
  keys is paired by it (`twins_of`). Trunk, hips and thighs are up to 13 cm apart, hands and feet are the same. Measured on
  21 garments (far models, rest pose): 50 to 99 % of the vertices lay inside the body, fitted mostly under 3 %; the
  man's backpack `bagstrapbackpack_mr1_000` keeps 15 %. The female base head has no `cau` in its name.
- Cloth that spans a fold of the body (2026-12-28, tried in the game): a vertex moves with the skin nearest to
  it, in a fold that is the fold itself. On `fo1` a T-shirt stood 187 mm in front of the middle at the breast, 169 in the
  fold and 203 on the belly; the game's own `tshirtscoop_fo1_000` runs 190, 191, 200. esconvert 1324 (body fit 14,
  `reskin/drape.rs`) fills every dip a garment did not have on the lead, seen strip by strip in upright cuts through the
  trunk: 188, 188, 201. Tight cloth, sleeves, the back and a garment's lower edge keep their place. On `fb1` and `mb1` it
  is 2 to 9 mm, on `mo1` next to nothing. Read from the triangles, not the vertices: the far models are too coarse.
  On `fr1` nothing is moved: there jackets lie up to 9 mm nearer under a bigger breast than with the game's own bones.
- Layers over a fold (2026-12-28, tried in the game: shirt under a blazer, jeans, tight tops; not while crouching): a
  garment took its skin on the big body. In the armpit of `fo1` arm and breast touch, so a T-shirt hung on the arm and
  the blazer over it on the breast, and the swinging arm brought the shirt out through the blazer: shirt and blazer
  differed by up to 63 % of their weights there (90 % limit), on the lead by 21. esconvert 1339 (body fit 26) gives a
  garment its skin before it is moved, on the lead's body with the weights of the big one (`lead_in_their_skin`): 22 %,
  and in five poses fewer edges are pulled long (`fo1` blazer 118 -> 59). Still open: on `fo1` the right sock shows up
  to 3 mm through the front of a slim trouser hem at rest: the shape, not the bones (the sock moves out 5.4 mm there,
  the trousers 3.9 mm).
- Collars and neck bands (2026-12-28): the neck belongs to the head model. Garments were kept outside the neck of the
  body's base head only; Raina's own head has a neck 2.3 mm thicker on average, 8.6 at most, and the band of top
  `8E90803F` lay in it with 147 of 987 points. esconvert 1337 (body fit 24, `reskin/necks.rs`) keeps them outside the
  necks of all heads that go with the body (`head_models.txt`: 12 on `fb1`, 32 `mb1`, 44 `fo1`, 49 `mo1`), by 12 mm at
  most. The rim of the head model lies under the torso's skin, at the nape of `fo1` 24 mm deep; cloth went by it as the
  nearest skin and was drawn into the back. What the torso covers is no surface any more. Her back also rises 38 to 49 mm
  over the lead's neck: there the lead's neck has its place on the skin above it (`Skin::place_of`). `fr1` and `mr1`
  copies keep their place, so a thicker neck there is not looked after.
- The index data of a model does hold its triangle count (u32 at +4). The converter guessed it: right in 566 of 567
  models, one short in `head_fr1_base_000_m_full+hi`, whose neck then had no usable surface.
- The body another mod gives a lead (2026-12-28, not tried in the game yet): `note_present_body` reads once a second
  which torso the ped draws and whether a body control stands off the lead's own value
  (`generated/lead_body_shapes.hpp`: 122 controls that stood still in 10411 readings of Lucia and 11959 of Jason; 15
  more change together on Lucia without any mod, cause unknown, and are left out). The worn head kit marks the lead's
  looks. A slider needs no copies of its own: a fitted garment hangs on the same bones with the same weights as the
  skin under it. A shape once seen counts until another head or torso is worn, because each look sets some controls
  back for a moment. A mesh the game does not have is left alone. The mod's dressing took every head of other people off
  a lead; now only one it knows as its own leftover (`is_leftover_head`).
  A person Play as was used for before counts as another mod's look too when `dress_after_look_swap` saw the head come
  while the game ran (`is_look_of_another_mod`). At a load nothing tells the two apart: such a look is then taken for a
  leftover until the other mod puts it on again.
- Skin of a character without its shape (issue 1136, 2027-01-01): the colour of torso, arms
  and legs is in the torso and leg kits, the shape of `fr1` and `mr1` people only in the body controls. So with
  `play_as_body=0` those two kits are drawn while the lead keeps its own controls and height (`draws_their_body`). On
  the big and XXL bodies the mesh itself is the shape: there the kits stay off and only the face changes.
- Fitness and weight of the leads (issue 1136, read from the game's files and the probe's readings of 2026-12-26). The
  stage is a kit without a model of category `1E047664`, in every look of a lead. Its properties: `FA177698` male or
  female, `FB2426FC` the stage, `36313CC7` one of its own per kit (probably the shape). Nine stages for Jason, ten for
  Lucia (`88B37D85` only she has, probably the bodybuilder). Seen worn: `07A6CB53` (`3D95302F` Jason, `9D40F390` Lucia),
  `16E84506` (`154286CD` Jason, `E3213548` Lucia), `AD22B2C5` (`8595C4C1` Jason). Between stages 23 body controls change
  (`game/body_stage.hpp`). A look takes those of the look before back to 0 (from `+0x3998155`) and sets those its
  stage has a value for (from `+0x1184325`); one at 0 in both is set by neither (counted 2027-01-02). A lead that plays
  as somebody wears its stage kit on, but the mod kept the character's fixed values over it. The
  crowd on the leads' mesh is heavy, fit or thin by these 23 too (195 people of a `play_as.txt`, 2027-01-01): heavy ones
  have one value from 0.2 to 1 in `083E8443`, `2267FEEB`, `33C4E1EA`, `F8CA1901` and seven more, fit ones in
  `0978BF99`, `525A6395`, `B65F7951`, `EFC858C0`, thin ones in `5A7029E5`, `9FFEC641`, `E79422CF`. So with
  `play_as_fitness=1` a character gets the lead's values as they are; with 0 (default) it keeps its own. Big and XXL
  meshes are heavy where the controls stand at 0 and have few of them: left as they are. The lead's own values come only
  from what the game's looks set (the setter's hook, by body, watched behind the loading screen too), never from the
  ped: a second after a load it has the lead's and some of the character's values at once, and that mixture was kept as
  the lead's own; at a character switch the other lead's values were (dev.4491, 2027-01-01). Not known: whether the
  other stages move more controls (a line of the model probe with another kit of the category tells). VISE's own menu (MIT,
  1.2.2) shows and sets a lead's muscle and weight ranks (0 to 100, tiers at 40, 60, 80, 90 and 100) in the story
  scripts' physique record; its text says the body follows after a save and a load. That is the quick way to another
  stage in a test. Given up on 2027-01-01: writing the
  character's weight into that record (PR 1147); it changes the lead's progress in the save.
- Body piercings sit right on Lucia's, Jason's and the big female body as they are (under 1 mm off, measured on the
  models). On the big male body they lay 2 to 4 cm inside; moved vertex by vertex they came out a third to a half too
  big. esconvert 1312 (body fit 10) moves each navel or nipple as one piece, turned with the skin (`shift_pieces`). They
  are out of the head fit: it put Jason's about 1 cm into Lucia's breast, and each lead has the same designs.
- What a garment does not take from the body (esconvert 1307, body fit 6, checked on the models, 2026-12-26). The skin
  of another limb: in the pose garments are made in, a jacket's side panel is nearer to the arm than to the ribs, and
  one row of its vertices went with the arm; now the garment's own bones tell which limb a vertex belongs to. The head:
  glasses hang on `PH_Glasses`, which sits right on each character's face; hung on the neck they cut into the cheeks.
  The foot of footwear: it has bones of its own (`4B4EF47E`, heel `FA2D9FCE`) that follow the shoe's heel, while the
  nude body stands flat; the shafts hang on the body's bones already.
- A garment worn under others can name a second model: property `46E1A048` of the kit part (list at part `+0x30`, 16-byte
  entries of name and value pointer, u16 count at `+0x38`; the value is a vtable and the model's hash). 744 parts have
  one, jackets have none. The look build (`0x2790680` through `0x3E4D790`) loads it beside the part's model, and
  `0x27B0490` takes its hidden zones from part `+0x88`. Both read the list from the first record of the chain that has
  properties. Measured 2026-12-27 with marked copies as Bailey Moore: the dress `D3A6F89B` alone showed the mark, under
  the blazer `07F3FE2B` it did not, the blazer did. So a second model without a copy leaves the garment in the lead's
  shape under a jacket (also polo `050333E1`, top `7A6DEAB8`). It is fitted and replaced like the part's own model
  (`fit/kit_part_models.hpp`). Not traced: the instruction that picks it for drawing.
- A wrong second model (2026-12-27, dev.4377): the hospital gown `dresshospital_mr1_000_loose_mid` (record `640582EB`)
  names that of `tshirtcrewneck_mr1_012` (z down to -0.15, the gown reaches -0.44): under a hoodie it ended at the hips,
  and it had taken the trousers off. Compared by model name, all other of the 397 pairs swap a top for a top.
  `0x3E4D790` (kit object, out) answers the second model to the look build (`0x27906F3`) and to the drawn zones
  (`0x27B0B57`); the mod answers the gown's own there. The function is 48 bytes long with a call at +0x0D, so the hook
  sits on its start.
- A part without a model only brings colours, the model comes from the base record (1303 kits have such parts in every
  slot of their base, for example shirt `1DEDADEC`). Counted as "replaces the base", they kept such garments from ever
  drawing their copies ("own 00000000" in the log, 2026-12-27).
- Palettes of the far models (esconvert 1309, body fit 8, measured on the models with Bailey Moore's controls,
  2026-12-27). A model names the bones its vertices may hang on; the far ones have few places: the second model of
  `swimsuithalter_fr1_004` 40, its body there 94 bones, that of blazer `07F3FE2B` 83 of 144. The lightest bones were
  left out, in each garment others, up to 20 mm off at the breasts. The model now gets a longer palette at the end of
  the virtual block and is off by nothing. The length stands at model `+0x14` (u16) and `+0x30` (u8) and at `+0x2C`
  (u32) of each geometry, the pointer at model `+0x28`; the longest in the game's files has 199 bones. The file names
  its number of 64 KB pages, so it grows only within the last one; without room the lightest bones still go
  (`bones_dropped` in the converter's line, else `bones_added`).
- Tight cloth without garment bones (esconvert 1310, body fit 9, 2026-12-27): swimsuits, corsets and rompers hang on the
  ped's shape bones alone, and the converter left them out as "follows its shape as it is". They follow it as painted
  by hand, not as the body does. NPC swimsuit `07A0507C` (`swimsuitsport_fr1_000`, found by the model's hash in
  `dev/model_probe.txt`) showed through the fitted blazer `07F3FE2B` on both breasts of Bailey Moore; computed from the
  close-up models with the controls of the game it is the same two spots: 877 mm² and 2.7 mm deep, with the swimsuit
  fitted too 435 mm² and 1.3 mm. That rest is in the game's files: untouched and in the shape they are made in, this
  swimsuit stands 1.2 mm out of this blazer there (327 mm²); `swimsuitsport_fr1_004` stays 3.8 mm inside it. The spots
  lie in the swimsuit's zone 2 (front middle), which the blazer does not hide (it hides 10 and 40).
- Sleeves of a tight shirt (2026-12-27, read from the models, kit files and game code): the second model of
  `basetopssports_mr1_006` (`..._cull_00`) holds six pairs of sleeves on top of each other, all down to the wrist, from
  whole ones (zone byte 10) over 12, 14, 16, 18 to cuffs (20), one bit lower in a hidden zone set. A garment above hides
  all but one pair: gilets leave the whole ones, long jackets the cuffs. The shirt's own model (`..._full`) has zone
  byte 0 everywhere: nothing of it can be hidden.
- Which of the two models is drawn (2026-12-27, from the code): `0x27B0490` collects the hidden zones of a built look
  (called by `0x27BB3B0` when the look is drawn, not by the look build `0x2795BD0`). For each garment it asks the base
  record again through `0x4EAB7F0` (kit, store -> record +8). A layer named in the list of a garment above gets the
  second model (`0x27BC3B3`, `0x27BDA40`), any other keeps its own. The waistcoat `8EFEC780`, the turtleneck
  `E2BD0ACC` and others have no entry for the tight shirts' layer `07429D18`, so the shirt was drawn whole: its elbows
  stood out under the waistcoat, and it came through the turtleneck it lies 1 to 7 mm inside of. Their entry for
  T-shirts (`15793985`) is there; in most records with both, the two are the same. `fit/tight_shirt_sleeves.hpp` adds
  the entry in what `0x4EAB7F0` answers. In dev.4371 it was added in the look build only: no effect in the game.
- Hem and short sleeves of a shirt below (2026-12-27, measured in the game's files). Hem: bands 4 and 5 in front, 21 and
  22 at the back. T-shirts end at z -0.12 to -0.17 and hang out under a sweater, so its entry for them leaves 5 and 22;
  a tight shirt ends at -0.06 to -0.09, inside the turtleneck (-0.12), and came through it while walking. The game's
  crewneck `EC8FB62E` has both entries and hides the whole hem of the tight shirt. Copied from the T-shirts' entry, the
  last band goes where the one above it is hidden: nothing opens, the garment reaches down to where that band begins.
  Sleeves: the body's arms are zones 164 (wrist) to 177 (shoulder) and 204 to 217 of layer `B4D9D470`. Garments with
  short sleeves hide 176 and 177 and leave 172 to 175 or more; nearly all leave the shirt's sleeves 13 (from the upper
  arm, x 0.19). The hoodie `7666081C` (`hoodiepullover_mr1_009`, kit file only) hides all six with its hood up and leaves
  the cuffs plain: over a long-sleeved shirt, which takes the arms off, it has no forearms. Short T-shirts have
  no sleeve of band 13, so they do not change.
- Garments without an entry for tight shirts and T-shirts (2026-12-27): mostly uniform shirts (`DF1535AD`,
  `shirtduty_mr1_000`), T-shirts and tank tops. Got whole sleeves and the whole hem at first: a tight shirt hung out over
  the trousers under the tucked-in ones. Now the skin they cover (layer `B4D9D470`) decides. Hem: covered with all hip
  zones (40 to 43, 46, 64 to 66, 74 to 76, 108 to 110). Sleeves, as the records with entries have them: shoulders 185
  and 186 bare (sleeveless) 9; arm bare up to 172 or higher 13 (79 of about 90 short-sleeved ones), to 169 15, to 167
  17, only 166 19, covered none.
  Trunk (dev.4377: the hem was gone, the belly came through the front of buttoned shirts): a part goes where all the skin
  it lies on is covered. Nearest zones measured between `basetopssports_mr1_006_..._cull_00` and the nude trunk
  (`hand_mr1_000_nude_cull`): chest 1, belly 2, ribs 6, waist 7. Of the game's 283 records with both lists at most 5 a part
  are covered there and leave the shirt in. A shirt open over the belly (`67E18CA0`) keeps 1 and 2: the tight shirt has to
  show in the opening, and what comes through beside it cannot be told apart by zones.
  T-shirts the same (2026-12-27, dev.4379: `7E208713` came through all six uniform shirts, which have no entry for
  their layer either, so it was drawn in its own model, whole). The second model of a T-shirt has the tight shirt's zones,
  and the game's 124 shirt records with an entry for T-shirts follow the rule already: chest, belly and waist are hidden
  in all of them where the skin below is covered, the ribs in 91 of 93.
- Collars (2026-12-27, measured in the game's files): the collar of `sweatshirtturtleneck_mr1_000` hangs whole on bones
  of its own at the lower neck (`GM_U01_C_Neck1_*`), the skin at that height (z 0.58 to 0.62) up to 79 % on `BM_Head`.
  The skin turns with the head, the collar does not, and Jason has 1.5 to 2.2 mm of room there (the head base 3.6 to 7):
  his neck came through at the side. On a character played with his body type the garment is drawn from its body copy
  (`copies\body`, rigs 5 and 6), whose collar takes the skin of the body, and there the neck stays covered. So the lead
  as themselves gets that copy too (`rig_that_draws`). Which garments: those that hide the lowest neck ring of the head
  (layer `C31870ED`, zones 124 and 129; `fit/collar_zones.hpp`): turtleneck and zip neck, the crop top
  `tshirtcrop_fr1_002` and the scuba suit.
- Trousers and boots (2026-12-27, read from the game's files): `kit_settings.zmt` holds the 64 layers from inner to
  outer; tight trousers `A9E764EB` (24), boots `BF1F8F5F` (25), wide trousers `64B4D967` (26). A trouser model is on the
  wide layer when its calf is wider than a boot, also one named slim (`pantsjeans_fr1_009`). The bits of a hidden zone
  set are one lower than the zone byte of the vertices (slot 26). Boots: vertices 1 foot, 10 calf, 9, 8 knee, 7, 6 thigh;
  trousers: 32 ankle, 31, 30, 29 to above the knee, 9 thigh up to the hip. The base records `C2335420`, `9DD6AC53`,
  `2722DCC4`, `03D5648A` and the boiler suits `38D1BD54`, `5EDEC370` hide the shaft at the knee but not above it, all
  other wide trousers hide all of it. The only thigh-high boots record `40A95AA4` (`bootslong`) hides nothing of tight
  trousers, knee-high ones hide their legs. `fit/boot_layers.hpp` completes both in the game's own lists.
- Thigh-high boots over tight trousers (2026-12-27): hiding zones 29 to 32 of the trousers helps below the knee only;
  above it their zone 9 reaches the hip and cannot be hidden, and the game's own data does nothing there. In the game
  the leggings `5131828A` came through in patches, the jeans `2FE9ADF3` over most of the back. Two causes: leggings
  stand 1 to 6 mm out of the shaft, and jeans hang above the knee on trouser bones of their own (`23FB1B57`,
  `106A656F`, `EAE1A925`, `84120770`) while the shaft hangs on body bones (`36E4DFBE`, `EC8FCB15`, `C8C48A54`), so they
  move apart in every pose, whatever they do at rest. So esconvert (1311 on, `reskin/shaft.rs`) makes copies of the
  boots whose shaft is wider than the trousers by 3.5 mm and takes their bones above the knee. One for each of three
  groups of trousers (`reskin/tight_trousers.txt`: skin, slim, loose; bodies `ov1` to `ov3`, rigs 7 to 9), the look
  being built decides which one is drawn (`copy_rig_in_look`). Measured at rest: nothing of the skin and slim groups is
  left outside in the close models (3 to 68 % before), below 1 % of the loose group (at most 25 mm wider). Not for the
  big bodies, and a character of the lead's own body type gets the shaft of the lead. After a change of the list run
  `tools/gen_tight_trousers.py`.
- The track pants `F8F66460` and thigh-high or knee-high boots take each other off; that is the game's own doing.
- Height: the ped object holds its height factor minus one at `+0x5C` and `+0x6C`. The game does not write them
  every frame, but sets them anew a few seconds after a teleport and at a car door, from the block at ped `+0x38`,
  `+0x6C` and `+0x7C`, which it never writes. Writing all four once holds (four teleports, 150 s, rounds 12 to 14).
  The model data's factor (ped `+0x20` -> `+0x1CC`) is not what a ped's height comes from. At twice the height the
  lead sinks into the ground to the knees: only factors of real characters are used.
- Stance: the ped's origin stands 1 m times the lead's own factor above the ground (1.027 m for Jason, 0.942 m for
  Lucia) whatever the four fields hold, so a smaller character floated on tiptoe and a taller one bent its knees.
  When a ped gets its physics (`0xDD18C0`), the game copies the model's capsule record and scales the copy by ped
  `+0x5C` plus one (`0xDD2000`, copy and scale `0xECA820`), and does not ask the factor again. The way: ped `+0x9C` id ->
  `0x4E63D10(id)` physics component -> `+0x928` record (`+0x236` bit 3: it is the ped's own copy) -> `+0x28` height.
  The mod writes that one float (`game/ped_ground_height.hpp`). Measured with GET_ENTITY_HEIGHT_ABOVE_GROUND: Bailey
  Moore (1.000) as Lucia 0.937 m before, 0.995 m after, also in a shop, after a car and after a random look (2026-12-27).
  The record's other sizes stay the lead's.
  1.3.4-dev.4363, two game starts: written at once and still there at each later write, also for the lead standing by.
- Until 1.3.3 copies of the factor were looked for by their value, up to three pointers from the ped. The record was
  only met where it happened to lie beside a block the walk read (for Lucia in 1 of 7 game starts), and the writes hit other
  blocks: crashes at `+0x3BF4` and `+0x5237FA4`, where the lower half of a pointer was taken for a factor (2026-12-23).
  Never look for a place by its value: find the code that writes it.
- A shop's own copy of the lead stands and sits at the lead's own height too, so it keeps the lead's height factor and
  gets only the body controls. With the character's factor Lucia (0.942) as Bailey Moore (1.000) had her toes in the
  carpet and Jason as Arlo Williams (0.945) floated (2026-12-26). Freezing and raising it (1.3.3-rc12, rc13) took the poses away:
  it stood sideways, did not lift the arm, and the camera on bracelets and rings showed the floor.
- A kit record is 0x58 bytes, a part 184: `+0` variant tag (`44E21C90` "base" = worn alone, other tags are picked
  by the game from the other garments worn: a T-shirt's model for under a jacket), `+8` model, `+0x40` its layer,
  `+0x60` the zones of other layers it hides, `+0x78` items per detail level. Byte dumps in logs show layer hashes
  reversed.
- The look and the save keep the lead's own face and body kits. The game dresses the lead from the inventory after
  a load and a teleport: a character's kits put into the look itself were gone then. So the own record of each of
  the lead's kits is built from the character's kit record (`copies_set_lead_aliases`, pairs "own = theirs"). The
  pairs are kept in `data\play_as.txt` (line `pairs`, only when every kit of the character is in the kit store), so a
  copy after a hot reload can map the own hashes worn back to their kits.
- A character's kits leave the kit store with its last ped: `npc_outfit_hold_model` holds the model's first outfit
  while the character is played.
- An own kit a look or a save still names must always be answered: when nothing of the mod draws it any more
  (converted styles off, no character played any more, the character's kit out of the store) the lookup answers the
  game kit's record under the own name (`plain_own_record_locked`, log line "still named ... drawn as the game's
  kit"). Unanswered, the part was left out: after a respawn as Cal the lead was not drawn at all, also after going
  back and a restart (dev.2821, 2026-12-19). Records the mod makes from a game record copy its parts array: the
  store frees it when the kit leaves.
- The mark of a big body in a look is the lead's own torso kit. The game swaps a look's entry to the own hash once
  its kit object is made, so the mark is looked for under both hashes (`rig_of_look`); with the game hash alone every
  garment made after the torso was drawn unconverted (holes at the straps and the back).
- The same swap leaves the own hash of the body worn BEFORE in the next look: Raina after a character of the lead's
  body type named the torso under that type's bits, was built for body 1 and her clothes stayed unfitted; the other
  way round a big body's shoes stayed on the next feet (2026-12-22, 1.2.2-dev.4233). A lead's kits are looked for under
  every hash of the lead's bodies, and each own kit is asked as its game kit first.
- A kit's finished parts are kept from one look of the ped to the next as long as the look names it the same
  (2026-12-22: no kit object asked after a switch between two characters): clothes made for the body before, or while
  their copy was not registered, stay as they are. When the body drawn changes or copies come, the worn clothes with
  a body copy get their other name in the look (`copies_ask_clothes_anew`: the game's kit instead of the big body's
  own one, or the other way round), with the tag of the way they are worn. Beside another mod's face the
  nails keep the game's name: that mod counts them ([items and kits](items-and-kits.md)).
- The whole look is kept so: where a look of the same kit names is still alive, the game puts that one on and asks for no
  kit object at all. Running through the rows of Play as (a look every 0.3 s, all naming the lead's own kits) 45 of 62
  looks were not built and showed the person of two looks before (the worn head's address was that look's, 45 of 45);
  with 0.87 s or more in between every look was built (2027-01-01). So each look asked for a character names the
  head by a name of its own (`own_head_name_of_turn`); the build gives the plain own name back to the look's lists.
- After a hot reload the body copies are listed, but not registered for some seconds. A garment asked for in that
  time gets a placeholder record with its own name (it stays on, drawn as the game has it); a placeholder is never
  answered from the cache, own hashes of a big-body look are asked as their game kits, and once the copies are
  registered the look is built anew (`redress_for_registered_copies`, at most three times a minute).
- The body controls stay after one write over a teleport and a hot reload (dev.2235 to dev.2311), but not over a new
  look (35 of them are set back, measured 2026-12-22, below).
- A shop shows its previews on a ped of its own with the lead's model (a clothes shop too; the other lead standing by
  has another model and is left alone). Its looks draw the character's kits through the aliases, but its body
  controls are the model's own: the preview showed Jason's or Lucia's body (2026-12-19). The character's controls are
  written once to each new shop ped, as soon as its control table is made (`play_as_shop_ped_tick`, log line "written to
  the shop's ped"). Its height stays the lead's: its middle stays there, so a taller character's feet were 9 cm in the
  nail salon's floor (2026-12-22).
  Writes every tick while a shop showed previews (dev.4014) are gone again: the game does not set them back.
- What looked like a reset was not one: a probe (dev.4016) never saw the controls of the studio's ped set back. The flash came from
  the copy hook above: the studio copies its ped's look for every tile, the mod copies the player's look for each of
  its dressings, and every copy got the game's kits in place of the own kits. A look built from such a copy draws the
  lead's own body and head until the game swaps its entries to the own kits: Jason for a moment at every tile, and in
  the street at each of the mod's dressings (2026-12-19). A barber copies the player's appearance for every tile
  (`_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION`, 450 copies in a minute): limited to copies of the player
  (dev.4022) the body still popped at each barber tile, and the game crashed three times shortly after leaving or
  opening the barber as Cal (dev.4019, 4021, 4022; kit lookup, model data). Now no copy of a look gets the game's
  kits; only the collection handed to `_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT` (the stored outfit, the one that
  goes into the save) has them for that copy and its own kits back right after (`detour_copy_to_stored`, fit.log
  "stored as the game's kits").
- The shower makes its outfit `A714BF1A` anew each time (shower script, `func_2EB048`): the appearance of the ped, for
  women the underwear `7998A2D4`, stored with `_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT`, emptied afterwards. That
  store swaps own kits for the game's by removing them from the look first, and the game says yes to the removal of a kit
  the look never held: every fitted garment on the lead went in. Clothes now go in only when the look lists them
  (`is_stored_as_the_game`, issue 1157, 2027-01-01). Read from the code and the scripts; a shower in clothes that are not
  fitted was fine before (1.3.6-dev.4492).
- Standing as Cal the body turned to Jason's for a moment at the mod's dressings (dev.4019: twice in 7 s, both from
  the face tattoo redress of `npc_outfits.cpp`, which fired whenever the set of face tattoo kits changed with all of
  them there). Cause: the own kits in the mod's copies (above). That redress now comes only when a kit was missing;
  the body is written once at `settle_look`, never held every tick (2026-12-19: nothing works against the game
  on a timer).
- What the leads wear is kept per save (2026-12-23): the bought styles worn, taken off or given to another mod, the
  beard and moustache colour and the clothes worn (`styles/worn_look.hpp`) in VISE's save data (`ExtendedShops.styles`,
  `styles/kept_styles_per_save.cpp`; form in `styles/kept_lists.cpp`). The inventory only tells what a save owns: with
  one list for all saves, loading an older save and going back put styles on that the newer save owns but had
  replaced, and its worn shirt was forgotten. A save without that data uses the list of all saves
  (`data\KeptStyles.txt`), as before. VISE reads a name only at loads that begin after it was first asked for: after
  the update to this version a fresh game start is needed. Not checked in the game yet.
- Where VISE does not see the game's saves the mod reads and writes its blobs itself (`game/own_save_writer.cpp`,
  2026-12-26). Larp More Better 0.9.1 with VISE 1.0.1: the game's save functions (`+0x55DF32C` to `+0x55DFC04`) are
  untouched and ask `QueryApiImpl` (kept at `+0x6E04EB0`) for the save object, whose method table still led into the
  runner alone: VISE had wrapped another object. The names in the save are VISE's, so either side reads what the other
  wrote.
- "New Game" of the pause menu reads no save. Its script (`17CA1D94`) calls `MISC::_START_NEW_STORY_MODE` (no arguments,
  handler `+0x3CD9150`, sets `mode=Story000` and `newgame` and starts the launch chain); nothing else calls it, the
  start screen goes on with `_CONTINUE_STORY_MODE`. The mod notes the call and drops the blobs of the save before once
  the loading screen is there (`save_data_tick`), through VISE's `save_data_reset` where VISE does the saving. Read from
  the scripts and the game's code.
- Who a lead plays as is kept per save (2026-12-19, 1.2.2-dev.2361): the character's model per lead in VISE's save
  data (`ExtendedShops.play_as`, one line `lead <model> <character>`), the rest per character in `data\play_as.txt`.
  The save's stored outfit is a copy of the ped's look (`_COPY_PED_OUTFIT_TO_COLLECTION`, then
  `_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT`), and the look names own kits (the shop preview log of 2026-12-19
  08:44 showed `310B9A72` / `6C6B1AE4` = Lucia's head and torso under the big female body's bits): the copy into the
  stored outfit is hooked and the own kits of playing as someone go in as the game's kits (see above). Not checked in the game yet:
  whether the game also writes the stored outfit another way (`PERSCHAR::_UPDATE_PERSCHAR_FROM_PED`).
- Not known yet: what sets a character's voice. Not tried yet: a character switch, a respawn, a big male body.

- The copies hooks inside a look build run for every kit object of every look, on the game's build threads, several
  at once. While a lead played as someone, each one asked `VirtualQuery` a few times (through `readable()`) under a
  lock of the mod: every look build took about a second and the game ran at 0 to 6 frames a second on Vodka and CNF
  (2026-12-19, found by sampling the build threads' stacks, dev.3106). Code there reads through
  `readable_remembered()` and holds no lock while it reads the game's memory.

### High heels on a big body: bare flat feet (2026-12-22, 1.2.2-dev.4233 to dev.4238)

- Lucia's courts E89C5F5F (parts from 61A3B7F3, `shoescourts_fw5_003_low_hh_full`, base 6FD1581B = flat slippers in the
  same three slots) on Raina: right while drawn from the game's model, bare flat feet and a scrap of the shoe behind
  the heel from the fitted copy. Not the cause: the hidden zones (the shoe hides none of the body layer), the emptied
  model data list, the slippers' own record. The converter hangs the shoe on the flat foot of the big body; the copies
  of `_hh_` models are left out of the list.

### A watch of the lead on a big body lies at the ped's root (2026-12-21, 1.2.2-dev.4206 to dev.4211)

- Lucia playing as Raina: her watch `147077F4` (`s01_watchcrowex_fr1_002`) drawn from its `fb1` body copy lies flat on
  the floor between the feet, at the ped's root. Found by taking kits out of the look one by one
  (`look_without.request`); the base kit of her courts `E89C5F5F` (slippers in the same part slots) is not it.
- Not the model data: the original and the copy have none (`copy_data.request` probe, dev.4210: own, made and
  original all null); rigid pieces have none and draw anyway.
- Not vertices left without bones: the converter reports 16 bones dropped and no bare vertex (esconvert 1301).
- The converter treats the watch as cloth (`hangs_on_own_bones`: about half its weight is on bones outside the ped
  skeleton) and reskinned every vertex to the big body's surface: those own bones are what holds it at the wrist, and
  reskinned it was drawn at the root. esconvert 1302 keeps the skin of jewellery (`is_jewellery`, by the kind word of
  the model's name): the watch left the floor (round 22, dev.4211).

## Characters the player has met (2026-12-19, 1.2.2-dev.2371 to dev.2581)

- The game has its own "identity discovery": names the player has learnt, kept in the save. The scripts mark a story
  character when it is introduced (shared.cs `func_08A92C`): `_GET_PERSCHAR_MODEL_NAME`, then
  `PLAYER::_GET_DISCOVERABLE_NAME_HASH_FOR_CHARACTER(model, 0, perschar)` and
  `PLAYER::_SET_PLAYER_HAS_DISCOVERED_CHARACTER_NAME_SP(GET_PLAYER_INDEX(), 0, name, 0, 0)`. The second argument is
  the kind of name: 0 for characters (the native script passes 3 for vehicles, and reads it for an entity with
  `GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY(entity, &kind)`).
- Reading it: the name hash of a character comes from its ped, `PLAYER::GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY
  (ped, &kind)` (`0x3C09590`); `_GET_DISCOVERABLE_NAME_HASH_FOR_MODEL(model)` (`0x3C09650`) answered 0 for all 117
  story models (dev.2432, it serves vehicles). The mod learns the names from the peds near the player and keeps them in
  `data\play_as_names.txt`.
  `PLAYER::_GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP(player, kind, name)` (`0x44FF7A0`) says whether it is known,
  `PLAYER::_GET_DISCOVERABLE_LINKED_NAME_HASH(name)` (`0x3C1AD50`) the text label the HUD shows for it (shared.cs
  `func_367C47`). Code: `src/game/discovery_calls.cpp`, `src/styles/kept_styles_met.cpp`.
- Model names of story characters are `cs_<name>` (`cs_vicki` = `63073D1EE4A0783A`, `cs_raina_koleva` =
  `95FDE9269319160E`). `tools/gen_play_as_people.py` guesses them from the NPC model table and from the style models
  of named characters (`cs_vicki_hairbun_fr1_...`); a guess the game does not have (`STREAMING::IS_MODEL_IN_CDIMAGE`)
  is left out at run time (79 of 117 are in the game). Research: [met probe](../met-probe.md).

## How a character walks (2026-12-28, from the game files)

- The style of standing, walking and running is the key at +0x18 of a model's record in `metapeds.zmt`, one of
  `archetypes/human.zmt` (71 in use). Lucia (`2FE5AF54`) and Jason (`257E5BAC`) have one each that nobody else has, so
  every character walks another way than the lead. Most have `ambient_female` or `ambient_male`.
- With a lead's arm poses 63 to 95 % of the forearm and hand points of the `fo1` body lie inside its trunk. The game has
  the styles `xxl_female` `407F5545` and `xxl_male` `A9F6DD5C`; the records of these people say `ambient_*`,
  `pedpersonality.zmt` gives them the xxl style by a trait.
- `PED::_SET_PED_WALK_STYLE(ped, style)` writes component +0x1610 and does nothing one can see on the player (tried
  2026-12-28 with Shanese, Raina, a police officer): what reads it takes numbers from it, no clips.
- The clips come from the set (0x04F8C00): the personality's (traits component of the ped's id, 0x4E59150, [+0x88]
  +0x64), else the one given to the ped (+0x124), else the model's (+0x1FC). The motion component (0x4D9F7C0) keeps the
  chosen one at +0x2120 and chooses anew when +0x63C9 is set. A change of personality (0xC7FC50) writes +0x124 and
  +0x63C9, but turns some peds away, the player most likely. `game/ped_walk_set.*` writes the same two.
  Tried on Shanese (2026-12-28): at once and without loading anything, hands 28 -> 35 cm from the trunk's axis standing,
  31 -> 40 walking; it outlived an arrest. The leads have their own set in +0x124 from the start. Play as gives it with
  the height (`walk_as`), and leaves a set alone that no character has: the game's own for the moment.
- `tools/play_as_walk_styles.txt` holds what was read, `styles/walk_styles.cpp` answers for a character. Test:
  [walk style test](../walk-style-test.md).

## What keeps hair off the body (2026-12-28)

- Strands collide with invisible capsules on the bones: `haircollisions_<body>_<part>`, type 88, in the pack of the
  strands. `fr1` and `mr1` have body, head and shoulder, `fb1` only shoulder and lower body, `mb1` a body, `mo1` a
  shoulder, `fo1` only a head. Which code gives a ped those of its body is unknown; a lead playing as somebody bigger
  keeps too slim ones, and the game's long hair (`59A05B59`, `E5B081A3`) went through nape and back.
- `characters_secondary_motion_asset_map` gives each model its parts (the list in the model data object). 164 hoods, hats,
  masks and one wig name a shape there, always in the second group (header >> 3). A hairstyle can name one the same way
  (game, dev.4418, `59A05B59`): with `mo1_shoulder` + `mb1_body` it lies on Shanese's nape, back and shoulders, with
  `fb1_shoulder` + `fb1_lowerbody` close on Raina's nape. `mb1_body` alone leaves Shanese's nape open and holds the hair off
  Raina's chest like a cape. `src/fit/hair_shapes.cpp` does it for each hairstyle a look of such a body draws. The men's
  bodies get the game's shapes of their size; seen on Abel over a jacket only.
- The first group of a garment's list holds cloth parts (1,026 entries of 1,218 garments with a known name, no hair shape
  among them), the second what hair and cloth collide with, and some fur and fringe (2027-01-01). Bucket hat `0913B88F`
  (`hatbucket_fr1_005`) has one and five. The model data of a fitted garment had the whole list emptied for the cloth's
  sake, so braids `EA65FC96` came through the crown of the fitted hat (issue 1149, game, dev.4487). Only the first group
  goes now (`leave_first_group_out`). Fur jacket `2B763314` on a big body had lost its fur the same way (it names collar,
  arms and body in the second group) and has it again, with small bare spots left (game, dev.4490, cause not looked for).
- `fb1_lowerbody` is waist and hips, no arms: strands of `E5B081A3` and `59A05B59` sank into Raina's shoulders (game,
  dev.4424). Measured offline, each body's skin in its bind pose above the breast against the capsules on the bones of
  `ambient_femalebody`: `fr1` with its own shapes has 12 % of the skin more than 20 mm outside them, `fb1` with
  `fb1_shoulder` + `fb1_lowerbody` 49 %, with `fb1_shoulder` + `fr1_body` 14 %. `mb1` with `mb1_body` 10 %, with
  `mr1_shoulder` added 3 %. For `fo1` and `mo1` nothing the game has fits better than what they get (17 and 8 %).
  Shapes of two files can carry the same key; what the game does then is unknown, so no body gets such a pair.
- `fb1`: what stayed open are the upper arms. `fr1_body` is as wide as a normal woman, so 25 % of the skin on the outside of
  Raina's upper arms lies more than 10 mm outside every capsule in the bind pose (up to 44 mm), 37 to 51 % in recorded
  poses with the arms down; `fr1` with its own shapes has 2 %. No file of the game covers them. So the converter writes
  own versions of `fb1_shoulder` and `fr1_body` for that body (`tools/esconvert/src/hair_shapes.rs`, 2026-12-29): the six
  capsules of trapezius, shoulder and upper arm fitted to the skin in place, both radii the same, everything else as it
  was. They are registered as type 88 copies and named instead of the game's (`hair_shapes_fitted`). Computed: 0 to 2 % of
  the outer arm in all poses but one (6 %, arm raised), back of the shoulder 0 to 2 % (before 11 to 47 %). That is as
  close as `fr1` is covered by the game's own shapes. Game, dev.4449: `E5B081A3` lies on the shoulder where it was inside
  before, `59A05B59` in part, `FDC422D2` hardly differs; single thin strands still end in the skin, and the strap of a
  halter top shows through at the nape as before. The first look after the converter wrote the files gets the game's
  shapes for a moment, then the fitted ones.
- The strand parts are asked for by the first word of the registry's value (278D69A -> 278C190 -> 694620), not by the
  model the kit names: an entry that only points to the game's own drawable cannot bring other parts along.
- Shape file: count +28h, shapes +30h, 90h bytes each: position +0, quaternion +10h, bone and weight up to 4 times +28h,
  sizes +50h, kind +80h (1 box, 3 capsule, 4 tapered capsule, 6 ellipsoid), the long axis is y.
- `metapeds.zmt` +0x168 has one value per body type (`fr1` `C2025E07`, `fb1` `786252E4`, `fo1` `B7D91B9E`, `mr1`
  `58EEB7E9`, `mb1` `6332E5B5`, `mo1` `4B269021`), +0x16C the bounds by sex. What the first one names is unknown.

## Cloth parts (2027-01-02)

Read from 706 files of the game, not from its code; 1 file lacks the painted channel.

- `characters_secondary_motion_asset_map` (type 110): entries of 32 bytes at multiples of 16, the model's name hash, two
  empty words and a pointer to its list (see the hair shapes above: u32 header, low three bits = cloth parts). 2711 models.
  About half of the garments have cloth, nearly all jackets and hoodies. Names: `cloth_<model without _full>`, often with the
  part behind it (`_base`, `_collar`, `_zipper`, `_drawstrings`).
- A cloth part is a file of type 88 with one block (pointers from 0x50000000). Detail levels are records of 0x2A0 bytes from
  0x20 on: +0x138 number of particles, +0x08 the particles (x, y, z in the space the garment is made in, then a mass);
  +0x20 (u16) number of springs, +0x18 the springs of 16 bytes (two u16 particles, rest length = the distance of the two
  as made, a stiffness); three arrays of skins (number +0x188, +0x1C0, +0x1F8, pointer behind it), 40 bytes a particle:
  eight bone hashes, eight weights (255 in all). Behind each skin (+0x20 from it) a table numbers its bones: number of
  groups, number of bones, pointer, number of bones again with 1 in the upper half; a group is 16 bytes (low seven bits of
  the bone's hash, 0x80 for an empty place) and 16 times bone and number, its place the other bits of the hash, a full
  group passes on to the next. Every bone a skin names has to be in its table, the 0 of empty places too: the lookup
  (`0x4293D70`, loop at `0x4295520`) has no end, the game stands still (flared jeans, dev.4502). +0x260 count, +0x268 floats in rows of a multiple of 8: x, y, z, turn (x, y, z, w), mass, one
  by mass. The first two hang on garment bones, the third on the ped's: where the particle is
  pulled to. Painted channels: number +0x230, pointer +0x238, 24 bytes each (name hash, 0, count twice, pointer to a byte
  per particle). `E4DF46D5` says how far a particle is simulated: 0 at shoulders and chest, 255 from the waist down.
- The particles lie 12 to 13 mm from the garment's nearest vertex (95 %: 22 mm).

## The crowd as Play-as characters (2026-12-27, from the game files; tried in the game 2026-12-28)

- `tools/gen_play_as_crowd.py` lists the 1960 named human models that are not story characters of the other list, from
  the kits of every character model. Women carry the torso kit `FA713808`, men `2DFAD671` or `0E7BA402`.
- Bodies of their own (553 people scanned and real peds put beside the lead, 2026-12-31): the people of `ag_beu_*` and
  `ag_beuz_m_00` have heads 1.23 to 1.34 times as large in the game too (body control `9C978205`, 0.25 for them, about 0 for
  others). `ag_beuz_m_01` and `cs_kyle_monster` (torso model `6A7A1966CDAA912E`, height 1.30 and 1.68) are monsters no
  clothes of the lead fit. Torso kit `0E7BA402` (model `872FD03C63FD3121`) is a skeleton: all of `css_ufoara_m_01` and
  single outfits of `ag_beu_m_00` and `ag_beuz_m_00`. `cs_mister_mangrove` has skin of bark. The lists leave them all out.
  `cs_papa_audacity` has no torso kit, `cs_kent_paul` and `cs_merman` no legs: there the lead's own is drawn.
- How to find such bodies in the files: the third map of a torso part (+32 in the 184 bytes) is one of two for all people
  of the game, but for these, kit `47CAFAAD` (no wrists, hands in pieces; one outfit each of `ag_beu_m_00`, `ag_beuz_m_00`, left out,
  and of `cs_donnie`, whose usual outfit is whole) and the
  lead's double `ag_tss_player02_f_00`.
- Children: all eight child models carry the kit `24CD4D3F`; child heads hang on `F934E9F8`, babies on `2FC91CEB`. The
  generator leaves out whoever has one of them, or a head on a base that no known adult has. Models without a name are
  left out as well.
- A crowd model is not one person: its outfits name many heads (53 for the club dancers). So a pick is the model and a
  number made from the kits and body controls read (`person_number`).
- A kit of a person is not in every outfit of the model. After a start the mod holds the model's outfits one after the
  other until the one that brings the person's kits is loaded, and remembers its number in `play_as.txt`.
- Self-test 2026-12-28 (dev.4387): 120 people, height right and all body parts drawn on each; head there after two cold
  starts, a load, a character switch and a death.
- The body controls read from a person include those of its clothes and hair; a lead that does not wear them has no such
  control ("none" in the body check), which most likely is no fault.
- The outfits held for characters no longer played are given back once the next look is on (`npc_outfits_hold_only`).

### Which people a crowd model has (2026-12-31, from the game files)

- An outfit of a model fixes head, eyes, torso, legs and height. So a person is the first outfit with its head and its
  torso and legs: the club dancers have 101 outfits, 28 faces, 57 people. All 169 crowd people of a player's
  `play_as.txt` were found in an outfit of their model. 1555 of the 1960 models have more than one person, the median is
  10, the most 88.
- `kitped_definitions.zmt`, block of type 0x100: 24 bytes per model (`joaat` of its name, outfit count +8, reference
  +0x10) to 32-byte entries (outfit hash +0, the one the engine's model info lists; record key +4; height factor +0x1C).
  The order is the engine's.
- The model's kit file, block `A9D57751`: 80 bytes per record (key +0, element count +0x38, 64-bit reference +0x40) to
  elements of 8 bytes (kit or nested record, tag). Categories: head `378AD10C`, eyes `EA24B45E`, general head `F87BA513`,
  torso `3817131D`, legs `44925BFD`.
- `tools/gen_play_as_persons.py` writes the table (`src/generated/play_as_persons.hpp`). Run it after
  `tools/gen_play_as_crowd.py`, whose models it covers. The number of a person in the menu is its place in this table.
- `PED::_CREATE_PED_OUTFIT` makes a ped in a given outfit: cells 7 and 8 are its request of 12 bytes. The game's scripts
  do so after `MISC::_REQUEST_OUTFIT_FROM_MODEL`. `PED::_CREATE_PED_OUTFIT_VARIANT` has one cell more, a tag, and picks
  the outfit itself: with a request in those cells it refuses every ped (seen 2027-01-01, dev.4482).

## Clothing racks: who draws what (2026-12-22, 1.2.2-dev.4239 to dev.4251)

- About 80 ms after a key the rack puts the new tile's look on its own ped with `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED`;
  the focus key on the player's blackboard reads 0 during that call and names the new tile about 13 ms later. The
  picture changes about 180 ms after the call. In the same script step three
  `_FORCE_APPLY_OUTFIT_AND_OVERRIDES_FROM_COLLECTION_TO_PED` calls on the lead build the looks of the focused tile and
  the ones beside it, so the garment such a call names is often a neighbour's.
- A look whose garment has a kit record but no loaded models draws nothing in that place: bare body, or the lead's own
  top, until the mod puts the garment on (seen for about 330 ms in frames).
- `_ADD_INVENTORY_ITEM_TO_PED` on the lead itself while a rack is open is "buy and wear" / "wear"; a plain buy has none.
- With both leads out together a clothing store also opens its racks for the lead standing by (2026-12-22). Whose rack
  it is comes from the ped the preview calls name, else from the model of the store's own ped (`rack_lead_model`, log
  line "a clothing store's rack is open for the other lead"). Which of the two it names then is not seen in a log yet.
- A garment kit that holds one part with a tag other than `base` is made for that way of wearing only (shirt
  `1D30FFF6`: `CEF342B1`, sleeves rolled up). Worn as `base` it gets the hidden zones of its base record, there for
  long sleeves (zones 167-170 and 207-210 more than its own way hides): no forearms.
  Other garments have a way of their own that hides far more than the plain one (model `DDCA264D1771B370`, way
  `05C36E72`: 168 zones), so the mod draws a garment in its own way only when that hides less of the body.
  The shirts of that model (21 colours, `2E5A0E07`) are never drawn on Lucia, whatever the log says ("put on the
  preview in place"), and take her top off: left out of the racks (`kGarmentsWithoutModels`). Their records are built
  like those of `092A9973`, which is drawn (one own part in another way, the plain one in the base's base). Both have
  the unset material in the plain way (see below), so that alone does not make a piece invisible.
- `_GET_EXPANDED_KIT_HASHES(0, kit)` answers with the list of property `1C65C1AA`, null when neither the kit nor its
  bases have one. The story's script `0E8E47D1` looks through it for a pulled down way (`EBFD59B5`, `026594CD`) of every
  worn mask but two kinds (`11695279`, `7F6CA80C`), some seconds after it came on, without a check for null. The
  crash of issue 864 (NPC mask `C961C1DE`, 2026-12-24) fits that: the script interpreter read address 0x8 (game
  +0x3DE915C) while that script ran, about 10 s after the mask came on. 158 of 498 NPC masks have no list; they get the one of a game mask with `44E21C90` alone
  (`answer_ways_of_garment`). Read from the crash log, the scripts and the kit files; not yet seen in the game.
- The game books all clothes the plain way (`44E21C90`), its racks wear shoes as `1E2F0834`. The Rook 5 High (`104F0B36`) has
  its model (`672D48A32B2817E6`) in `1E2F0834`, `C90F7944` and `3D26F8C9` only; in the other ten ways its template draws a
  white shoe (`C463F5D4F6DFCCE2`) with the unset material. A piece of the other lead is therefore drawn in the way that
  has its colour (`way_of_other_leads_garment`; Jason had the wrong shoe after a change of clothes or a load, 2026-12-27).
- The material of a part is 24 bytes at +0x10 (three u64, each taken from the first record of the chain that sets it).
  `D2288F458AC8C7E2 13B3A5B916AC7F30 8DC90D4805245ED9` is the unset one the templates carry: the piece shows without
  its colours or not at all. No garment of the game is worn in a way with it; 872 NPC garments were (122 T-shirts, 112
  polo shirts, 83 brogues, 50 sneakers ...), because their colours are only in the ways their NPCs wear: the Hiking
  Sneakers `15B57F73` (issue 865, 2026-12-24). `way_with_colour` takes a listed way with a colour, else the one that
  hides the most similar zones, but none that hides over 50 zones more (`092A9973`: 98 against 1): 812 pieces get
  their colours, 60 stay as they were. Read from the kit files, not yet looked at in the game; `36A40AF1`, `992CD979`,
  `D801AEA1` and `18B2F3A2` in `kGarmentsWithoutModels` have the same fault and may go back on the racks once seen drawn.
- Property `1C65C1AA` of a kit lists its ways of wearing; the stores and the inventory's dressing take the first. For 255
  NPC garments (119 shirt dresses, 41 casual shirts, 30 polo shirts ...) no record of the chain has a part with that tag
  (`B0413688` and `468E7EA4`: `F656C40F`), so nothing is drawn although kit and models are loaded, in the preview and on
  the lead after the purchase. The look build asks for no kit object then, so the way is changed to the plain one where a
  script names it and in the look's list before the build (`way_with_a_part`, 1.2.2-dev.4264).
- The wardrobe names a garment with its way at every build of a tile's look. The mod's dressing in place put it in the
  plain way (`44E21C90`), so the wear style changed about 100 ms after the tile opened and `0AC04512` (`8E14AAC1`) could
  lose the body under it. It takes the way the rack named last (`rack_way_of`, 1.2.2-dev.4267).
- The same in every dressing of the mod's and in the stored look: they name a garment the plain way. One whose list has no
  plain way (`02D5C4D4`: `8E14AAC1`) is drawn in the first way it lists that has a model (`first_listed_way`,
  1.2.2-dev.4271).
- Every look that goes on a ped sets 35 of its 165 body controls back (23 to the lead's own value, 12 to 1.0), some ticks
  after the call. While a character is played they are written again right then (`keep_body_after_look`), 31 to 94 ms
  after it, which showed as a flash of the lead's body at every shop tile. So the setter `0x4F95310` is hooked and
  writes the character's values itself, whenever it is called (`game/body_control_hook.cpp`; until 1.2.2-dev.4277 only
  for 3 s after a look, too short for a colour still loading). That the look
  goes through this setter is an inference from the code (16 callers, best candidate `0x556CB00`), not seen in the
  game yet: with `developer=1` the styles log names the callers ("dev: body controls of ... set").
- The setter's first 16 bytes stay the game's (2026-12-24): Kerosene compares them once at its start and locks its Body
  Shape menu for the session when they differ, its add-on Heavy Weight does the same and puts its own jump there. Modmee checks
  the same 16 bytes for its body controls, ViceHook searches for the first 36 at its start (`pedBodySet`). The
  hook sits at byte 16, between two instructions, and reaches the mod through `game/body_control_stub.cpp`. Any mod may
  come first; the mod's value is the last one written. It goes in only once a lead is drawn as a character. Kerosene's
  sliders write through this setter: while a lead plays as a character, the character's values win.
- Seen in the game (1.2.2-dev.4274): at a shop tile the look sets 49 controls from `+0x1184325` (35 kept at the
  character's) and 52 from `+0x3998155` (21 kept), through this setter; the flash is gone.
- A skeleton read right after a load or a switch can be unposed: 253 or 280 bones, `SKEL_Head` `34C53E77` with rotation
  0 0 0 1 at 0 0 1.35 (1.75). A face written from it moves every strand fitted to it 1.3 to 1.8 m to the side (a lock
  floating beside Jason, 1.2.2-dev.4272). Since 1.2.2-dev.4275 such a reading is not written and is read again every
  5 s, such files count as missing, and face sets with strands far off are deleted once at a game start
  (`fit/face_files.cpp`). The boxes in a strand file do not show it, only the points do.
- Two controls are moved between 0 and 1 by the game while a ped lives (setter calls from `+0x4F95157`, the values of its
  animations): `C9E5717C` and `1BD90917`. Both leads always read 1, 30 of 50 learnt characters read 0. With `C9E5717C`
  held at 0 the ped has no torso, the shoulders sit on the hips (2026-12-23: a character read twice within 75 s, 210
  controls the same but for these two, broken with 0, whole with 1). The mod no longer learns or keeps them
  (`is_moved_by_the_game`).
- The control table is built anew by `0x54F9A40` (only caller `0x2BA9DA0`): it saves the values into the body's map
  (`+0xA8`) first and takes them from there, so it does not reset anything.
- The lead standing by gets its character's controls, height and stance too (1.2.2-dev.4273).
- A bare template (`640582EB`) is dropped before the ped is dressed: the look names it, the ped has no top. So the call
  that builds the look names the garment made from it (`garment_to_name`); swapping the kit object is too late.
- 270 NPC tops name no ways at all, so they are worn plain, and their plain way hides the body's neck and chest zones
  (0 to 6 and more): an open collar shows the inside. Of the game's own garments with such a plain way (141) none lists it
  first. Since 1.2.2-dev.4263 they are drawn in the way with the same model that leaves the neck (`way_with_a_neck`).
- The mod's own dressing at a rack starts from a copy of the ped: a hospital gown (one piece) had taken the trousers off,
  and every shirt put on in place after it stood there without. The pieces missing against the store's own look of the
  tile go back in (`shop/rack_looks.hpp`).
- The rack's `_ADD_INVENTORY_ITEM_TO_PED` call cannot be kept back and made a tick later: the game crashed as the rack
  opened (dev.4245, 2 of 2: +0x3DF4D9C, then the assert trap +0x22106E0). The call always goes through.
- Six models that sold garments name are in none of the game's files (all archives searched): the "invisible" bra and
  shorts (5 garments, left out: `kGarmentsWithoutModels`), two stockings, a thong and a novelty glove (25 garments).
- The rack's `_ADD_INVENTORY_ITEM_TO_PED` answers with a pointer into the script's memory, not a yes or no: a made-up
  answer crashes the script. Of the `_FORCE_APPLY_...` looks built in the same burst the first one is the focused tile's.
- A garment that is in no NPC outfit asks for the outfit of an NPC with the same model (`garment_holder_model`).
- Every flicker left in dev.4248 (8 of 25 first visits) was a tile whose models were missing at the focus. An outfit
  collection with the garment in it, loaded by the mod, brings them (47-125 ms), so `shop/garment_models.cpp` loads one
  for the focused tile and the six after it.
- `copies_kit_models_loaded` is no loading check: 37 of the crop rack's 106 garments read "loaded" and 69 "not loaded" on
  two builds and after two starts alike, and garments of both groups are drawn. The model data map holds some models only.
  Whether a garment can be put on is told by the request of the look the mod holds for it (`garment_models_ready`).
- A big body's rack (play as) flickered up to a second after a step: each fitting run for the tiles ahead ended in a
  tile hop. The hop is only made when the tile looked at got a copy itself (dev.4252).
- An NPC's outfit is only needed for the garment's kit record; the look the mod loads brings the models, whichever outfit
  it was (garment check: 13875 of 13879 of Lucia's, dev.4252). Asking outfit after outfit until the model data map
  said yes kept dozens of them going, 12 to 19 given back and asked for in one tick, and the game stopped itself
  (+0xB46F7C, twice as Jason). From dev.4253 an outfit counts as soon as the kit is in the store.
- A garment the lead wears is taken out of the copied look before it is put in: a second insert is refused, and the
  garment read "NOT loaded" (`052AE6B1`).
- A store asks for the lists of all its racks and tabs when it opens, so the list asked for last does not name the rack
  on screen. Up to dev.4253 the tiles loaded ahead were taken from it: `00D82766` follows `00BE8414` on the screen and
  its look was only asked for at the focus (187 ms); a garment on two racks got the other rack's neighbours
  (`0B9482A1`, dev.4254). Now they come from the view the menu binds tiles of (`tile_places.hpp`), without the tiles the
  store does not stock, for the game's own racks too.
- The kits of `9B98DC25`, `43D76491` and `CD122B19` never come: the game refuses the only outfit that has them.
  `761EC031` has its kit and its look never loads; it draws nothing (2026-12-25) and is out of the racks
  (`kGarmentsWithoutModels`).
- A look a shop asked for that never loads keeps the next saved game behind its loading screen for good: tattoo
  `8FD8C03B`, looked at once, two loads out of two (2026-12-25). Of 6,096 styles it is the only one; it is left out
  (`kStylesThatNeverLoad`).
- Buying a garment with wear dresses the lead anew and can take off a bought piercing (`07686BAD`, with the set
  `061117DD` owned as well, which excludes it). The mod puts it on again once the rack has closed.
- After a game start the first switch to the other lead puts the game's own outfit on them (`_ADD_INVENTORY_ITEM_TO_PED`
  by the game, Jason in swim shorts `8303B5E0`), not the clothes worn at the save.
- `70DAE552` ("NPC Nails 79", `toenailsnatural_fr1_000_short`) is Lucia's own pair of toenails: three of her own outfits
  hold it beside her brows and lashes (`character_kits_streamed.zmt`). It is no style: no tile, no item, and a removal
  puts it back (`put_own_toenails_back`, issue 863). An entry of it on the off list marks a save where an older version
  took it off; the next dressing puts it back and drops the entry.
- All rigged long nails are made for the female body. Up to 1.2.1 a pair bought for Lucia while Jason was played was
  booked for Jason; `take_nails_off_jason` clears what is left of it (issue 878, not seen in a log).
- A piece with a model for the other lead's body hangs in the air on this one (an earring at Jason's throat, issue 890).
  `kept_styles_unfitted.cpp`: a worn piece without a fitted copy or stand-in comes off at the next dressing where the
  lead neither owns nor keeps it, also out of the stored outfit. A bought one waits off the lead and goes on once its copy
  is made; with fitting switched off it stays as the player has it. Hair is left alone, nobody goes bald. Not in shops,
  during a random look or in another mod's look.
- No dressing of the mod leaves the lower body bare, nor Lucia's upper body: what covers it stays on where nothing that
  goes on with its kit in the store covers the place (`kept_so_nobody_is_naked`). It adds nothing, so nothing of it is
  saved.
- A full chest tattoo (`69DABB8B`) and one on the left or right half (`16AF092E`, `68A2BD50`) shut each other out: with
  both kept, each dressing left one off and the next put it on again (`9FA83A7A`, `331D78D3`, 2026-12-25). The newer one
  is worn, a purchase takes the other out (`styles/tattoo_places.hpp`). Seen left off as well, partner not proven: full
  back `0D1F1B4D`, right leg sleeve `012A53DE` with lower right leg `509345D4`.
- Of a mask over the ears and an ear piercing the one put into a look first is left off. After a load the mask went in
  before the kept piercings and never came on; it goes in last now.

## Reading a look instead of trying it

`remove_collection_item` tells whether a look holds a kit, but putting the kit back loses its way of wearing (the tag in
the entry's high half). For a mask that is the difference between on the face and pulled down: 1.3.2 tried the last mask
this way in every look of the game and brought it back at each change of clothes (issue 907, 2026-12-26). What a look
holds is read with `entries_of_look`; an entry goes back in as it was with `insert_collection_entry`.

Two make-ups of the game can share kits (`84AC4B78` with `EA0CE93C` and `84529DC9`). One taken off long ago is not on
because the other brings its kits, and those kits stay when it is taken off (`off_styles_worn`,
`kits_of_worn_game_items`); taken off, the game dropped the worn mark of the make-up that is on.

## The item wheel (2026-12-26, 1.3.3-dev.4324)

- Putting a mask, hat or glasses on there: `_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` with a look that names the item,
  `_ADD_INVENTORY_ITEM_TO_PED`, a second look filled with what is worn (it names nothing), the second native again, all
  within 0.2 s. Taking it off: one `_ADD_INVENTORY_ITEM_TO_PED`, no look that names it.
- Taking off: 0.06 to 0.25 s before that `_ADD_INVENTORY_ITEM_TO_PED` the game works an inventory transaction off that
  puts nothing in ("purchase applied, but the game's put-in record was not seen"). The two
  `_ADD_INVENTORY_ITEM_TO_PED` right after a load have none, so the pair tells a take-off from the game's own dressing.
- The first look holds the picked item and nothing else (recorder, 2026-12-26 06:26:58.691). Under VISE 0.9 the mod took
  the game's looks for another mod's and put all kept styles into it: with an ear piercing among them the Scuba Hood
  `2C561AB7` stayed off, wherever the mask stood in the look (1.3.3-dev.4325 to 4328). The
  looks of a press are left alone now (`is_look_of_the_wheel`).
- A press in the first 15 s after a load comes before the mod's dressing, which put the old mask or glasses of the save
  on over it. The pick goes into the save's look now.
- A garment whose kit is not in the kit store is left off without a word, and its worn mark goes. So the outfits of the
  NPC masks, hats and glasses the leads own are held from the load on (`kept_styles_picked_garments.cpp`).
- The holds for the session end at 160 outfits. Every piece bought or tried on counted until the game ended, so after 90
  minutes of play with much shopping nothing new was held (`STYL-W21` in the log of issue 1084): a mask bought later lost
  its kit after 20 s. The played lead got it a moment after the press, the lead standing by, whom the game masks along,
  only lost the hat. Since then the piece unused for longest gives its place up, never a worn one
  (`styles/session_holds.hpp`). Read from the log and the code, not seen in the game.
- The game dresses the lead behind the loading screen: in six loads on 2026-12-26 its last look went on 1.5 to 33 s before
  the player was there, none after it. The save's look is booked about 0.2 s before the kits of the NPC styles are in, so
  a bought hairstyle is left out, and NPC clothes, whose kits leave the store at the load and are back 1 to 7 s later. The
  mod puts them on behind the screen, once the game has put its looks on and as soon as the kits are in, and dresses the
  lead again as the screen goes, for what is still missing (`styles/load_settle.hpp`).
- In a load while playing the lead stands there first in the game's default clothes (`18CD978D DAF6AC13 6539DB49 4F4A1246`);
  the clothes of the save come up to 8 s later, the game's counted looks after them. Until 2026-12-28 the looks of an
  earlier load counted for the next one, so the mod copied the lead too early, and its look took the trousers of the save
  off again (`AF27CFAB`, jeans in their place; the next autosave kept them). A cold start was right: no look before it.
- Sleeping and loading take masks off, the game's own too. So the mask of a save is not put back after a load
  (`without_masks_but`): the mod had it on for 8 s then (2026-12-26). One pressed since the load stays.

## The night in sleepwear (2026-12-26)

The save made after putting sleepwear on in the wardrobe holds the sleepwear as the look, but the game dresses the lead in
the day clothes again, at getting up and at a load. NPC clothing among them has no kit at the load and is left off:
Jason stood there barefoot. `KeptLists::look_before` holds the last look with NPC clothing that was replaced whole; when
the lead stands in it after a load, it is the look put back. Whether sleepwear is on stays the game's business.

## The outfits of the game's own (2026-12-30, issue 1083)

Read from the shared script. A lead's outfits have names (PERSCHAR): the picked clothes `9D26590D`, the ten saved ones
(`kSavedOutfitSlots`), the appearance `3DB5F65A`, and outfits of the game's own. What Jason wears at home and in bed is
`89DB5AEC`, Lucia `1116FCCB` (`func_36335C`); others are for the shower, a job or a mission. Each chapter has its own version:
the game drops them all with `PERSCHAR::_RESET_STORED_PERSCHAR_OUTFIT` as the story goes on. No menu changes them.

- `_GET_ACTIVE_PERSCHAR_OUTFIT_HASH(character, 0)` names the one that is on. While that is one of the game's own, the game
  books new clothes into `9D26590D` (`func_5F931A`) and puts the lead back into it later.
- Up to 1.3.4 `store_players_look` copied the whole look of the lead into whatever outfit was on (logs of 2026-12-18: at the
  switch to the lead at home into `89DB5AEC` and `1116FCCB`). Bought gloves put on after a load, or a shirt still on, then
  stayed in the underwear until the next chapter. Now clothes are written into `9D26590D` only, garments of the save wait
  until the picked clothes are on, and nothing seen at home changes the record of what is worn.
- `repair_home_outfits` resets a home outfit that holds the lead's head: such a whole look is only there from the mod.
- The same copy went into outfits saved in the wardrobe while the lead wore one. Such an outfit holds the lead's head,
  skin, hair and make-up besides its clothes (`_GET_ELEMENTS_OF_OUTFIT` tells them only when asked with the appearance);
  one the game saves holds clothes only. Two of Lucia's with a whole look were empty after a load once she had bought the
  hairstyle `1D013211` and the game was saved (6 of 6, VISE 1.1.0 and 1.2.2), never those of clothes only, nor after
  `B213371A` or `E2796878`. In the running game they were whole until the load. Why this hairstyle does it is not known.
  `repair_saved_outfits` takes all but the clothes out at a load.
- An outfit put on outside the wardrobe leaves garments behind without anything in their place (gloves). What the outfit
  does not name leaves the record (`left_with_old_outfit`), else the next load put it onto the new outfit.
- An outfit out of the trunk of a car makes its saved slot the active outfit (`E251A9C6`, dev.4473). The trunk counts as an
  open menu for 8 s through its preview, but has no shop's ped, so no close is ever seen: up to dev.4472 what the scripts
  put on there was dropped and the record kept the old outfit. `scripts_dressed_while` tells it from a shop, and the lead
  is looked at 1.5 s after the menu. Compared with the same save (2026-12-30): a cap taken off that way was back on after
  a cold start with dev.4472, and stayed off with dev.4473.

## Breast piercings under clothes (2026-12-28)

- The jewellery stands 4 to 9 mm out of the skin. Lucia's bra and Jason's T-shirt lie closer and it came through; the
  game has no rule for it, as its NPCs wear these pieces bare or under loose clothes.
- A look that holds a garment over them leaves them out (`fit/piercing_cover.hpp`). What covers is told by the garment's
  layer (bras, dresses, swimsuits, tight shirts, T-shirts) or by the skin it hides on the trunk: bits 235 and 242 on the
  female body, 18 and 20 on the male one.
- The ped's own list of kits (`ped_drawn_kits`) does not hold a covered pair at all: a kit with no piece in sight is not
  listed (37 kits read on Lucia and on the rack's ped, 2026-12-28). Whether one is worn is told by the mod's list of
  worn styles (`copies_set_worn_pair`); dev.4413 asked the ped, and no rack was made ahead and no preview renewed.
  A look copied from the ped lacks the pair as well (the figure in the wardrobe's overview): it is added there, but for
  the tiles that take styles off.
- A shop builds the looks of the tiles beside the focused one ahead, and a studio's figure wears a bikini of its own
  (`B2613700`): looks built before the copies of it were there stayed smooth (2.7 s late at the first pair, dev.4415).
  `FigureRelief` compares what the figure draws with the pair of its tile and puts the right copy on in place. The studio's
  figure is `shown_shop_ped`: `store_ped_shown` only knows the ped of the call the racks and the wardrobe use.
- In the look a covered pair stands under its left-out name. `_REMOVE_OUTFIT_KIT_FROM_PED` asks the kit store for the kit
  first and does nothing for a name it does not know: the pair could not be taken off (dev.4399). A record with a part
  without a model was worse: the game stood still inside that call and ended itself 30 s later (dev.4406, three of three
  starts; the last lookup before was the covered name). So the record keeps the model, and its part hides every piece
  (`fit/body_piercings.cpp`).
- A tight top of Lucia shows them as a relief: esconvert 1336 (body fit 23) makes a second copy of it, one for each kind of
  jewellery: `pr` a bar, `pu` an upright bar, `po` a ring (`shape_of_piercing`). The digit is the body: 1 the garment as
  the game has it, 2 drawn on the body's skin (`fr1`, other breast sizes), 3 the big body (`fb1`), 4 XXL (`fo1`). The
  relief is pressed on Lucia's body and goes to the other one with the cloth: 2 to 3 mm beside the jewellery there.
- A bra gets one up to 8.5 mm from the skin, a top up to 10 mm, and none when it hangs loose at the waist (more than
  16 mm, a tank top 25.5): the slim polo stays smooth. Under a hoodie or closed jacket all stays smooth.
- A copy took 5 s until 2026-12-28, nearly all of it the converter's start (looking up every kit's model). Now 0.7 s for
  one top and 1.4 s for thirty, so an opened rack has all its tops made at once (`kept_styles_relief.cpp`).
- The store builds the looks of the tiles beside the focused one ahead. A top whose copy came after that stood there smooth
  until the tile was left and entered again; it is put on anew in place, once, under the copy's own name (with the game's
  name the finished parts stay).

## A character swap mod loads files at once (2026-12-29)

Protagonist Swap and Mandy's ReLove call the game's look loader +5BAFA20 with "wait" set when the player picks another
character. If a file of the look is not loaded yet, the game waits in +59634C0 -> +1C82B20: a loop over one loading step
(+9D8EC0 -> +9D9030) until nothing is left. The step takes the one work buffer of the game (record at [+764B400], byte
+0xC = taken; taken at +9D9C10, given back at +5DF6F0). Taken already: `int3` at +9D9C1F, the game ends. The other user
is +1EB80E0, which takes files out of memory and holds the buffer until its jobs are done.

- Seen four times beside Protagonist Swap 3.1.1 (picks of another character while a shop was open or our dressing after
  the change ran), never with Protagonist Swap alone (19 picks) or with fitted styles off (23 picks). The character is
  taken inside the first call to dress, build or put together a look after the pick, so any call of ours or of a game
  script in that moment starts the wait. Who held the buffer is not known; the log line names it.
- The loader leaves a step out by itself while files are taken out ([+764B240]+0x16989 = 0).
- `game/file_load_turn.cpp` (a workaround, the wait is the other mod's) does the same while the buffer is taken: the
  loop comes back to it. After 5 s the step runs as before.

## Showing a character at once (Play as rows, 2026-12-28)
- A hidden ped of a character is there 0.1 to 0.45 s after it is asked for, and its kits, body controls and height are
  complete about 0.1 s later: read then and after 4 s they were the same (developer log "read ... ms after its ped was
  there against"). Two readings 50 ms apart that agree are enough; the 4 s wait of the first versions was not needed.
- Building the lead's look takes 0.13 s. The game then builds the control table anew within 16 to 32 ms and may set some
  controls back up to a moment later (`keep_body_after_look`). From the key to the body: median 0.26 s, worst 1.0 s.
- A look does not reset controls the new body does not list: Shanese lists 100, and 11 of the person shown before her
  stayed at that one's value. What the mod moved on a lead is remembered (`moved_controls`).
- A check of the game's memory by `VirtualQuery` costs milliseconds in its large regions. Following a ped's task with
  `readable()` every tick made 40 ms ticks and the menu lost short key presses: `readable_now()` there.
