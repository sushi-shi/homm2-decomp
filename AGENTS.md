# Heroes of Might and Magic II: New World

`new-world` takes large refactors and the native port of Heroes of Might and
Magic II Gold 2.1 (Buka) to Linux, Windows and the browser, with SDL3 in place of
the Windows libraries. Preserve the original gameplay. Check the behavior that a
change could affect. For example, keep the order of random draws when
reorganizing combat code, and the on-disk field widths when changing a save
reader.

## Build, run and test

```sh
nix develop                     # .#web: the browser toolchain
cmake --preset linux            # presets: linux, wasm (emcmake, in .#web)
cmake --build --preset linux
HOMM2_DATA=DIR build/linux/homm2
ctest --test-dir build/linux    # synthetic fixtures, no game data
nix flake check                 # native, sanitized (both also -fixed), windows, web, ...
nix build .#homm2-windows       # also .#homm2-linux, .#homm2-web, .#homm2-sanitized
HOMM2_DATA=DIR nix run          # the launcher; .#web packs and serves the page
```

## Layout

| Path | Contents |
| --- | --- |
| `src/SOURCE`, `src/BASE`, `src/EDITOR` | the game, its engine library, map cells (headers: `include/`) |
| `src/PLATFORM`, `src/EXECUTABLE` | SDL3 platform layer; entry points per system |
| `tools/` | ctest programs (`*_test.cpp`), Python checks, input replays |
| `nix/`, `web/`, `locales/` | launcher; browser page; translations |

## Headless testing hooks

- `HOMM2_SCREENSHOT=PREFIX` writes presented frames as `PREFIX.NNNNNN.ppm`: the
  first only, or every Nth with `HOMM2_SCREENSHOT_EVERY=N`.
- `HOMM2_INPUT_REPLAY=FILE` replays input, one `MS ACTION ARGS` a line: `move`,
  `left-down`, `left-up`, `right-down`, `right-up` take `X Y`; `key-down`,
  `key-up` an SDL key name; `text` committed UTF-8 (`1200 text Привет`).
- `HOMM2_USER_DATA=DIR` puts saves, settings and crash reports in `DIR`.
- `tools/gameplay_roundtrip.py` replays a save round trip on SDL's dummy drivers.

## Branch rules

- Stay faithful to retail behaviour. Keep its bugs in the default build: put a fix
  inside `#if HOMM2_FIX_BUGS` and list it in `docs/optional-fixes.md`. Only what
  the port cannot run without, such as a read outside an array, is changed for
  both settings, with the reason in `docs/retail-divergences.md`. Update the page
  in the same commit, and test both settings (`-DHOMM2_FIX_BUGS=ON`).
- A small C++ improvement that keeps the original behaviour belongs on
  `engine-gold-2.1-buka`, and a mistake in the reconstruction, a name or a text
  on `decomp-gold-2.1-buka`. `source-gold-2.1-buka` is the generated reference
  for the original game. Project Ironfist belongs on `new-world-ironfist`.
- `engine-gold-2.1-buka` is merged into this branch with
  [`homm2 ripple merge new-world`](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md#merge)
  from a checkout of `decomp-gold-2.1-buka`; `nix flake check` has to pass. Adapt
  incoming fixes to the code here. The scenario editor, the Windows sound, movie
  and network code and the Ninja build were removed: when a merge brings a change
  to such a file, delete it again.
- Windows builds stay fully static: `HMM2PL.exe` imports only Windows' own DLLs.
- Merge only changes that add no new complexity.
- Don't commit game data or retail binaries.

## Documentation

`README.md` (playing, installing) and `docs/` (`porting.md`: builds, hooks).
