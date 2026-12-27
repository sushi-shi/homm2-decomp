# Optional bug fixes

`HOMM2_FIX_BUGS` turns on all the fixes below together. It is off by default, and
then New World keeps these bugs of the original.

Play both versions with copies of the same save to compare them:

```sh
HOMM2_DATA=/path/to/heroes2 nix run .         # the bugs of the original
HOMM2_DATA=/path/to/heroes2 nix run .#fixed   # without them
```

`nix build .#homm2-linux-fixed`, `.#homm2-windows-fixed` and `.#homm2-web-fixed`
build the fixed programs, and `programs.homm2.fixBugs = true` chooses it on
NixOS. With CMake, add `-DHOMM2_FIX_BUGS=ON`. `nix flake check` tests both.

The [engine branch](https://github.com/sushi-shi/homm2-decomp/blob/engine-gold-2.1-buka/docs/optional-fixes.md)
has the same switch and a few fixes more. Those are for places that the port
cannot copy, so here they are [always there](retail-divergences.md).

The file named in a row is the place of the `#if`.

## Adventure map

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Digging without a hero ([ADVMGR.cpp](../src/SOURCE/ADVMGR.cpp)) | Select a town and press D. | The game digs in the middle of the view, for free and as often as you like. An ultimate artifact found that way is lost. | Nothing happens. |
| Radar at the map's right edge ([ADVMGR.cpp](../src/SOURCE/ADVMGR.cpp)) | Look at the radar of a map that has a castle in its first column. | The game looks one square past the end of the row and finds the castle of the next row, so the last square of the row can get the wrong colour. In the last row it reads past the map. | The square beyond the edge is not read. |
| Redrawing the right part of the view ([ADVMGR.cpp](../src/SOURCE/ADVMGR.cpp)) | Stop in `ComboDraw` with a debugger and look at `bComboDraw`. | Only 256 of the 324 marks "draw this square again" are cleared, so the squares at the right edge of the view are always drawn. The picture is the same. | All marks are cleared. |
| Sound of a wagon or lean-to ([EVENTS.cpp](../src/SOURCE/EVENTS.cpp)) | Visit one with a hero. | Plays the sound of gaining experience. | Plays the sound of picking something up. |
| Dwellings of a town without an owner ([GAME.cpp](../src/SOURCE/GAME.cpp)) | Start a map with neutral towns several times and look at the towns. | The game reads the variable before the table of human players. If the last search for a path has finished, the town never gets the extra dwelling. | A neutral town counts as a town without a human player: with one dwelling it gets a second one in three of ten cases. |

## Computer players

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Value of a stack of two ([PHILAI.cpp](../src/SOURCE/PHILAI.cpp)) | Stop in `FightValueOfStack` with a debugger for a stack of two creatures. | Such a stack loses 58 percent of its value, like a single creature. | It loses 40 percent, as the table in the code says. |
| Castle without a hero ([PHILAI.cpp](../src/SOURCE/PHILAI.cpp)) | Let an enemy hero stand near a computer player's castle that has a garrison and no hero. | When the computer player judges the danger, it counts the garrison without the walls and towers. | It counts them too. |

## Battles

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Creatures that look left ([ImageDecode.cpp](../src/BASE/ImageDecode.cpp)) | Attack beside a creature that looks left, or put a dragon at the edge of the battlefield. | A line of one colour or of shadow that crosses the edge of the redrawn rectangle is left out. The background shows through the creature. | The visible part of the line is drawn. |
| Recoloured and rippling creatures ([ICON.cpp](../src/BASE/ICON.cpp)) | Fight beside a petrified creature or a mirror image. | They are drawn whole although only a part of the background was restored. Their shadow gets darker with every picture, and they cover creatures in front of them. | They are drawn inside the restored rectangle, like all the others. |
| Numbers of a stack ([ARMY.cpp](../src/SOURCE/ARMY.cpp)) | Attack with two stacks standing side by side and move the mouse over them. | The digits are drawn past the redrawn rectangle and leave white marks on the creature in front. | The digits stop at the rectangle, like the bar under them. |
| Background after a move ([DRAWING.cpp](../src/SOURCE/DRAWING.cpp)) | Move a stack and follow the edge of the changing area. | The whole picture in memory becomes bare ground, but only one rectangle gets its creatures back. Strips of ground can show until the next full picture. | Only the rectangle is restored. |
| Genies ([ARMY.cpp](../src/SOURCE/ARMY.cpp)) | Let genies halve an enemy stack. | "Genie destroy half the enemy troops!" for one and "Genies destroys" for more. | "Genie destroys" and "Genies destroy". |

## Campaigns

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Changing sides ([Campaign.cpp](../src/SOURCE/Campaign.cpp)) | Change sides in the Succession Wars and look at the next map in a debugger. | Two numbers are swapped, so the mark "this map can be played" lands in unused bytes. | The mark goes to the map. |
| Major Scroll ([X_CAMPGN.cpp](../src/SOURCE/X_CAMPGN.cpp)) | Open a Price of Loyalty campaign map that offers the Major Scroll as a bonus. | The bonus is called "Minor Scroll". | It is called "Major Scroll". |

## Windows, text and mouse

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Text after a hyphen ([FONT.cpp](../src/BASE/FONT.cpp)) | Show a text that starts with a long word with a hyphen in a window that is too narrow for the word. | The text ends at the hyphen. | The rest follows on the next line. |
| First step of a fading window ([WINMGR.cpp](../src/BASE/WINMGR.cpp)) | Watch the first picture of a fade. | It has no delay. | It waits as long as the others. |
| Mouse pointer of a new installation ([configTypes.h](../include/SOURCE/configTypes.h)) | Start the game without `HEROES2.CFG`. | The pointer is black and white. | The pointer is in colour. |
| Black and white pointer ([MOUSEMGR.cpp](../src/BASE/MOUSEMGR.cpp)) | Choose the black and white pointer and move from the map into a battle. | If both pointers have the same number, the old picture stays. | The picture changes. |

## Network

Network games do not work here yet.

| Fix | How to see it | Off | On |
| --- | --- | --- | --- |
| Numbers of received messages ([REMOTE.cpp](../src/SOURCE/REMOTE.cpp)) | Start a second network game without leaving the program. | Only 30 of the 120 bytes are cleared. A message of the new game can be taken for an old one. | All of them are cleared. |
