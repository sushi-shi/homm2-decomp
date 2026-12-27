# Heroes of Might and Magic II: New World with Project Ironfist

`new-world-ironfist` carries Project Ironfist's features on the native port of
Heroes of Might and Magic II Gold 2.1 (Buka), with its mechanics in the game's
own classes. It merges `new-world`.

## Build, run and test

```sh
nix develop                     # .#web: the browser toolchain
cmake --preset linux            # presets: linux, wasm (emcmake, in .#web)
cmake --build --preset linux
HOMM2_DATA=DIR build/linux/homm2
ctest --test-dir build/linux    # synthetic fixtures, no game data
nix flake check                 # native, sanitized (both also -fixed), windows, web, ...
nix run .#ironfist-resources -- DIR   # install Ironfist's resources into the game
HOMM2_DATA=DIR nix run          # heroes2-ironfist; .#web packs and serves the page
```

## Layout

| Path | Contents |
| --- | --- |
| `src/SOURCE`, `src/BASE`, `src/IRONFIST` | the game, its engine library, Ironfist (headers: `include/`) |
| `src/PLATFORM`, `src/EXECUTABLE` | SDL3 platform layer; entry points per system |
| `tools/`, `scripts/` | ctest programs and checks; Ironfist resource build and Lua binding |
| `nix/`, `web/`, `vendor/` | launcher; browser page; Lua and tinyxml2 |

## Headless testing hooks

- `HOMM2_SCREENSHOT=PREFIX` writes presented frames as `PREFIX.NNNNNN.ppm`: the
  first only, or every Nth with `HOMM2_SCREENSHOT_EVERY=N`.
- `HOMM2_INPUT_REPLAY=FILE` replays input, one `MS ACTION ARGS` a line: `move`,
  `left-down`, `left-up`, `right-down`, `right-up` take `X Y`; `key-down`,
  `key-up` an SDL key name; `text` committed UTF-8 (`1200 text Привет`).
- `HOMM2_USER_DATA=DIR` puts saves, settings and crash reports in `DIR`.
- `tools/gameplay_roundtrip.py` replays a save round trip on SDL's dummy drivers.

## Branch rules

- Ironfist's own changes and fixes are normal code. A bug of Heroes II itself
  stays in the default build: its fix goes inside `#if HOMM2_FIX_BUGS`, in most
  cases on a branch further up, and into `docs/optional-fixes.md`. What the port
  cannot run without is in `docs/retail-divergences.md`. Test both settings.
- A change that is not about Ironfist belongs further up: on `new-world` for the
  platforms and large refactors, on `engine-gold-2.1-buka` for small C++
  improvements, on `decomp-gold-2.1-buka` for the reconstruction and its texts.
- `new-world` is merged into this branch with
  [`homm2 ripple merge new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md#merge)
  from a checkout of `decomp-gold-2.1-buka`; `nix flake check` has to pass.
- Windows builds stay fully static: `HMM2PL.exe` imports only Windows' own DLLs.
- Merge only changes that add no new complexity.
- Don't commit game data or retail binaries.

## Documentation

`README.md` (playing, installing) and `docs/` (`ironfist-architecture.md`, `porting.md`).
