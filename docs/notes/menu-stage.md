# Mod menu stage: camera and slow world (2026-12-19)

What the game did when the mod menu put the character in its middle.

## Slow world

- `MISC::SET_TIME_SCALE(float)` slows everything, the player too (tested at 0.35 and 0.1 on LarpCity).
- `TASK::SET_ANIM_RATE(ped, rate, 0, false)` and `PED::SET_PED_MOVE_RATE_OVERRIDE(ped, rate)` (every frame) both
  return without error but change nothing visible on the slowed player.
- Open: the player's special ability (`PLAYER::_SPECIAL_ABILITY_ACTIVATE`, `_SPECIAL_ABILITY_DEACTIVATE`,
  `IS_SPECIAL_ABILITY_ACTIVE`, called as `(player index, 0)`). Research switch: `developer=1` and
  `[Developer] menu_slow_ability=1` with `menu_slow_world=1`; the styles log says "dev: mod menu stage: special
  ability ...".

## Wall check

- `SHAPETEST` line probe from the character to the camera (flags 1 | 16) finds glass doors and walls; the result's
  hit point comes back packed or padded, both are read.
