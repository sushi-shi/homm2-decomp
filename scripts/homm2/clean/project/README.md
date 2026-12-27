# Heroes of Might and Magic II Gold

Heroes of Might and Magic II is a turn-based strategy game by New World Computing
from 1996. This is the C++ source of its Gold edition, which includes the add-on
The Price of Loyalty, and of the scenario editor. It was reconstructed from the
released Windows programs of version 2.1, as Buka published them in Russia in
2003.

With the original compiler, the
[reconstruction](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) is identical to them, byte for byte.
This version of it has real types for the original's numbers and builds with
Clang, in Russian or in English.

**To play the game on Linux, Windows or in the browser, with Buka's or another
release, use [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world).**

You need your own copy of the game for the maps, graphics and sound. The programs
built from this branch need Buka's release.

This branch is generated. To change something, see
[Contributing](#contributing).

## Branches

```text
decomp-pol-2.0 - - - - - - - - - -> decomp-gold-2.1-buka
    |                                   |
    | export                            | export
    v                                   v
source-pol-2.0                      source-gold-2.1-buka (you are here) ------+
    |                                   |                                     |
    | export                            | merge                               | export
    v                                   v                                     v
classic-pol-2.0                     engine-gold-2.1-buka                  classic-gold-2.1-buka
                                        |
                                        | merge
                                        v
source-ironfist <-- - - - - - - - - new-world --- merge --> new-world-ironfist
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over. A dashed arrow shows where a
branch began; nothing is carried along it any more.

| Branch | Contents |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | The reconstruction of Gold 2.1, the version that Buka published in 2003, with its evidence and tools. The game and the scenario editor are identical to the originals. |
| `source-gold-2.1-buka` | The same source without the tools, in Russian and in English. It is the repository's default branch. |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka) | That source with plain integer enums and its text written out in Russian |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | The mod Project Ironfist on that port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist) | The first port of Project Ironfist, kept as it was. `new-world-ironfist` took its place. |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0) | The reconstruction of The Price of Loyalty 2.0 from 1997. The work on Gold 2.1 began with it. |
| [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0) | The same source without the tools |
| [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0) | That source with plain integer enums |

A change starts on the branch that owns it and follows the solid arrows from there.
[How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/SOURCE](src/SOURCE) | The game: adventure map, towns, combat, computer players, campaigns, network play |
| [src/BASE](src/BASE) | The library under it: windows, sprites, fonts, archives, sound, mouse and keyboard |
| [src/EDITOR](src/EDITOR) | The scenario editor |
| [include](include) | Headers, in the same three folders |
| [locales](locales) | The text: [English](locales/messages.def) and [Russian](locales/ru.po) |
| [vendor](vendor) | Headers of the sound and movie libraries |
| [imports](imports) | The names that their DLLs export |

The names of most functions are the original ones. Most names of members,
parameters, local variables and files are not known, so they are ours.

In the source, a text is an ID such as `localization::Tr("resource.gold.insufficient")`.
The build puts the words of the chosen language there.

- [What changed since The Price of Loyalty 2.0](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/versions/gold-2.1-buka.md)
- [The scenario editor](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/editor.md)
- [The format of the sprites](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/icon-format.md)

## Build

On Linux with [Nix](https://nixos.org/download), in a clone of this repository:

| Command | Result |
| --- | --- |
| `nix build .#all` | Both programs in Russian |
| `nix build .#all-en` | Both programs in English |
| `nix build` | The game in Russian. `.#game-en` is the English one. |
| `nix build .#editor` | The scenario editor in Russian. `.#editor-en` is the English one. |

The programs, `HMM2PL.exe` and `EDT2PL.exe`, are in `result`. They do not have
the original icon. The language is only that of the program's own text: maps,
pictures and movies stay as they are in your game.

If Nix says that `nix-command` or `flakes` is disabled, add
`--extra-experimental-features 'nix-command flakes'` after `nix`.

## Run

Copy the programs and `run-game.sh` to your installed game, the folder with
`DATA`, `MAPS` and the DLLs, and start one of them there:

```sh
cp result/HMM2PL.exe result/EDT2PL.exe result/run-game.sh /path/to/installed/game/
cd /path/to/installed/game
./run-game.sh            # the game
./run-game.sh --editor   # the scenario editor
```

`run-game.sh` needs Wine. It makes the folder `.wineprefix` beside the game and
writes there what the installer of the original puts in the registry. The
original looks for its CD, so the game folder also becomes the CD drive. Set
`HOMM2_WINEPREFIX` to use another folder.

## Build without Nix

You need Python 3, Ninja, Clang with C++20, LLD, the LLVM tools `llvm-dlltool`
and `llvm-windres`, and a 32-bit MinGW toolchain. `nix develop` opens a shell
that has all of this.

```sh
python3 build.py                     # the game, in Russian
python3 build.py --en                # in English
python3 build.py --target editor     # the scenario editor
python3 build.py --en --target all   # both programs
```

The programs are written to `build/ru` or `build/en`. `-j N` limits the number
of parallel jobs, and `-v` shows the commands.

### Visual Studio

Open [vs/Heroes2.sln](vs/Heroes2.sln) in Visual Studio 2022 or newer with
**Desktop development with C++**. Choose **ru** or **en** and build the game,
the editor or both. The solution runs the build above in WSL 2, so install Nix
with flakes in your default x86-64 distribution and check that
`bash -lc "nix --version"` works there. Clone with LF line endings:

```sh
git -c core.autocrlf=false clone --branch source-gold-2.1-buka https://github.com/sushi-shi/homm2-decomp
```

## Contributing

Changes made here are overwritten by the next export. Choose the branch
that fits:

| Branch | What to send there |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | Corrections to this source, its names and its texts |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
