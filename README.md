# Heroes of Might and Magic II Gold, classic view

The C++ source of Heroes II Gold 2.1 for Windows, in the version that Buka
published in Russia in 2003, with its scenario editor. It is the
[source branch](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka) in the form the original compiler saw:

- numbers are plain integers and plain enums, without the typed classes of the
  source branch,
- the text is written out in Russian where the program uses it.

You need your own copy of Buka's release for the maps, graphics and sound.

This branch is generated. To change something, see
[Contributing](#contributing).

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/SOURCE](src/SOURCE) | The game: adventure map, towns, combat, computer players, campaigns, network play |
| [src/BASE](src/BASE) | The library under it: windows, sprites, fonts, archives, sound, mouse and keyboard |
| [src/EDITOR](src/EDITOR) | The scenario editor |
| [include](include) | Headers, in the same three folders |
| [vendor](vendor) | Headers of the sound and movie libraries |
| [imports](imports) | The names that their DLLs export |

The names of most functions are the original ones. Most names of members,
parameters, local variables and files are not known, so they are ours.

## Build

On Linux with [Nix](https://nixos.org/download):

| Command | Result |
| --- | --- |
| `nix build .#all` | Both programs |
| `nix build` | The game |
| `nix build .#editor` | The scenario editor |

The programs, `HMM2PL.exe` and `EDT2PL.exe`, are in `result`. They are in
Russian and do not have the original icon. For English, use the source branch.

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
python3 build.py                   # the game
python3 build.py --target editor   # the scenario editor
python3 build.py --target all      # both programs
```

The programs are written to `build/ru`. The files hold the Russian text as
UTF-8, and the programs store it as Windows-1251, so the build compiles copies
in `build/ru/localized` that have the original bytes.

## Contributing

Changes made here are overwritten by the next export. Choose the branch
that fits:

| Branch | What to send there |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | Corrections to this source, its names and its texts |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
