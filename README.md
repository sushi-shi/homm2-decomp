# homm2-decomp: The Price of Loyalty 2.0

This branch reconstructs the C++ source of Heroes of Might and Magic II with its
add-on The Price of Loyalty, version 2.0 from 1997, from the released Windows
program. Built with the original compiler, about three quarters of the functions
are identical to the original, and so is all of the data. The
[scores](#match-status) are below.

It is the only Heroes II program known to us that still has a list of its
original function names. [What that list proves](docs/codeview-contents.md)

`decomp-pol-2.0` has the source with the original addresses, the evidence behind
it and the tools that compare it with the original.

**To play the game on Linux, Windows or in the browser, use
[`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world). To read or build this version, use
[`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0).**

You need your own copy of the original program. The repository contains no game
files.

## Branches

```text
decomp-pol-2.0 (you are here) - --> decomp-gold-2.1-buka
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
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka) | The reconstruction of Gold 2.1, the version that Buka published in 2003, with its evidence and tools. The game and the scenario editor are identical to the originals. |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka) | The same source without the tools, in Russian and in English. It is the repository's default branch. |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka) | That source with plain integer enums and its text written out in Russian |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world) | Large refactors and the port to Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist) | The mod Project Ironfist on that port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist) | The first port of Project Ironfist, kept as it was. `new-world-ironfist` took its place. |
| `decomp-pol-2.0` | The reconstruction of The Price of Loyalty 2.0 from 1997. The work on Gold 2.1 began with it. |
| [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0) | The same source without the tools |
| [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0) | That source with plain integer enums |

A fix that also applies to Gold 2.1 is made there separately.
[How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Getting started

You need [Nix](https://nixos.org/download) with flakes enabled and
`HEROES2W.EXE` of version 2.0.

```sh
git clone --branch decomp-pol-2.0 https://github.com/sushi-shi/homm2-decomp
cd homm2-decomp
mkdir -p build/orig
cp /path/to/HEROES2W.EXE build/orig/
nix develop .#build
gh auth login        # for the compiler download
homm2 init
```

Then build the program and compare it with yours:

```sh
homm2 build     # compile and score every function
homm2 link      # link the program
homm2 status    # print the scores
```

Everything these commands write is in `build/`, which Git ignores, except for
the scores below.

## Working on a function

Most functions have a claim such as `VA(0x004204c0, 0x86)` with the address and
the size of the original. The commands take
the address without the base `0x00400000`. To compare a function with the
original, look at what is known about it, change the source and build again:

```sh
homm2 sema rva 0x000204c0                   # its name, its place in the source and its score
homm2 sema disasm 0x000204c0 --diff --lite  # what differs from ours
homm2 build
```

The full method is in [docs/workflow.md](docs/workflow.md), and the rules are in
[AGENTS.md](AGENTS.md).

<!-- match-score:start -->
## Match status

_Auto-generated by `homm2 status --write-readme` (refreshed by `homm2 build`); do not hand-edit._

**Overall: 1168 / 1514 functions exact (77.15%) &middot; 1322 / 1514 functions exact-max (87.32%) &middot; 98.60% fuzzy &middot; 99.08% fuzzy-max &middot; 306,822 / 306,822 data bytes (100.000%) &middot; 89 / 89 data-bearing units exact.**

_**Functions exact** = byte-identical now. **Functions exact-max** = observed at 100% at least once for the current effective-source hash, including audited exact disposable TU-state probes. **Fuzzy** is the live size-weighted instruction match; **fuzzy-max** retains each function's best observed score for its current effective-source hash. Maxima are historical navigation data, not correctness proof or enforcement._

| Module   | Units |    Functions exact | Functions exact-max | Fuzzy | Fuzzy-max | Data exact |                  Data bytes |
| :------- | ----: | -----------------: | ------------------: | ----: | --------: | ---------: | --------------------------: |
| `SOURCE` |    50 | 818 / 1058 (77.3%) |  915 / 1058 (86.5%) | 99.0% |     99.3% |    47 / 47 | 272,406 / 272,406 (100.00%) |
| `BASE`   |    44 |  341 / 445 (76.6%) |   396 / 445 (89.0%) | 95.8% |     97.2% |    42 / 42 |   34,416 / 34,416 (100.00%) |
| `EDITOR` |     1 |     9 / 11 (81.8%) |    11 / 11 (100.0%) | 99.0% |    100.0% |      0 / 0 |               0 / 0 (0.00%) |

<!-- match-score:end -->

## Documentation

- [All pages](docs/README.md)
- [The compiler and how it was identified](docs/toolchain-vc42.md)
- [How the program is linked](docs/native-link-pipeline.md)
- [What each check asserts](docs/build-asserts.md)
- [What changed in Gold 2.1](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/versions/gold-2.1-buka.md)

## Pinned executables

| File | Version | Compiler |
| --- | --- | --- |
| `HEROES2W.EXE` | The Price of Loyalty 2.0, English, 1997, with a list of its function names | Visual C++ 4.2 |

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms. The original
program, the compiler and the game's data are not covered.
