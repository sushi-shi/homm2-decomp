# What always differs from the original

The bugs of the original that a player can do without are
[optional fixes](optional-fixes.md). They are off by default, and then the game
behaves like the original.

This page lists what differs with both settings. It compares New World with
Heroes II Gold 2.1 in Buka's version. For the differences between the original
versions see [version-differences.md](version-differences.md).

What the mod itself changes is in [ironfist-architecture.md](ironfist-architecture.md).

A change that alters what the original does updates one of the two pages in the
same commit:

- a bug that the game can live with goes behind `HOMM2_FIX_BUGS` and into
  [optional-fixes.md](optional-fixes.md);
- something the port cannot run without goes into the first table here, with
  the reason;
- a new or replaced part goes into the sections below.

## What the port cannot run without

In these places the original reads or writes memory that belongs to something
else, stops for ever, or trusts a broken file. There is no result to repeat, or
the result here is the same as the usual one of the original.

| Behavior | Original | Here | Why |
| --- | --- | --- | --- |
| Obstacles of a battle | One roll in 33 takes an entry after the end of the table. That entry is 0, so the game rolls again. | Rolls again, with the same random numbers. | Outside the table |
| Marks for redrawing at the left edge of the map view | Monsters, boats and heroes there also mark a column that does not exist. | That mark is left out. The picture is the same. | Outside the table |
| Cold Ray and Disrupting Ray at a target one step away | Draws picture −1, which is whatever lies before the picture in memory. | Draws the first picture. | Outside the picture |
| Red bolts with a colour of 128 or more | Looked up before the table. No spell uses them. | Looked up in the table. | Outside the table |
| Teleport and Disrupting Ray at the top of the screen | Some rows are marked before the start of the list of rows. | Those rows are left out. | Outside the list |
| Choosing who controls the map in a network game | When the current player has been beaten, the search can look at the same player for ever. If nobody is found, the game reads before the table. | The search goes on. If nobody is found, this computer has no control. | Stops for ever |
| Width of a text with a line break | Never returns. The game does not ask for it. | The width of the first line | Stops for ever |
| Computer player and Dimension Door | Looks at a square beside the map before it checks that there is one. | Checks first. | Outside the map |
| Computer player and special directions | The order to move is given without saying whether to stop on the way. | Says that it stops after one step. | Not initialized |
| Maps without obelisks | Divides by the number of obelisks. | The whole puzzle is shown, and an obelisk has no value for a computer player. | Division by zero |
| Removing a hero or a town that no player has | Shifts the list of the player from entry −1. | Nothing is removed. | Outside the list |
| Creatures or towns of a kind that does not exist | Uses a creature type that was never set. | Not used. | Not initialized |
| Spells without a hero or a target | Crashes. It happens only with damaged network data. | The spell is not cast. | Crash |
| Trading Post with one resource chosen | Reads the price before the table. It is not shown. | No price | Outside the table |
| Campaign track, last point | Reads the state of a map after the last one. The point is drawn the same. | Not read. | Outside the table |
| Campaign without a hero to take along | Takes the memory before the first hero. | Nobody is taken along. | Outside the table |
| Texts of a map, a town or a sign that contain `%` | Printed as a format, which can crash. | Printed as they are. | Crash |
| Long file names in the file windows | Written past the end of their fields. | Cut to the field. | Outside the field |
| High scores | Each of the ten entries is read with the size of the whole table. "(Cheater)" is added to a text that was never set. | Each entry is read with its own size. | Outside the table |
| Files that are damaged or cut off | Used as they are: maps, saved games, sprites, pictures and archives. | The game says so and stops loading. [Maps](map-record-validation.md), [pictures](raster-validation.md), [sprites](image-validation.md) | Outside the data |
| Saving | Empties the old file first. If saving fails, both are gone. | Writes a new file and then replaces the old one. [How](save-transactions.md) | The browser and other systems can stop in between |
| Changes of a save sent to another player | The end has the length of the end of the old save, so it can be missing. | The length of the new save | Damaged saves are refused (see above) |
| Network messages longer than 255 bytes | The length is cut, the rest is sent. | Not sent. | Outside the message |
| Clock | Waiting can end early or never when the clock passes 24.8 days. | The clock starts with the program, and comparisons also work after that. | Another clock |
| Windows that are closed and memory that is freed | Freed in a way that C++ does not define. | Freed the way it was reserved. | Not defined |
| Single bits in lists | Four bytes are read and written for one bit. | One byte. The result is the same. | Outside the list |

## Text

