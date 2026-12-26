# Worn mark watch (developer research)

Only with `developer=1`; without it neither hook is placed. The question: who takes the worn mark of a game make-up
or beard, and why it does not come back. Answered for the make-ups on 2026-12-26 (`docs/notes/items-and-kits.md`, the
booking `027C65E0`); it stays until the beards are looked at too.

It runs by itself. Buy a game make-up or beard, leave the shop, then read `shop.log` for `dev: worn mark watch:`.

- `a look is booked, flags F, slots S; make-up and beard items: ...; kits of the look: ...`: the game's code at
  `027C65E0` goes over a ped's look, before it changes anything. With flag 1 it first asks for "not worn" for every
  worn item (of those slots) whose definition names a kit the look does not hold, then for "worn" for the items whose
  kits it finds. Last, make-ups, beards and game hair get their mark by all kits of their record. Each item: its slot,
  how many kits its record has, which of them the look lacks (own kits of the mod stand in the look under their own
  names, the booking reads them as the game's), its mark.
- `ITEM asked to be worn / NOT worn by ADDRESS`: a request for the mark at `02ED7E60`. `027C6ACB` is the first pass of
  the booking above, `027C6EA1` and `027C6FA0` the second, `027C7B1F` (not worn)
  and `027C7DC4` (worn) the last; `03EACDB9` a native of the game's scripts or the mod.

Both hooks sit on the first bytes of their functions (`at_start` in `tools/other_mods.json`): there is no place behind
them that keeps the arguments, and a player's game never gets them.
