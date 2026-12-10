# ExtendedShops (AllStyles) 🚧 WIP

> ⚠️ **Work in Progress.** Dieser Mod ist experimentell und wird aktiv weiterentwickelt. Rechne mit Fehlern,
> fehlenden Styles und gelegentlichen Abstürzen. **Mach vor dem Testen ein Backup deiner Spielstände.**
>
> ⚠️ **Work in progress.** Experimental and under active development. Expect bugs, missing styles and the
> occasional crash. **Back up your saves before testing.** (English summary below.)

Ein Plugin für den **VISE-Loader** (Vice Script Engine), das in GTA VI in jedem Barbershop, Friseursalon und
Tattoostudio alle Frisuren, Bärte, Haarfarben, Tattoos, Piercings, Nägel und Grillz anbietet, auch solche, die das
Spiel sonst sperrt oder nur NPCs gibt.

Aktueller Stand: **0.9.3** · Spielversion **1.0.2.1** · getestet mit **VISE 0.3.2**

## Screenshots

| | |
|---|---|
| ![NPC-Frisur im Salon unter „Special“](docs/screenshots/shop-3.jpg) | ![Weitere NPC-Frisur unter „Special“](docs/screenshots/shop-4.jpg) |
| NPC-Frisuren im Salon unter „Special“ | Liste mit über 200 Frisuren statt der üblichen Auswahl |
| ![Salon-Menü](docs/screenshots/shop-2.jpg) | ![Rückentattoo im Tattoostudio](docs/screenshots/shop-1.jpg) |
| Lucia im Salon mit NPC-Frisur | Tattoostudio mit erweiterter „Signature“-Liste |

## Features

- **Gesperrte Styles freischalten**: Styles, die ein Magazin, ein Story-Kapitel oder eine Edition brauchen, sind
  sofort kaufbar.
- **Ganze Shop-Listen**: jeder Shop zeigt alle Einträge, die seine Listen kennen, nicht nur die üblichen.
- **NPC-Styles im Shop**: Styles, die es im Spiel nur an NPCs gibt (Frisuren, Bärte, Tattoos, Make-up, Brauen,
  Nägel, Grillz, Haarfarben), erscheinen als zusätzliche Einträge. NPC-Frisuren stehen beim Barber unter
  „Special“, der Rest neben Einträgen derselben Art.
- **Gesichtstattoos der Gangs**: neun unsichtbare NPCs werden unter dem Spieler gespawnt, damit das Spiel die
  30 Gesichtstattoos lädt. Sie erscheinen dann im Tattoostudio unter „Signature“.
- **NPC-Piercings** in den Piercing-Bereichen der Tattoostudios.
- **Gekaufte NPC-Styles bleiben**: der Mod legt für jeden NPC-Style eine Kopie eines echten Items derselben Art an,
  damit das Spiel ihn wie einen gekauften Style behandelt.
- **Hot Reload**: `AllStyles_core.dll` kann bei laufendem Spiel ausgetauscht werden, der kleine Loader lädt die neue
  Version automatisch.
- **Menü**: Schalter im VISE-Menü (**F4** → *Extensions & Custom Menus* → *AllStyles*).
- *(Experiment)* Jasons Styles in Lucias Shops und umgekehrt.

## Installation

Voraussetzung: GTA VI 1.0.2.1 mit funktionierendem **VISE-Loader** (≥ 0.3.1, empfohlen 0.3.2) inkl. dem Plugin
`vise-menu.asi` (für das F4-Menü).

1. Die fertigen Dateien von der [Releases-Seite](../../releases) laden:
   `AllStyles.asi` und `AllStyles_core.dll`.