New World keeps texts in UTF-8 and chooses plural forms by the rules of the
language, so some messages are worded differently.

| Message | Original | Here |
| --- | --- | --- |
| Damage in a battle | "The Archers do 12 damage. 1 goblin perishes.", also for a single archer | "Archers do 12 damage. 1 Goblin perishes.", "Archer does 12 damage." |
| A stack resists a spell | "The troop of Goblins resists the spell!" | "The Goblins resist the spell!" |
| Necromancy with one skeleton | "raise one of the enemy's dead" | "raise 1 of the enemy's dead" |
| Ballista with the strength of one archer | "1 Archers" | "1 Archer" |
| Words that are too long for a line | Split at a vowel or a double consonant, or drawn past the edge | Also split between any two letters when nothing else fits |
| Answer to a sphinx | The first four letters count, in Latin or Cyrillic. | The same, in any alphabet |

The Russian text has more differences of this kind, and it is not complete:
several hundred texts, such as the names and descriptions of spells and
artifacts, are still in English.

## Screen

| Behavior | Original | Here |
| --- | --- | --- |
| F4 | Switches between the full screen and a window. | The same, without changing the desktop's resolution. Shift+F4 changes the scaling and Ctrl+F4 the VSync. [More](porting.md#display-controls) |
| F1 | Leaves the full screen and opens the Windows help. | Stays in the full screen. |
| Colours that move, such as water | On a desktop with more than 256 colours every 500 ms, and not while a hero moves. In the full screen every 200 ms. | Every 200 ms |

## Known mistakes

These differences are not meant. They were found by comparing the code, and most
of them have not been seen in play yet:

- Russian names are cut to the size of the original's fields, which hold half as
  many Cyrillic letters in UTF-8: "Лорд Килбурн" becomes "Лорд К". The same
  happens to some other short Russian texts, and to what a player types.
- Russian passwords with seven or more letters do not fit into the window of a
  barrier.
- Numbers with many digits are cut: armies of 10,000 and more in some windows,
  and gold with eight digits.
- Closing the window ends the game without asking.
- The random numbers come from the system's own generator, so the same saved game
  can offer other skills at a new level and another puzzle. They start from the
  milliseconds since the program started, which are few.
- Modem and direct connection can still be chosen but do nothing.
- Fading of the music, the loudness of movies and the time of the spoken texts
  differ. When the first movie of the introduction is missing, the others are
  skipped too.

## Replaced parts

### Installed media

The portable startup no longer checks a CD-drive status or requires the obsolete
`Tracks2/02-AudioTrack 02.ogg` marker. The resource manager checks the required
installed AGG archives, music is read from `MUSIC`, and movies use the installed
`HEROES2/ANIM` and `DATA` directories. Missing optional music does not prevent
startup. CD-dependent host/single-player menu restrictions, disc-insertion
messages, unused drive-path globals and registry-forwarding wrappers are
removed. The portable tree contains no floppy-drive implementation.

### Numbered music

Portable playback resolves numbered music through the audio backend for both
legacy music-source settings. The old MIDI-only availability mask does not
describe the installed Ogg tracks and is no longer applied to their playback.

### Network-save compression

Retail uses the recovered legacy Bzip codec through temporary files and exposes
its implementation globally. `new-world` instead uses libbz2 1.0.x in memory
through the small `compression::Bzip2*` interface. Callers provide explicit
source and destination capacities, compression uses the documented worst-case
bound, and failures do not continue with an indeterminate length.

The resulting compressed stream is a standard bzip2 stream and is not promised
to be wire-compatible with the retail network-save protocol. Network transports
are not currently supported by the portable platform. The exact reconstruction
and generated retail-source branches retain the original codec and format.

### CD-ROM detection

Retail looked for the expansion archive in the installation, then for the CD by
opening `\Tracks2\02-AudioTrack 02.ogg` on each CD drive; without that file it
disabled sound, movies, the campaigns and multiplayer. The Buka disc layout
leaked into `new-world` as a startup requirement: an installation without a
`Tracks2` folder, such as GOG's or one copied from an English disc, stopped with
"Unable to find the Heroes II data files" even though both archives were there.

`new-world` treats the installation as the CD. Startup requires only
`DATA\HEROES2X.AGG`. Music is optional and looked up per track in
`MUSIC\NN-AudioTrack NN.ogg`, `MUSIC\TrackNN.ogg` (GOG) and
`TRACKS2\NN-AudioTrack NN.ogg` (the Buka disc). A movie missing from
`HEROES2\ANIM` is logged and skipped instead of ending the game with "Unable to
open animation file".

