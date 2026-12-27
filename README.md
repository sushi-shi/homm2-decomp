# Heroes of Might and Magic II: New World with Project Ironfist

Project Ironfist's feature set integrated into the native port of Heroes of
Might and Magic II Gold 2.1 (Buka), built from the reconstructed C++ source. It
keeps Ironfist's separately distributed resources and public Lua/save
interfaces, while its game mechanics are parts of their owning recovered
classes. Supply your own complete installation (Heroes II Gold, or the base
game upgraded with The Price of Loyalty); game data is not bundled.

## Branches

```text
decomp-gold-2.1-buka
    | export
    v
source-gold-2.1-buka
    | merge
    v
engine-gold-2.1-buka
    | merge
    v
new-world
    | merge
    v
new-world-ironfist (you are here)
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

## Play on Linux

You need Git, [Nix](https://nixos.org/download/) with flakes enabled, internet
access for the first build, and a writable copy of a complete Heroes II installation,
either Heroes II Gold, or the base game upgraded with The Price of Loyalty. The
directory must contain `DATA/HEROES2.AGG` and `DATA/HEROES2X.AGG`. Keep this
copy separate from the Gold port because Ironfist installs its own resources.

1. Clone this branch and enter it:

   ```sh
   git clone --branch new-world-ironfist --single-branch \
     https://github.com/sushi-shi/homm2-decomp.git homm2-ironfist
   cd homm2-ironfist
   ```

2. Point the game at that writable complete installation:

   ```sh
   export HOMM2_DATA=/absolute/path/to/heroes2
   find "$HOMM2_DATA" -maxdepth 2 \( -type f -o -type l \) \
     \( -iname HEROES2.AGG -o -iname HEROES2X.AGG \)
   ```

3. Let Nix fetch the pinned original Ironfist source, build its resource
   payload, and install it into that game directory:

   ```sh
   nix run .#ironfist-resources -- "$HOMM2_DATA"
   ```

4. Build and run the native Linux game:

   ```sh
   nix run
   ```

Later runs only need `HOMM2_DATA=/absolute/path/to/heroes2 nix run`; rebuild the
resources only when this branch changes its pinned Ironfist source revision.

### Game data

To run Ironfist you need a complete Heroes II installation: either Heroes II
Gold, or the base game upgraded with The Price of Loyalty. It must include both
`DATA/HEROES2.AGG` and `DATA/HEROES2X.AGG`. Build and install the Ironfist
resources from the pinned original repository into that directory:

```sh
nix run .#ironfist-resources -- /path/to/heroes2
```

The flake fetches only the required paths from `jkoppel/project-ironfist`, pins
them by commit and Nix content hash, and builds an immutable resource payload in
the local Nix store. The installer merges its `DATA/`, `MAPS/`, `CAMPAIGNS/`,
`MUSIC/`, and `SCRIPTS/` into the game directory. Runtime Git, Wine, and the
upstream Windows packers are not required. See
[Building the Ironfist resources](docs/ironfist-resources.md).

`HOMM2_DATA` should then point to that combined game directory (paths are
resolved case-insensitively).

```sh
export HOMM2_DATA=/path/to/heroes2
```

The game detects the `western` or `buka-cyrillic` resource profile from
`FONT.ICN`, independently of `HOMM2_LANGUAGE`. To use Russian UI with English
primary data and a Buka resource overlay:

```sh
HOMM2_DATA=/path/to/heroes2-english \
HOMM2_LOCALE_DATA=/path/to/heroes2-buka \
HOMM2_LANGUAGE=ru nix run
```

`HOMM2_RESOURCE_PROFILE=western|buka-cyrillic` overrides automatic detection
for diagnostics. See [Localization architecture](docs/localization.md).

Without `HOMM2_DATA`, the engine looks for both archives in `DATA` in this order.

1. The executable directory.
2. The current directory.
3. `$XDG_DATA_HOME/homm2`.
4. `$XDG_DATA_HOME/homm2/data`.
5. `~/games/homm2`.

On Linux and Web, installed game data may be read-only. Preferences, saves,
high scores, and network exchange files are stored under the user data root.
Windows retains the original writable game-directory behavior.

## Install with a NixOS flake

Add this branch and a local folder holding your copy of the game to your
flake inputs:

```nix
inputs.homm2.url = "github:sushi-shi/homm2-decomp/new-world-ironfist";
inputs.homm2-game = {
  url = "path:/path/to/heroes2";
  flake = false;
};
```

The folder is the installed game, the one that contains `DATA`, or the Buka
disc's files, or a folder holding a `.zip`, `.7z` or `.iso` of either. Import
the module and name your copy:

```nix
outputs = { nixpkgs, homm2, homm2-game, ... }: {
  nixosConfigurations."<host>" = nixpkgs.lib.nixosSystem {
    modules = [
      ./configuration.nix
      homm2.nixosModules.default
      {
        programs.homm2 = {
          enable = true;
          edition = "ironfist";
          game = "${homm2-game}";
        };
      }
    ];
  };
};
```

Nix checks the copy, lays its data out in its store and installs the pinned
Ironfist resources over it when the configuration is built. Rebuild,
replacing `<host>` with your host's name, then launch:

```sh
sudo nixos-rebuild switch --flake '.#<host>'
heroes2-ironfist
```

`edition = "ironfist"` is this branch's only edition and its default; the
`new-world` branch's is `gold`. Ironfist keeps saves, high scores and settings in
`~/.local/share/homm2/ironfist`, apart from the Gold port's. `locale = "ru"`
starts the game in Russian whatever your locale (it needs a Buka copy's
Cyrillic font). Without `game`, `heroes2-ironfist` reads `HOMM2_DATA`, which
must already hold the Ironfist resources; see
[the port guide](docs/porting.md#install-with-nix).

## Controls

The game is played with the mouse, as the original was, with the keys of the
`new-world` branch. **F4** toggles fullscreen, **Shift+F4** cycles scaling and
**Ctrl+F4** toggles VSync; settings persist between runs (see
[display controls](docs/porting.md#display-controls)).

## Build from source

The supported builds use Nix:

```sh
nix build .#homm2-linux
nix build .#homm2-windows
nix build .#homm2-web
```

Without Nix:

Requirements:

1. CMake 3.20+, Ninja, and pkg-config.
2. C and C++20 compilers with 32-bit support.
3. 32-bit SDL3, libbz2, and FFmpeg libraries (`libavcodec`, `libavformat`,
   `libavutil`, and `libswresample`).
4. Python 3.10+ and GNU gettext tools (`msgfmt`, `msgcat`, and `xgettext`).

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
HOMM2_DATA=/path/to/heroes2 ./build/homm2
```

