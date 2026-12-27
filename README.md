# Heroes of Might and Magic II: New World

Heroes II Gold 2.1 for Linux, Windows and the browser, built from the
reconstructed C++ source. The game plays the same as the original and uses the
same maps and saved games. It is in English or in Russian. Network games do not
work yet.

You need your own copy of Heroes II Gold, or of the game with The Price of
Loyalty, from GOG or from a disc. The maps, graphics and sound come from there.

The mod Project Ironfist is on a branch of its own,
[`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist).

## Branches

```text
decomp-pol-2.0 - - - - - - - - - -> decomp-gold-2.1-buka
    |                                   |
    | export                            | export
    v                                   v
source-pol-2.0                      source-gold-2.1-buka -------+
    |                                   |                       |
    | export                            | merge                 | export
    v                                   v                       v
classic-pol-2.0                     engine-gold-2.1-buka    classic-gold-2.1-buka
                                        |
                                        | merge
                                        v
source-ironfist <-- - - - - - - - - new-world (you are here) --- merge --> new-world-ironfist
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over. A dashed arrow shows where a
branch began; nothing is carried along it any more.

| Branch | Contents |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | The reconstruction of Gold 2.1, the version that Buka published in 2003, with its evidence and tools. The game and the scenario editor are identical to the originals. |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka) | The same source without the tools, in Russian and in English. It is the repository's default branch. |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka) | That source with plain integer enums and its text written out in Russian |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| `new-world` | Large refactors and the port to Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | The mod Project Ironfist on that port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist) | The first port of Project Ironfist, kept as it was. `new-world-ironfist` took its place. |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0) | The reconstruction of The Price of Loyalty 2.0 from 1997. The work on Gold 2.1 began with it. |
| [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0) | The same source without the tools |
| [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0) | That source with plain integer enums |

