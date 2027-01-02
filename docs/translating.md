# Translating ExtendedShops

The mod's menu, messages, panels, the names of its shop tabs and tiles and those of the NPC styles and NPC clothing can
be shown in any language. Each language
is one file, `languages/<code>.po`; the English text itself is the key, so a text without a translation simply stays
English. You need no programming, only a text editor, or better [Poedit](https://poedit.net) (free).

## Make a translation

1. In the game open the mod's menu, **Settings > Translate the mod yourself**. The mod puts `ExtendedShops.pot` (every
   text, without translations) into `plugins\ExtendedShops\languages\` and opens that folder. If you play in a language
   the mod already has, its `.po` file is there too: change that one instead.
2. Open the `.pot` in Poedit, choose **Create new translation** and your language, and save the file into the same
   folder under the language's short code: `fr.po`, `es.po`, `pl.po`, `pt_BR.po`.
   In a text editor: copy the file under that name and fill in the `msgstr ""` lines.
3. In the header set `X-Language-Name` to the language's own name, for example `Français`. That is what the menu shows
   (Poedit: **Translation > Properties > Extra headers**; in a text editor the line is at the top of the file).
4. Choose your language in **Settings > Language**. While the menu is open, every save of the file shows in the game
   within two seconds. The names in the shops follow at the next game start.
   In a language with letters of its own (Chinese, Russian ...) the shop names show only while the game is set to
   that language too: its font has no others.

You don't have to finish it: what is empty stays English.

## What to watch for

- **Names in braces** such as `{count}` or `{name}` are filled in by the mod. Keep them exactly as they are; you may move
  them within the sentence. A text whose braces differ from the English one stays English, and the menu says how many
  there are; `ExtendedShops.log` lists them.
- **Length**: keep to about the length of the English text. Page names, tabs, buttons and the words in the bottom row
  have little room, the four presets on Start two lines. Longer text gets smaller, wraps or ends in "…".
- **Upper case** is made by the mod where it needs it. Write words as in a sentence.
- **`\n`** is a line break, `\"` a quotation mark, `\\` a backslash. Keep them.
- **Where a text is used** is in the line above it (`#: src/plugin/plugin_menu.cpp`). One text can be in several places.
- **Item names** are put together from two texts: who wears the item in the game (`Bank`, `Raul's`) and what it is
  (`Aviator Glasses`). The line above a text says which part it is (`item name: wearer` or `item name: item`).
  `{wearer} {item}` sets their order: `{item} de {wearer}`, or `{item} ({wearer})` as in German. Translate that one
  first. A name of two parts stays English as a whole until both parts and the order are translated, so no name is half
  and half. Give different items different names: their numbers ("T-Shirt 3") are the same in every language.
- Names of buttons, files and ini keys (`LB`, `R3`, `ExtendedShops.ini`) stay as they are.

## Send it in

- With GitHub: put the file into `languages/`, and open a pull request to the `dev` branch.
- Without: attach the file (zipped, GitHub takes no `.po`) to a
  [feature request](https://github.com/iMex6K/ExtendedShops/issues/new?template=feature_request.yml).

It then becomes part of the mod and everybody can choose it. By sending it in you agree to the
[licence of contributions](../.github/CONTRIBUTING.md#licence-of-contributions). Please send only your own work, no text
of a translation service or project whose terms forbid that. The next versions bring new texts: they stay English until
someone translates them.

## What stays English

The names of the mod's own grillz colors, logs and the details of the install check, developer tools, the Setup, the uninstaller and the converter's window.

## For the code

- Every text a player sees goes through `game/language.hpp`: `tr("...")`, with values
  `tr("Loaded {count} styles", {{"count", n}})`, `tr_wide("...")` in drawing code, `tr_later("...")` in constant tables
  (translated with `tr` where it is shown). Whole sentences, never glued from parts. Each text needs its own `tr`:
  `on ? tr("On") : tr("Off")`, not `tr(on ? "On" : "Off")`. Log lines are not translated.
- `tr_in_game("...")` for what the game itself draws (tabs, tiles): its font has only the letters of the language the
  game is set to, so a language in other letters than Latin shows there only when the game is set to it too.
- The parts of the item names come from `tools/item_names/*.tsv` and `tools/gen_item_names.py`
  (`src/generated/item_names.hpp`); `shop/item_names.cpp` puts them together. A test wants each of them in German,
  and no two items with the same German name.
- After a change of texts run `tools/update_languages.py` (needs GNU gettext). It collects the texts into
  `languages/ExtendedShops.pot`, brings every `.po` up to date and builds them into the mod
  (`src/generated/language_files.cpp`). A changed English text is marked `fuzzy` in the languages and shows English
  until it is checked. `--check` changes nothing; the CI runs it.
- A new language needs only its file in `languages/` and one run of the script.
