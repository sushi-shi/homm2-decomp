# Heroes of Might and Magic II with Project Ironfist, first port

Project Ironfist for Linux, Windows and the browser. Project Ironfist is a mod
of Heroes II with a new faction, the Cyborgs, new creatures, artifacts and
spells, its own campaign, and maps that run scripts in Lua. This is the first
version of the port. It follows the mod's own structure closely and stays as it
is. [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) replaced it and is the one to
play and to change.

It is built on the port of Heroes II Gold 2.1 from the reconstructed C++ source,
as that was in August 2026, with the source's corrections until October. Network games do not work. The mod's maps and
scripts are taken from its own repository, at a fixed commit.
[What was ported and how](docs/ironfist-port.md)

You need your own complete copy of Heroes II: Gold, or the game with The Price of
Loyalty. Its folder `DATA` must have `HEROES2.AGG` and `HEROES2X.AGG`. Use a copy
of the folder, because the mod's files go into it.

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
source-ironfist (you are here) <- - new-world --- merge --> new-world-ironfist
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
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | The mod Project Ironfist on that port |
| `source-ironfist` | The first port of Project Ironfist, kept as it was. `new-world-ironfist` took its place. |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0) | The reconstruction of The Price of Loyalty 2.0 from 1997. The work on Gold 2.1 began with it. |
| [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0) | The same source without the tools |
| [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0) | That source with plain integer enums |

A change starts on the branch that owns it and follows the solid arrows from there.
[How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Play on Linux

With [Nix](https://nixos.org/download), in a checkout of this branch:

```sh
git clone --branch source-ironfist --single-branch https://github.com/sushi-shi/homm2-decomp homm2-ironfist
cd homm2-ironfist
export HOMM2_DATA=/path/to/heroes2-ironfist
nix run .#ironfist-resources -- "$HOMM2_DATA"
nix run
```

The path is your writable copy of the installed game, the folder with `DATA`.
The second to last command puts the mod's files there. You need it again only
when this branch takes a newer version of them.
[How they are made](docs/ironfist-resources.md)

The game only reads that folder. Saved games, high scores and settings are in
`~/.local/share/homm2/homm2`.

If Nix says that `nix-command` or `flakes` is disabled, add
`--extra-experimental-features 'nix-command flakes'` after `nix`.

## Play on Windows

Build the program and install the mod's files on Linux or in WSL, with Nix:

```sh
export HOMM2_DATA=/path/to/heroes2-ironfist
nix run .#ironfist-resources -- "$HOMM2_DATA"
nix build .#homm2-windows
cp -R result/bin/. "$HOMM2_DATA/"
```

Start `HMM2PL.exe` in that folder, beside `DATA`. Saved
games and settings go to the same folder, so it must be writable.

## Play in the browser

On Linux or in WSL, with Nix, after the mod's files are installed:

```sh
HOMM2_DATA=/path/to/heroes2-ironfist nix run .#web
```

Then open `http://127.0.0.1:8080/homm2.html`. The page contains your copy of the
game's data, so keep it to yourself. Saved games stay in the browser until you
clear its data.

## Languages

The game is in English and in Russian. `HOMM2_LANGUAGE=en` or
`HOMM2_LANGUAGE=ru` chooses one. Russian needs the letters from the pictures of
Buka's release. If your game is another release, name both:

```sh
HOMM2_DATA=/path/to/heroes2-ironfist \
HOMM2_LOCALE_DATA=/path/to/heroes2-buka \
HOMM2_LANGUAGE=ru nix run
```

[How the translation works](docs/localization.md)

## Build

| Command | Result |
| --- | --- |
| `nix build .#homm2-linux` | Linux: `result/bin/homm2` |
| `nix build .#homm2-windows` | Windows: `result/bin/HMM2PL.exe` |
| `nix build .#homm2-web` | Browser: `result/share/homm2-web`, without the game's data |
| `nix flake check` | All three and their tests |

The bugs of the original that this version corrects are corrected in every build.

### Build without Nix

You need CMake 3.20 or newer, Ninja, pkg-config, Python 3.10 or newer, the GNU
gettext tools and C and C++20 compilers that can build 32-bit x86 programs.
SDL3, libbz2 and FFmpeg (`libavcodec`, `libavformat`, `libavutil`,
`libswresample`) have to be there as 32-bit libraries. `nix develop` opens a
shell that has all of this.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
HOMM2_DATA=/path/to/heroes2-ironfist build/homm2
```

The tests need no game data.

### Visual Studio

Open [vs/Heroes2.sln](vs/Heroes2.sln) in Visual Studio 2022 or newer with
**Desktop development with C++**. The solution runs the Windows build in WSL 2,
so install Nix with flakes in your default x86-64 distribution and check that
`bash -lc "nix --version"` works there. Clone with LF line endings
(`git -c core.autocrlf=false clone ...`). Set `HOMM2_DATA` before you start
Visual Studio, and it runs the game with Ctrl+F5. The program is
`build/vs/<configuration>/game/homm2.exe`.

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/IRONFIST](src/IRONFIST) | The mod: scripts, saved games in XML, campaigns |
| [src/SOURCE](src/SOURCE) | The game: adventure map, towns, combat, computer players, campaigns |
| [src/BASE](src/BASE) | The library under it: windows, sprites, fonts, archives, sound, mouse and keyboard |
| [src/PLATFORM](src/PLATFORM) | Window, sound, movies and files, with [SDL3](src/PLATFORM/SDL3) |
| [include](include) | Headers |
| [locales](locales) | The text: [English](locales/messages.def) and [Russian](locales/ru.po) |
| [vendor](vendor) | Lua and tinyxml2 |
| [scripts](scripts), [tools](tools) | How the mod's files are made, and the tests |

- [What was ported and how](docs/ironfist-port.md)
- [How close it is to the original mod](docs/ironfist-equivalence.md)
- [How the port works](docs/porting.md)
- [What differs from the original game](docs/retail-divergences.md)

## Contributing

Send changes to the mod to `new-world-ironfist`, not here. This branch takes only
what keeps it building.

| Branch | What to send there |
| --- | --- |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | Changes to the mod |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Changes to the port and to the game without the mod |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes of the game |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | Mistakes in the reconstruction, its names and its texts |

## License

The only copyright notice of Project Ironfist that was found for this branch is
in [LICENSE](LICENSE): `(c) 2016 Ironfist, all rights reserved.`

The project itself: [ironfi.st](http://ironfi.st/) and
[jkoppel/project-ironfist](https://github.com/jkoppel/project-ironfist).
