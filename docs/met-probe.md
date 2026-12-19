# Met probe (developer tool)

Playing as another character with `play_as_met_only=1` (preset Immersive) offers only characters the player has met.
"Met" is the game's own list of discovered names ([notes](notes/dressing.md#characters-the-player-has-met-2026-12-19-122-dev2371-not-yet-tried-in-the-game)).
The probe shows what the game answers for every character the mod knows of, to check that list against the story.

Only with `developer=1`. Drop an empty file `met_probe.request` beside `ExtendedShops.ini` while in the world; within
two seconds it is read and deleted, and `logs\dev.log` gets one line per character:

```
dev: met probe: cs_vicki 63073D1EE4A0783A in game 1 name <hash> known 1000 label <label> "Vicki"
```

- `in game`: the game has the model (`STREAMING::IS_MODEL_IN_CDIMAGE`).
- `name`: its discoverable name (`PLAYER::_GET_DISCOVERABLE_NAME_HASH_FOR_MODEL`), 0 for none.
- `known`: `PLAYER::_GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP` for the kinds 0, 1, 2 and 3; the mod uses kind 0.
- `label` and the text: the name the HUD shows (`PLAYER::_GET_DISCOVERABLE_LINKED_NAME_HASH`).

Code: `probe_if_asked` in `src/styles/kept_styles_met.cpp`.
