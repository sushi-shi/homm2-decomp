# Heroes of Might and Magic II — Gold 2.1 (Buka), engine branch

The C++ source of the Buka release of Heroes of Might and Magic II Gold 2.1
(`HMM2PL.exe`, Windows) and its scenario editor (`EDT2PL.exe`), improved by hand
in small steps. The game plays the same as the original and uses the same maps
and saved games. It is still a 32-bit Windows program, built with Clang and
MinGW. The native port to Linux, Windows and the browser is
[`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world).

The text lives in a catalog: `locales/messages.def` (English) and `locales/ru.po`
(the retail Russian). Building selects one of them.

## Branches

```text
decomp-gold-2.1-buka
    | export
    v
source-gold-2.1-buka
    | merge
    v
engine-gold-2.1-buka (you are here)
    | merge
    v
new-world
    | merge
    v
new-world-ironfist
```

| Branch | Contents |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka#branches) | The reconstruction of the Gold 2.1 (Buka) game and scenario editor, byte-identical, with its evidence and tools |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka#branches) | The same source without the tools, in English and Russian. Generated from the branch above. |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka#branches) | Small C++ improvements. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world#branches) | Large refactors and the native port: Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist#branches) | Project Ironfist on the native port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist#branches) | The first port of Project Ironfist, replaced by the branch above |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0#branches), [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0#branches) | The reconstruction of Price of Loyalty 2.0 (1997) and the source generated from it |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka#branches), [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0#branches) | Copies of the two sources for reading, with plain integer enums. The Gold one has its text in Russian. |

A change starts on the branch that owns it and reaches the ones below it in
this order. [How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Build and play

On x86-64 Linux with Nix flakes enabled, from this directory, with your copy of
the Buka game (an installed game folder with its original `DATA`, `MAPS`, music
and video files):

```sh
nix build                  # Russian (default)
nix build .#game-en        # English instead
cp result/HMM2PL.exe result/run-game.sh /path/to/buka-installation/
cd /path/to/buka-installation
./run-game.sh
```

`nix build` builds `result/HMM2PL.exe`; `run-game.sh` runs it under Wine with a
prefix in `.wineprefix` beside the game (`HOMM2_WINEPREFIX` chooses another).
No retail assets are stored in this repository.

## Scenario editor

```sh
nix build .#editor         # Russian (default)
nix build .#editor-en      # English instead
cp result/EDT2PL.exe result/run-game.sh /path/to/buka-installation/
cd /path/to/buka-installation
./run-game.sh --editor
```

`nix build .#editor` builds `result/EDT2PL.exe` (`.#all` builds both
programs), and `run-game.sh --editor` runs it with the same Wine prefix, CD
drive and registry key as the game. The editor needs the same installation:
it opens `DATA/HEROES2.AGG` and `DATA/HEROES2X.AGG` from the game folder,
checks for the CD as the game does, reads the game's registry key and loads
and saves maps in the game's `MAPS` folder. It takes the same options as the
game's runner.

## Visual Studio

Open [vs/Heroes2.sln](vs/Heroes2.sln) in Visual Studio 2022 or newer
with **Desktop development with C++** installed. The Makefile projects run
the Windows build in the default x86-64 WSL 2 distribution. Install Nix
with flakes enabled there and check that `bash -lc "nix --version"` works.
Keep LF line endings when cloning on Windows (`git -c core.autocrlf=false clone ...`).

Select **en** or **ru** (Win32). Build the game or scenario editor
individually, or build the solution for both. Clang and MinGW write
`HMM2PL.exe` and `EDT2PL.exe` in `build/<language>/`.
Edit the original `src/` and `include/` files in Solution Explorer. The build
regenerates localized copies. See the run instructions above for game data
and runtime dependencies.

## Build

On x86-64 Linux with Nix flakes enabled, from this directory:

```sh
nix develop -c python3 build.py --ru                   # Russian (default)
nix develop -c python3 build.py --en                   # English
nix develop -c python3 build.py --target editor        # the scenario editor
nix develop -c python3 build.py --en --target all      # both programs
```

This writes `build/ru/HMM2PL.exe` or `build/en/HMM2PL.exe`, each locale with its
own objects, and with `--target editor` (or `all`) `build/<locale>/EDT2PL.exe`.
The flake supplies Clang, LLD, LLVM's dlltool and resource compiler, Ninja and
a 32-bit MinGW toolchain. `-j N` and `-v` select parallel jobs and verbose
commands; Ninja directly also works (`ninja game`, `ninja editor` or
`ninja all`, with `-f build-en.ninja` for English). The editor reuses the
game's `BASE` sources and its `kbwin`, `REQUEST` and `wingraph` sources,
compiled a second time with `HOMM2_EDITOR` defined; `src/EDITOR/` holds the
editor's own units. `src/SOURCE/HMM2PL.rc` and `src/EDITOR/EDT2PL.rc` hold
each program's menus, About box and version resources (in Russian, as retail,
for both languages). Neither program includes the retail icon.

The source keeps every piece of game text as `localization::Tr("semantic.id")`.
The build resolves each ID to the selected language as literal Windows-1251
bytes in a copy of the sources under `build/<locale>/localized/`; nothing is
looked up at run time. Edit the IDs and catalogs, not the copies. English
selects source text only; the game's data files stay as installed.

`nix build` and `run-game.sh` run the results with your game data; see
[Build and play](#build-and-play) and [Scenario editor](#scenario-editor).

## Contributing

Send small C++ improvements to this branch, and say how you checked that the
game still behaves the same. For example, an integer that becomes an enum must
keep the numbers used in maps and saved games, and a rewritten combat loop must
draw the same random numbers in the same order. [AGENTS.md](AGENTS.md) has the
rules.

| Branch | What to send there |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | Mistakes in the reconstruction, its names and its texts. They reach this branch from there. |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka) | Nothing. It is generated from the first branch. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and ports to other systems |

## License

Original project contributions are dedicated to the public domain under
[CC0 1.0](LICENSE), to the extent of the contributors' rights. This does not
grant rights to New World Computing's or Buka's game or to the Microsoft, RAD
Game Tools or other third-party material it uses. Game assets are not included.