## Source structure

The eleven ICN drawing entry points share a bounded colour/mask decoder.
Sheared rows retain retail's previous-row displacement; mirrored clipping
follows [`HOMM2_FIX_BUGS`](optional-fixes.md). The 13-byte frame wire record uses
the complete kind byte, including the mask tag 32, and the drawing path reads
its little-endian fields explicitly. Payload length belongs to the runtime
icon object rather than being discarded after loading.

The exact Gold/Buka reconstruction retains a few source shapes solely because
they reproduce the Visual C++ 6 executable: redundant labels, explicit Boolean
materialization, and casts at boundaries whose underlying retail value is an
integer. `new-world` does not preserve those compiler-sensitive spellings when the
same behavior has a clearer portable representation.

In particular, the castle dialog's selection value can hold either a
`BuildingSlotType` value or a UI control identifier. `new-world` models that mixed
discriminant as an integer and converts to `BuildingSlotType` only when entering
a building API. The overview return path also tests its occupied-town pointer
with `!= nullptr`; the exact branch retains the retail pointer-to-integer truth
expression because the clearer spelling changes VC6 code generation. Redundant
jumps with one natural structured successor are also
expressed as fallthrough, loop exit, or ordinary conditional flow. Jumps that
still represent a real shared tail, cleanup path, retry loop, or multi-loop exit
remain explicit.

Retail also reaches a few logically distinct palette and campaign-name tables
through their linker-defined adjacency. `new-world` names those tables explicitly,
preserving the selected values without relying on out-of-bounds pointer or
array arithmetic. Dim-palette selection indexes the set and level separately;
it does not reach other levels by indexing beyond the first 256-color subarray.
Repeated UI formatting tails in adventure quick info, radar,
Visions, and the town screen are represented by local helpers or an explicit
outcome selection instead of cross-case jumps.

Numeric enum construction is also explicit on `new-world`. Public domains cross
integer storage through the named `FromCode` and `FromOrdinal` entry points in
`EnumCode.h`; private protocol enums keep an equivalent decoder next to their
definition. Packed enum storage exposes an already-typed `enum_value()` instead
of re-decoding it. A source-policy test rejects direct numeric enum casts and
bypasses of the shared low-level conversion.

The Overview's dynamic widget tables use their existing 70-slot row types on
`new-world`, with direct `[row][slot]` access and declarations in `Overview.h`.
Initialization, replacement and cleanup still use four rows; the original
11200-byte allocations and allocation/free pairing are unchanged. This is a
source-ownership improvement, not a claim of an original-game defect. The
corresponding decomp experiment changed VC6's stride calculation
from multiply-by-70 plus scaled LEA to multiply-by-280 plus ADD, so it was not
retained on the matching branch. `overview_rows` checks every slot of both row
types and their declared global pointer types without depending on a display.

A review of the inherited cast and pointer findings left `new-world` with direct
indexing for flat AI arrays and without redundant destination-type casts;
numeric/API conversions, including every narrowing conversion, remain
explicit. Palette byte access uses an unsigned object-representation
view where the algorithm requires unsigned channels; the signed brighten path
is unchanged.

Save-event prefixes are encoded as actual four-byte records containing the
count and first index, instead of copying across the two-byte count's boundary.
The repeated first index (including when count is zero) and runtime field layout
are preserved. Legacy packet buffers have real header/payload owners, and queued
message/payload representations are copied into live objects instead of accessed
through struct overlays. This models ownership; it does not establish that
every malformed network command is safe or make portable multiplayer supported.

Runtime manager, widget, resource, audio playback and combat objects also use
natural alignment. Their pointers, messages and numeric members are passed by
reference in portable C++; retaining byte packing made input initialization and
music playback undefined. Packed map cells, resource headers and configuration
records retain their file layouts. The `runtime_alignment` check rejects
misaligned manager messages, music state and resource pointers at compile time.

Fields of the packed save records can sit at any offset. The typed enum and
code wrappers (`H2EnumStorage`, `H2OpenCodeStorage`) and `fullMap`, which lives
inside the packed `game` record, are therefore packed themselves, so member
calls on them stay defined. The `packed_records` check runs the map's save and
load code and a field wrapper at their unaligned offsets in `game`, so the
sanitized build would report a misaligned access there. On `new-world-ironfist`, the
session snapshot and the XML codec copy record fields as bytes instead of
binding references to them; the sanitized check runs the engine tests that
save, load and restore those records.
