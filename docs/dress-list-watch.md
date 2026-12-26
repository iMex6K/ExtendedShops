# Dress list watch (developer research)

Only with `developer=1`. The question: how are the entries of the list laid out that a shop's script hands to
`INVENTORY::_ADD_INVENTORY_ITEM_TO_PED` as its 4th argument? The game puts on what this list names, not what the look
holds by then. In the tattoo studio the list made at a purchase still names the own hair and beard, so they show for
about 0.1 s before the mod's hair look is on (2026-12-26). With the layout known the hair can be changed in the list.

It runs by itself while the hair is tied back. Buy a piercing in the studio, then read `shop.log` for `dev: dress list:`.

- `look L, object ...`: the first 0x40 bytes of the list object; the data pointer is at +0x10, the count at +0x18.
- `its data ...`: the first words of the data.
- `styles in it +OFFSET=KIT ...`: where NPC styles and hairstyles stand in the data.
