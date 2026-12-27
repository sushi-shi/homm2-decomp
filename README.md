# homm2-decomp

This repository reconstructs the C++ source of Heroes of Might and Magic II
Gold 2.1 from the released Windows programs, in the version that Buka published
in Russia in 2003. Built with the original compiler, the game and the scenario
editor are identical to the originals, byte for byte. The text is kept in a
catalog, in Russian and in English.

This branch, `decomp-gold-2.1-buka`, is where that work happens. It has the
source with the original addresses, the evidence behind it and the tools that
compare it with the originals.

**To play the game on Linux, Windows or in the browser, use
[`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world). To read or build the source, use
[`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka).**

You need your own copies of the original programs. The repository contains no
game files.

## Branches

```text
decomp-pol-2.0 - - - - - - - - - -> decomp-gold-2.1-buka (you are here)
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
source-ironfist <-- - - - - - - - - new-world --- merge --> new-world-ironfist
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over. A dashed arrow shows where a
branch began; nothing is carried along it any more.

| Branch | Contents |
| --- | --- |
| `decomp-gold-2.1-buka` | The reconstruction of Gold 2.1, the version that Buka published in 2003, with its evidence and tools. The game and the scenario editor are identical to the originals. |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka) | The same source without the tools, in Russian and in English. It is the repository's default branch. |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka) | That source with plain integer enums and its text written out in Russian |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | The mod Project Ironfist on that port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist) | The first port of Project Ironfist, kept as it was. `new-world-ironfist` took its place. |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0) | The reconstruction of The Price of Loyalty 2.0 from 1997. The work on Gold 2.1 began with it. |
| [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0) | The same source without the tools |
| [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0) | That source with plain integer enums |

A fix made here follows the solid arrows and reaches the others.
[How changes move between branches](docs/tooling/ripple.md)

## Getting started

You need [Nix](https://nixos.org/download) with flakes enabled and the two
programs of Buka's release:

| Option | File |
| --- | --- |
| `--exe` | `HMM2PL.exe`, the game |
| `--editor-exe` | `EDT2PL.exe`, the scenario editor. You can leave it out and work on the game alone. |

```sh
git clone --branch decomp-gold-2.1-buka https://github.com/sushi-shi/homm2-decomp
cd homm2-decomp
nix develop .#build
gh auth login        # for the compiler download
homm2 init --exe /path/to/HMM2PL.exe --editor-exe /path/to/EDT2PL.exe
```

Then build both programs and compare them with yours:

```sh
homm2 build          # compile, link and score
homm2 build verify   # the same, and every check
```

`homm2 build verify` stops unless both linked programs are identical to the
originals. Everything these commands write is in `build/`, which Git ignores,
except for the scores below.

`homm2 play --game /path/to/installed/game` runs the rebuilt game under Wine.
[More about that](docs/play.md)

## Working on a function

Most functions have a claim such as `VA(0x00498790, 0x67)` with the address and
the size of the original. The commands take the address without the base
`0x00400000`. To compare a function with the original, look at what is known
about it, change the source and rebuild its file:

```sh
homm2 sema rva 0x00098790                   # its name, its place in the source and its score
homm2 sema disasm 0x00098790                # the original machine code
homm2 sema disasm 0x00098790 --diff --lite  # what differs from ours
homm2 match SOURCE/SPELLS                   # compile src/SOURCE/SPELLS.cpp and score it
```

`homm2 verify status` prints the scores. The full method is in
[docs/workflow.md](docs/workflow.md), and the rules are in
[AGENTS.md](AGENTS.md).

<!-- match-score:start -->
## Match status

_Auto-generated by `homm2 verify readme`; do not hand-edit. Scores are MAX (the best of each function's current source)._

**1,727 / 1,727 functions exact (100.00%) &middot; 100.00% fuzzy.** (HMM2PL.exe)

_Comparison mode: strict relocations and data values._

| Module   | Units |        Functions exact |  Fuzzy |
| :------- | ----: | ---------------------: | -----: |
| `SOURCE` |    49 | 1,153 / 1,153 (100.0%) | 100.0% |
| `BASE`   |    48 |     561 / 561 (100.0%) | 100.0% |
| `EDITOR` |     1 |       13 / 13 (100.0%) | 100.0% |

_CUR / MAX: 1,727 / 1,727 exact &middot; 100.00% / 100.00% fuzzy (defined in [docs/match-status.md](docs/match-status.md)). Totals cover every in-`.text` reconstruction target; generated and library code is excluded._

### EDT2PL.exe

**832 / 832 functions exact (100.00%) &middot; 100.00% fuzzy.** A separate image with its own link graph and scores; shared units compile once per image.

| Module   | Units |    Functions exact |  Fuzzy |
| :------- | ----: | -----------------: | -----: |
| `BASE`   |    45 | 467 / 467 (100.0%) | 100.0% |
| `EDITOR` |    18 | 295 / 295 (100.0%) | 100.0% |
| `SOURCE` |     3 |   70 / 70 (100.0%) | 100.0% |
<!-- match-score:end -->

## Documentation

- [All pages](docs/README.md)
- [Commands of `homm2`](docs/tooling-map.md)
- [What changed since The Price of Loyalty 2.0](docs/versions/gold-2.1-buka.md)
- [The scenario editor](docs/editor.md)
- [How the text is translated](docs/localization.md)
- [What the compiler does with a piece of source](docs/patterns/INDEX.md)

## Pinned executables

The tools accept only these versions and check size and SHA-256, which are in
[config/retail/targets.json](config/retail/targets.json).

| File | Version | Compiler |
| --- | --- | --- |
| `HMM2PL.exe` | Gold 2.1, Russian, Buka, 2003 | Visual C++ 6.0 SP5, mostly unoptimized |
| `EDT2PL.exe` | The scenario editor of the same release | Visual C++ 6.0 SP5, mostly unoptimized |

The Price of Loyalty 2.0 was built with Visual C++ 4.2 and has its own tools, on
[`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0).

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms. The original
programs, the compilers and the game's data are not covered.

## Thanks

Most names of functions come from The Price of Loyalty 2.0, which was released
with a list of them inside the program.
