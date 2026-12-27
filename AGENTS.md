# Gold 2.1 (Buka) engine

This is the hand-edited `engine-gold-2.1-buka` branch. It started as the source
generated from the byte-exact reconstruction. Keep changes small and reviewable.
The game and the scenario editor should behave like Buka's Gold 2.1. Machine
code may change.

## Compatibility

- Prefer clearer control flow, stronger types and safer interfaces. The compiler
  is Clang with C++20; the programs stay 32-bit Windows programs.
- Preserve file layouts, numeric IDs, save and campaign state, network messages
  and random number consumption. For example, an early return that skips a random
  draw can change every later battle roll.
- Keep the original bugs in the default build. Put a fix inside
  `#if HOMM2_FIX_BUGS`, keep the original code in the `#else`, and list it in
  [docs/optional-fixes.md](docs/optional-fixes.md) with what a player sees off
  and on. Check both settings.
- Text goes through `localization::Tr("id")` and the catalogs in `locales/`.
  Texts, names and other facts about the original are corrected on
  `decomp-gold-2.1-buka`.

## Build

```sh
nix build .#all         # both programs, Russian
nix build .#all-en      # both programs, English
nix build .#all-fixed   # both programs, Russian, with the bug fixes
```

All three have to pass; they are the checks of `homm2 ripple merge engine`.
[README.md](README.md) has the other targets and how to run the programs. The
editor compiles the shared units again with `HOMM2_EDITOR` defined. List a new
source file in `build.ninja` and `build-en.ninja`.

## Where changes go

Correct a mistake in the reconstruction on `decomp-gold-2.1-buka` first. The
generated `source-gold-2.1-buka` is the reference for this branch. Large
refactors and ports go to `new-world`.

The [publication commands](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)
run from a checkout of `decomp-gold-2.1-buka`. They merge source into engine and
engine into `new-world`. Adapt incoming fixes to the hand-edited code. Never
regenerate this branch.
