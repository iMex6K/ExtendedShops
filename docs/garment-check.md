# Garment check (developer tool)

Which NPC garments of the clothing racks does the game never load? Walking every rack tile by tile takes hours, and
some racks were never reached by a self-test. The check loads each garment's look the way a rack tile does, on nobody,
eight at a time, and names those that did not load within 12 seconds.

Only with `developer=1`. Drop an empty file `garment_check.request` beside `ExtendedShops.ini` while in the world, no
shop menu open; within two seconds it is read and deleted. It goes over the garments of the played lead's body, so once
as Jason and once as Lucia covers all of them. Lines in the dev log:

```
dev: garment check: 1800 garments of the male body to load
dev: garment check: 052AE6B1 NOT loaded: kit in the store, holder BC297A62B8001BAC
dev: garment check: done: 1790 loaded, 10 not
```

"NOT loaded" is a candidate, not a proof: `07B7F0D7` never reads loaded and is drawn all the same. Look at the tile
before a garment goes into `kGarmentsWithoutModels` (`src/shop/npc_garments.cpp`). Removed once the list is complete.
