---
name: ripple
description: Carry reconstruction, engine, New World or Ironfist changes through the repository branches with `homm2 ripple` and report what is behind. Use after landing, when publishing or exporting, when asked whether the branches are in step, or when a fix turns up downstream.
---

# Ripple a change outward

[config/branches.toml](../../../config/branches.toml) defines the branches and
checks. [The tool guide](../../../docs/tooling/ripple.md) describes every step.

```text
decomp --export--> source --merge--> engine --merge--> new-world --merge--> new-world-ironfist
                     +--export--> classic
pol --export--> source-pol --export--> classic-pol
```

Start a reconstruction, text, matching tool or export fix on
`decomp-gold-2.1-buka`. The generated `source-*` and `classic-*` never take hand
edits. Small C++ cleanups and stronger types go to `engine-gold-2.1-buka`; keep
the original behavior, bugs and file formats there, and put a fix of an original
bug behind `HOMM2_FIX_BUGS`, off by default. Large refactors and work on the platforms
belong on `new-world`, Project Ironfist on `new-world-ironfist`. Send a fix found
downstream to the branch that owns the affected behavior.

## Order

1. Run `homm2 ripple status --fetch` inside `nix develop .#build` in the decomp
   checkout.
2. Publish the change on its owning branch. For decomp work, run `export`,
   `merge engine`, `merge new-world`, `merge new-world-ironfist` and
   `export classic`. For a published engine edit, run the two merges after it.
   Each step needs its upstream pushed before `--push`.
3. After a change on `decomp-pol-2.0`, run `export source-pol`, then
   `export classic-pol`. `source-ironfist` and planned branches are reported. Do
   nothing to them.
4. Finish with `homm2 ripple status --fetch`. It exits 0 when all branches are
   level.

## Source (export)

In a clean checkout of the `decomp-gold-2.1-buka` branch itself, with both
original programs staged:

```sh
nice -n 19 homm2 ripple export          # check, generate and build a fresh clone
nice -n 19 homm2 ripple export --push   # the same, then a fast-forward push
```

It runs `homm2 build verify` for the game and the editor before it generates
anything, because the generated source needs a current compiler and cannot show
exact bytes itself. Then a fresh clone has to build both programs in Russian and
English. On a failed build the local source branch is put back and the clone
stays under `build/ripple/export-*/clone`: find the cause there, fix it on decomp
and export again. `export classic`, `export source-pol` and `export classic-pol`
generate and build their branch the same way, without the byte-exact check.
Never commit to a generated branch.

## Engine, New World and Ironfist (merges)

```sh
homm2 ripple merge engine --push
homm2 ripple merge new-world --push
homm2 ripple merge new-world-ironfist --push
```

Omit `--push` for a local run. All three branches are hand-edited. On a conflict,
resolve it in `build/ripple/merge-<branch>`, commit there and repeat the command
for the checks and the push.

- Keep the intent of both changes. Adapt a source fix to the refactored code
  instead of taking one side.
- The receiving branch keeps its `README.md` and `AGENTS.md`. When the command says
  that the upstream changed one, carry over by hand what applies.
- New World has no scenario editor, Windows network code, vendored sound and
  movie headers or Ninja build. Delete such a file again when a merge brings a
  change to it, and look whether the SDL3 platform layer needs the same fix.
- Never replace a whole branch with the exported tree.

## Never

- Edit or commit to `source-*` or `classic-*` by hand.
- Open a pull request without `--base`. GitHub's default branch is the generated
  `source-gold-2.1-buka`.
- Force-push a branch of the graph, or push one around `homm2 ripple` before its
  checks have run.

## Report

Per edge: what moved and from which commit to which (`old..new`, pushed or
local), the checks that ran and their result, and what is still behind and why
(a conflict waiting in `build/ripple/...` or a failed check). End with the last
`homm2 ripple status` output.
