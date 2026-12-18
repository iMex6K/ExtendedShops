# Look-as probe (developer tool)

Research for "play as another character": can Jason's or Lucia's own ped take another character's face, body shape
and size while it stays the lead (character, weapons, wheel, saves)? Runs only with `developer=1`. Code:
`src/styles/kept_styles_look_as.cpp`.

1. `look_as.request` beside the ini, a line `model <hex>` (the character's 64-bit model hash): the character is
   spawned 2.5 m in front of the player; after 4 s `dev\look_as.txt` holds both peds' kits (with category), body
   controls and bones (in the ped's space). `logs\styles.log`: `dev: look as: ...` with how far the skeletons differ.
2. `look_as_apply.request`: `kits <hex> ...` puts these kits of the character on the lead (the lead's kit of the same
   category comes out), `controls` writes all the character's body controls to the lead and keeps them so,
   `seconds N` (default 20) how long. Every 5 s a line compares the lead's bones with the character's. Several
   apply requests in a row are fine.
3. `look_as_stop.request`: the lead's look from before goes back on and the character is deleted.

A character switch or a load ends the probe without putting the look back.
