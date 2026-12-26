# Why bought styles left the look (log)

Part of [Logs and log codes](../logging.md).

`logs\styles.log` explains, without a timer, when bought styles stop showing on the played character. The mod's
hooks on the natives that put a look on a ped (`_ADD_` / `_APPLY_INVENTORY_ITEM_TO_PED`, the scene outfits
`MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` and `..._AND_OVERRIDES_...`, `PED::_SET_PRESET_OUTFIT_FOR_PED`,
`PED::_REMOVE_PED_RESTRICTED_OUTFIT_ITEMS`, `PED::_REMOVE_OUTFIT_KIT_FROM_PED`) note an event when their arguments
name the player and the call is not the mod's own; the mod's own dressing is an event too. About a second after the
last event of a burst (and only outside shop menus) the bought styles the player wears are compared with the check
before. Only a change writes a line:

```
06:02:11.420 | INFO  | styles  | -        | 2 of 6 bought styles left the player's look: 0A1B2C3D NPC Hairstyle, 01BD932C NPC Make-up | cause=MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED by game | clock=23:41
06:02:40.015 | INFO  | styles  | -        | 2 bought styles are on the player again: ... | cause=INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED by game | left_with=MISC::_FORCE_APPLY_... by game | off_s=28 | clock=23:41 -> 07:00 | time_skip=game clock moved 7 h 19 min in 28 s (a time skip such as sleeping)
```

`cause` is the last call before the check (`by game`, `by the mod` or another mod's file); `(last of N looks)` when
several came in a row. `clock` is the game's clock; `time_skip` names a jump of an hour or more of game time faster
than real time. A loading screen or a character switch starts the comparison again (the mod's dressing after a load
has its own line). With `developer=1` every such event is a Debug line (`dev: a look is put on the player: ...`) and
the recorder gets a `styles lost` / `styles back` trigger.

## The game's own calls under VISE 0.9

From VISE 0.9 on every native is answered by `vise_core.dll`, the game's own calls included, so the return address of a
hook lies there and each look of the game counted as another mod's: the rules that wait for "no other look mod" (pieces
of the other lead, stray nails on Jason) never ran (seen 2026-12-25 with 0.9.10). `other_caller` walks the stack past
VISE now: another plugin or script host gets its own name; `vise_core.dll` is what is left for the game
(`is_game_through_vise`). Such a look still gets the kept styles put into its empty slots, except those
of a press in the item wheel (one piece, see dressing.md), but takes no slot for good
and does not count as another look mod.
