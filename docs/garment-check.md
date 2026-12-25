# Garment check (developer tool)

Which NPC garments of the clothing racks does the game never load? Walking every rack tile by tile takes hours, and
some racks were never reached by a self-test. The check loads each garment's look the way a rack tile does, on nobody,
eight at a time, and names those that did not load within 12 seconds.

Only with `developer=1`. Drop an empty file `garment_check.request` beside `ExtendedShops.ini` while in the world, no
shop menu open; within two seconds it is read and deleted. It goes over the garments of the played lead's body, one per
cut (its colours share the 3D model), so once as Jason and once as Lucia covers every cut. A file with kits in it (hex, one per line) asks for those only, the word `styles`
for every NPC style of the barbers and studios. Lines in the dev log:

```
dev: garment check: 800 garments of the male body to load
dev: garment check: 9B98DC25 NOT loaded: kit not in the store, holder AF5824FC117F8F72
dev: garment check: done: 799 loaded, 1 not
```

A look that never loads is more than an empty tile: the next save hangs behind its loading screen, as the game waits for
every look a shop has asked for (2026-12-25, tattoo `8FD8C03B`: seen once, no load came through after it). Restart the
game after a check that named one.

"NOT loaded" is a candidate, not a proof: `07B7F0D7` never reads loaded and is drawn all the same. Look at the tile
before a garment goes into `kGarmentsWithoutModels` (`src/shop/npc_garments.cpp`). Removed once the list is complete.
