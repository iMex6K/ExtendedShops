# Shop state watch (developer research)

Only with `developer=1`. The question: can the menu's focused tile tell that a shop is open? The mod guesses it from the
last preview (8 s, `shop_menu_open`; 15 min for the purchase guard) and from the shop's own ped being gone. Who stands on
one tile for longer than 8 s counts as gone, though the menu is open.

It runs by itself. Each change writes one line `dev: shop state: ...` to `shop.log`: the two guesses, the focus, how long
the state before held and how long ago the last preview was. Visit a barber, a tattoo studio, a nail salon, a rack and
the wardrobe, stay on one tile for 15 s in each, change tabs, buy one thing, then leave.

- The focus is there from the first tile to the close, with gaps of a few frames at a tab change: one state made of it
  can take the place of the guesses.
- The focus is gone for longer while the menu is open (a purchase, the wardrobe): those moments need their own sign, the
  lines tell which.

Goes once `shop_menu_open` is built on the answer.
