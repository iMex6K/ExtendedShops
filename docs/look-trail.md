# Look trail (developer research)

Only with `developer=1`; without it no hook is placed. The question: where does the look come from that a tattoo studio
puts on its ped at a tile change? That ped then wears the own hair and beard for about 0.1 s while the hair is tied back,
although every look the mod saw being filled holds the tied-back hair (2026-12-26). The open guess: the studio copies the
lead as a list of tiles is opened, before the hair is tied, and makes each tile's look from that copy.

It runs by itself during a studio visit, up to 1500 lines. In `shop.log`, `dev: look trail:`:

- `NATIVE(arguments); that ped's hair: ... -> answer`: a call that makes, copies, fills, changes, loads or gives back a
  look. A look's number is the low half of its cell. The calls the mod makes for its own looks are left out.
- `the game puts look L on ped P; that ped's hair: ...`: the look that shows next, with the hair before it.

Take the number of a look that is put on and walk back to the call that made it.