A change starts on the branch that owns it and follows the solid arrows from there.
[How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Play on Linux

With [Nix](https://nixos.org/download):

```sh
HOMM2_DATA=/path/to/heroes2 nix run github:sushi-shi/homm2-decomp/new-world
```

The path is the installed game's folder, the one with `DATA`. In a checkout of
this branch, `nix run .` does the same. The first start builds the game.

The game only reads that folder. Saved games, high scores and settings are in
`~/.local/share/homm2/homm2`. Music comes from the folder `MUSIC` of GOG's
version or `TRACKS2` of Buka's disc, and movies from `HEROES2/ANIM`. Without
them the game is silent or skips the movie.

Options go after `--`. `/I0` skips the intro:

```sh
HOMM2_DATA=/path/to/heroes2 nix run github:sushi-shi/homm2-decomp/new-world -- /I0
```

If Nix says that `nix-command` or `flakes` is disabled, add
`--extra-experimental-features 'nix-command flakes'` after `nix`.

On NixOS you can [install it with your system](#install-on-nixos).

## Play on Windows

Build the program on Linux or in WSL, with Nix:

```sh
nix build github:sushi-shi/homm2-decomp/new-world#homm2-windows
```

Copy what is in `result/bin`, `HMM2PL.exe` and the folder `lang`, into the
folder of your game, beside `DATA`, and start `HMM2PL.exe`. It needs no other
DLL. It also works with GOG's version, and Buka's program is not needed.

To keep the program somewhere else, set `HOMM2_DATA` to the folder that contains
`DATA`:

```bat
set "HOMM2_DATA=C:\Games\Heroes of Might and Magic II"
C:\Tools\HMM2PL.exe
```

If `HOMM2_DATA` is set, the program does not look beside itself. Saved games and
settings go to the game's folder, as in 1996, so it must be writable and not
under `Program Files`.

## Play in the browser

On Linux or in WSL, with Nix:

```sh
HOMM2_DATA=/path/to/heroes2 nix run github:sushi-shi/homm2-decomp/new-world#web
```

Then open `http://127.0.0.1:8080/homm2.html` and press **Start Heroes II**. The
page contains your copy of the game's data, so keep it to yourself. Saved games
stay in the browser until you clear its data.
[More about the browser version](docs/porting.md#web)

## Controls

The game is played with the mouse, as the original was.

| Action | Keyboard / mouse |
| --- | --- |
| Select, move, confirm | Left mouse button |
| Information about anything | Hold the right mouse button |
| Move the selected hero one step | Arrow keys or keypad |
| Scroll the map | Ctrl + arrow keys |
| Next hero / next town | H / T |
| Open the selected hero or town | Enter |
| Cast an adventure spell | C |
| Dig for the artifact / view the puzzle | D / P |
| View the world | V |
| Scenario or campaign information | I |
| Save / load / new game / quit | S / L / N / Q |
| Fullscreen / scaling / VSync | F4 / Shift+F4 / Ctrl+F4 |

Display settings are kept between runs.
[More about them](docs/porting.md#display-controls)

## Languages

The game is in English and in Russian, and it follows the language of your
system. `--language=en` or `--language=ru` chooses one. Russian needs the letters
from the pictures of Buka's release. If your game is another release, name both:

```sh
HOMM2_DATA=/path/to/heroes2-english \
HOMM2_LOCALE_DATA=/path/to/heroes2-buka \
HOMM2_LANGUAGE=ru nix run github:sushi-shi/homm2-decomp/new-world
```

[How the translation works](docs/localization.md)

## Build

| Command | Result |
| --- | --- |
| `nix build .#homm2-linux` | Linux: `result/bin/homm2` |
| `nix build .#homm2-windows` | Windows: `result/bin/HMM2PL.exe` |
| `nix build .#homm2-web` | Browser: `result/share/homm2-web`, without the game's data |
| `nix flake check` | All three and their tests |

The scenario editor is not ported. It is on the
[engine branch](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka).

`-DHOMM2_FIX_BUGS=ON` fixes [some bugs of the original](docs/optional-fixes.md).
With Nix, add `-fixed` to a name from the table, such as
`nix build .#homm2-linux-fixed`, or play with `nix run .#fixed`.

### Build without Nix

You need CMake 3.21 or newer, Ninja, pkg-config, Python 3.10 or newer, the GNU
gettext tools and a C++20 compiler that can build 32-bit x86 programs. SDL3,
libbz2 and FFmpeg (`libavcodec`, `libavformat`, `libavutil`, `libswresample`)
have to be there as 32-bit libraries. CMake says which packages are missing.
`nix develop` opens a shell that has all of this.

```sh
cmake --preset linux
cmake --build --preset linux
ctest --test-dir build/linux
HOMM2_DATA=/path/to/heroes2 build/linux/homm2
```

The tests need no game data. For the browser, in `nix develop .#web`:

```sh
emcmake cmake --preset wasm
cmake --build --preset wasm
HOMM2_DATA=/path/to/heroes2 homm2-web-package build/wasm
python3 -m http.server --directory build/wasm
```

| Option | Meaning |
| --- | --- |
| `-DHOMM2_FIX_BUGS=ON` | Fix [these bugs](docs/optional-fixes.md). |
| `-DHOMM2_SANITIZERS=ON` | Stop at memory errors and undefined behavior. For testing on Linux. |
| `-DCMAKE_BUILD_TYPE=...` | `RelWithDebInfo` is the default. |

### Visual Studio

Open [vs/Heroes2.sln](vs/Heroes2.sln) in Visual Studio 2022 or newer with
**Desktop development with C++**. The solution runs the Windows build in WSL 2,
so install Nix with flakes in your default x86-64 distribution and check that
`bash -lc "nix --version"` works there. Clone with LF line endings
(`git -c core.autocrlf=false clone ...`). Set `HOMM2_DATA` before you start
Visual Studio, and it runs the game with Ctrl+F5. The program is
`build/vs/<configuration>/game/homm2.exe`.

### Install on NixOS

Add the port and a local folder holding your copy of the game to your flake
inputs:

```nix
inputs.homm2.url = "github:sushi-shi/homm2-decomp/new-world";
inputs.homm2-game = {
  url = "path:/path/to/heroes2";
  flake = false;
};
```

The folder is the installed game, the one that contains `DATA`, or the Buka
disc's files, or a folder holding a `.zip`, `.7z`, `.iso` or `.rar` of either.
Import the module and name your copy:

```nix
outputs = { nixpkgs, homm2, homm2-game, ... }: {
  nixosConfigurations."<host>" = nixpkgs.lib.nixosSystem {
    modules = [
      ./configuration.nix
      homm2.nixosModules.default
      {
        programs.homm2 = {
          enable = true;
          game = "${homm2-game}";
        };
      }
    ];
  };
};
```

Nix checks the copy and lays its data out in its store when the
configuration is built. Rebuild, replacing `<host>` with your host's name,
then launch:

```sh
sudo nixos-rebuild switch --flake '.#<host>'
heroes2
```

`heroes2` keeps saves, high scores and settings in
`~/.local/share/homm2/homm2`, as the program does. `programs.homm2.locale =
"ru"` starts the game in Russian whatever your locale (it needs a Buka copy's
Cyrillic font). Without `game`, `heroes2` reads `HOMM2_DATA`. There is no
native scenario editor yet, so only the game is installed;
[more about the install](docs/porting.md#install-with-nix).

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/SOURCE](src/SOURCE) | The game: adventure map, towns, combat, computer players, campaigns |
| [src/BASE](src/BASE) | The library under it: windows, sprites, fonts, archives, sound, mouse and keyboard |
| [src/EDITOR](src/EDITOR) | The map's cells, which the game shares with the scenario editor |
| [src/PLATFORM](src/PLATFORM) | Window, sound, movies and files, with [SDL3](src/PLATFORM/SDL3) |
| [src/EXECUTABLE](src/EXECUTABLE) | How the program starts on each system |
| [include](include) | Headers |
| [locales](locales) | The text: [English](locales/messages.def) and [Russian](locales/ru.po) |
| [tools](tools) | Tests, input recordings and a [reader for the sprites](tools/homm2-icon-rs/README.md) |

- [How the port works](docs/porting.md)
- [Bugs of the original that can be fixed](docs/optional-fixes.md)
- [What always differs from the original, and why](docs/retail-divergences.md)
- [What changed since The Price of Loyalty 2.0](docs/version-differences.md)

## Contributing

Send large refactors and work on the platforms to `new-world`. Say which systems
you tested and how you checked that the game still behaves the same.
[AGENTS.md](AGENTS.md) has the rules.

| Branch | What to send there |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | Mistakes in the reconstruction, its names and its texts |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | Project Ironfist |

The first two reach this branch by merges.