2. In den VISE-Ordner `bin\` deines Spiels kopieren:

   ```
   bin\
   └─ plugins\
      ├─ AllStyles.asi            ← kleiner Loader (wird von VISE geladen)
      └─ AllStyles\
         └─ AllStyles_core.dll    ← der eigentliche Mod
   ```

3. Spiel starten. Beim ersten Start legt der Mod `plugins\AllStyles\AllStyles.ini` an.
4. Ins Spiel laden, **F4** drücken → *Extensions & Custom Menus* → *AllStyles* und dort die Schalter nach Wunsch
   setzen.
5. Einen Barber oder ein Tattoostudio besuchen. Die zusätzlichen Listen werden etwa 30 Sekunden nach dem Laden
   aufgebaut. Wenn ein Shop zu früh geöffnet wurde, einfach schließen und neu öffnen.

**Update:** neue `AllStyles_core.dll` über die alte kopieren, das geht auch bei laufendem Spiel. Änderungen an den
Item-Tabellen (neue NPC-Styles, Vorlagen) wirken aber erst nach einem Neustart des Spiels.

**Deinstallation:** `plugins\AllStyles.asi` und den Ordner `plugins\AllStyles\` löschen.

### Dateien im Ordner `plugins\AllStyles\`

| Datei | Zweck |
|---|---|
| `AllStyles.ini` | Einstellungen (wird beim Spielstart gelesen) |
| `AllStyles.log` / `AllStyles.previous.log` | Log der aktuellen und der letzten Sitzung, bei Fehlern bitte mitschicken |
| `AllStyles_templates.txt` | vom Mod geschrieben: welche Vorlage jeder gekaufte NPC-Style nutzt |
| `live\` | Arbeitskopie der Core-DLL (Hot Reload), kann ignoriert werden |

### Einstellungen (`AllStyles.ini`)

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `enabled` | 1 | 0 schaltet den ganzen Mod aus |
| `unlock_locked_styles` | 1 | Magazin-/Story-/Editions-Styles kaufbar |
| `whole_shop_lists` | 1 | jeder Shop zeigt alle Items seiner Listen |
| `cross_character` | 0 | *Experiment*: Styles des anderen Charakters (viele sehen falsch aus) |
| `npc_hair` | 1 | NPC-Styles als zusätzliche Shop-Einträge |
| `keep_npc_hair` | 1 | eine gewählte NPC-Frisur bleibt sitzen |
| `book_npc_hair` | 1 | gekaufte NPC-Styles im Inventar verbuchen |
| `force_npc_purchase` | 0 | *Experiment, kann abstürzen*: Kaufprüfung auch für NPC-Styles durchlassen |
| `face_tattoo_npcs` | 1 | unsichtbare NPCs für die Gesichtstattoos spawnen |
| `groups` | alle | welche Arten geöffnet werden: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

## Bekannte Einschränkungen

- **Die meisten NPC-Frisuren sind keine echten Items.** Das Spiel hat für sie keinen Shop-Eintrag, der Mod hängt
  Kopien echter Items an. Nicht jede NPC-Frisur passt auf den Spielercharakter (schwebende oder abgeschnittene
  Haare kommen vor).
- **Speichern/Laden von NPC-Styles wird noch repariert.** Gekaufte NPC-Frisuren, -Bärte und -Gesichtstattoos können
  nach dem Laden eines Spielstands wieder fehlen.
- **NPC-Bärte** werden in den Barber-Listen teils noch ausgeblendet, nur die Bartfarben erscheinen zuverlässig.
- **Brauen und Make-up** von NPCs haben keine echten Items im Spiel und können daher nicht gekauft werden.
- **Gestreamte Inhalte schwanken**: welche NPC-Styles verfügbar sind, hängt davon ab, was das Spiel in der Sitzung
  geladen hat.
- Die neun unsichtbaren Gesichtstattoo-NPCs existieren die ganze Sitzung. Bei Problemen mit Missionen
  `face_tattoo_npcs=0` setzen.
- Nur für Spielversion **1.0.2.1**: der Mod nutzt feste Adressen im Spiel und funktioniert mit anderen Versionen
  nicht.

## Selbst bauen

Mit MinGW-w64 unter Linux, WSL oder MSYS2:

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh
```

Ergebnis: `build/AllStyles.asi` (Loader) und `build/AllStyles_core.dll` (Mod).

Die Skripte in `tools/` erzeugen die Tabellen in `src/*.hpp` aus Spieldaten-Dumps. Diese Dumps (und die Spieldaten
selbst) sind nicht im Repository enthalten. Für einen normalen Build werden sie nicht gebraucht, die erzeugten
Header sind eingecheckt.

| Ordner | Inhalt |
|---|---|
| `src/` | der Mod (Hooks, Regeln, virtuelle Items, Menü) |
| `loader/` | kleiner VISE-Plugin-Loader für Hot Reload |
| `tools/` | Generator-Skripte (Python) für die Style-Tabellen |
| `research/` | Forschungscode, nicht im Build |
| `third_party/` | MinHook und VISE-SDK-Header |

## Drittanbieter

- [MinHook](https://github.com/TsudaKageyu/minhook): BSD-2-Clause, siehe `third_party/minhook/LICENSE.txt`
- [VISE](https://github.com/letilav0/VISE) SDK-Header: MIT, siehe `third_party/vise/LICENSE`. Die Methode zum
  Spawnen der unsichtbaren NPCs folgt dem Weg aus VISEs `vise-menu`.

---

## English summary

**ExtendedShops (AllStyles)** is a work-in-progress VISE plugin for GTA VI (build 1.0.2.1) that opens every
hairstyle, beard, hair colour, tattoo, piercing, nail and grillz style in every barber, salon and tattoo studio,
including locked styles and styles otherwise only worn by NPCs (incl. the 30 gang face tattoos).

**Install:** download `AllStyles.asi` and `AllStyles_core.dll` from [Releases](../../releases), put
`AllStyles.asi` in `bin\plugins\` and `AllStyles_core.dll` in `bin\plugins\AllStyles\`. Requires the VISE loader
(0.3.2 recommended) with `vise-menu`. Toggles are in **F4** → *Extensions & Custom Menus* → *AllStyles* and in
`plugins\AllStyles\AllStyles.ini`.

**Known limitations:** most NPC hairstyles aren't real purchasable items (the mod clones real items for them, and
some don't fit the player model); bought NPC styles may be lost after loading a save (being fixed); NPC beards are
partly still hidden; NPC brows/make-up can't be bought; only works on game build 1.0.2.1.

**Build:** `./build.sh` with MinGW-w64.
