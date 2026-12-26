# Worn mark watch (developer research)

Only with `developer=1`; without it neither hook is placed. The question: who takes the worn mark of a game make-up
(`EA0CE93C` and `86A9A277` on Jason, not on Lucia) or beard 0.05 to 0.15 s after its purchase, and why it does not
come back.

It runs by itself. Buy a game make-up or beard, leave the shop, then read `shop.log` for `dev: worn mark watch:`.

- `a look is booked, flags F, slots S; make-up and beard items: ...; kits of the look: ...`: the game's code at
  `027C65E0` goes over a ped's look, before it changes anything. With flag 1 it first asks for "not worn" for every
  worn item (of those slots) whose definition names a kit the look does not hold, then for "worn" for the items whose
  kits it finds. Each item: its slot, that kit, whether the look holds it, its mark.
- `ITEM asked to be worn / NOT worn by ADDRESS`: a request for the mark at `02ED7E60`. `027C6ACB` is the first pass of
  the booking above, `027C6EA1` and `027C6FA0` the second; `03EACDB9` a native of the game's scripts or the mod.

Both hooks sit on the first bytes of their functions (`at_start` in `tools/other_mods.json`): there is no place behind
them that keeps the arguments, and a player's game never gets them.