Single-configuration generators such as Ninja default to `RelWithDebInfo`.
Select another configuration explicitly with `-DCMAKE_BUILD_TYPE=Debug` or
`-DCMAKE_BUILD_TYPE=Release`. Multi-configuration generators use their normal
`cmake --build build --config <configuration>` selection.

The native CTests use synthetic fixtures and do not require retail game data.
For the supported Nix build and test matrix, run `nix flake check`.

## Browser

```sh
HOMM2_DATA=/path/to/heroes2 nix run .#web
```

The path must contain the retail data and the installed Ironfist resource pack.
The launcher packages the installed data (including custom campaigns), serves
the bundle on port 8080 (`HOMM2_WEB_PORT`), and caches it under
`~/.cache/homm2-web` (`HOMM2_WEB_OUTPUT`). The first build also cross-compiles
SDL3 and a minimal FFmpeg.

## Visual Studio

Open [vs/Heroes2.sln](vs/Heroes2.sln) in Visual Studio 2022 or newer
with **Desktop development with C++** installed. The Makefile projects run
the Windows build in the default x86-64 WSL 2 distribution. Install Nix
with flakes enabled there and check that `bash -lc "nix --version"` works.
Keep LF line endings when cloning on Windows (`git -c core.autocrlf=false clone ...`).

Select **Release** or **Debug** and build the game (Win32). The MinGW
build writes `build/vs/<configuration>/game/homm2.exe` and its adjacent `lang/`.
Set `HOMM2_DATA` to your installed game folder before starting Visual
Studio, then use **Start Without Debugging** (Ctrl+F5). Debug builds use
MinGW debug information. Edit `src/` and `include/`, which the projects
list automatically.

## Windows (native)

Use Linux or WSL with Nix to install the Ironfist resources and build the
Windows program. Point `HOMM2_DATA` at your writable copy of the complete game.

```sh
export HOMM2_DATA=/path/to/heroes2-ironfist
nix run github:sushi-shi/homm2-decomp/new-world-ironfist#ironfist-resources -- "$HOMM2_DATA"
nix build github:sushi-shi/homm2-decomp/new-world-ironfist#homm2-windows
cp -R result/bin/. "$HOMM2_DATA/"
```

Start `HMM2PL.exe` next to `DATA`. Keep the `lang` folder for the Russian
translation. To run the same installation under Wine, use

```sh
cd "$HOMM2_DATA"
unset HOMM2_DATA
wine HMM2PL.exe
```

The SDL3 port does not need retail registry keys, CD-drive mappings, or a
special Wine prefix.

## Documentation

- [Ironfist integration architecture](docs/ironfist-architecture.md): ownership
  and compatibility rules
- [Building the Ironfist resources](docs/ironfist-resources.md)
- [Port guide](docs/porting.md) and
  [localization architecture](docs/localization.md)
- [Retail version differences](docs/version-differences.md) and
  [intentional retail divergences](docs/retail-divergences.md)

## License

The only Project Ironfist copyright notice located for this branch is reproduced
in [LICENSE](LICENSE): `(c) 2016 Ironfist, all rights reserved.`

Project references: [ironfi.st](http://ironfi.st/) and
[jkoppel/project-ironfist](https://github.com/jkoppel/project-ironfist).
