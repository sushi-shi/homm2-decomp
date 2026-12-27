# Moving changes between branches: `homm2 ripple`

## Where changes start

| Change | Branch |
| --- | --- |
| Correct the reconstruction, recover a name, change a text, improve the matching tools or fix the export | `decomp-gold-2.1-buka` |
| Improve the shared C++ in small steps, introduce stronger types | `engine-gold-2.1-buka` |
| Reorganize whole subsystems, work on Linux, Windows or the browser | `new-world` |
| Work on Project Ironfist | `new-world-ironfist` |

`source-gold-2.1-buka` is generated and read-only.

**Engine keeps Gold 2.1 compatible.** It still builds the Windows game and the
scenario editor. Keep hand edits small. A stronger type or a simpler loop may
change the machine code, but a saved game, map or campaign must still load and
the same inputs must give the same result, down to the random numbers drawn. A
targeted bug fix goes behind an opt-in compile-time switch with the original
path as the default; check both settings.

**New World preserves the original gameplay.** It replaced the Windows drawing,
sound, movie and input code with one SDL3 platform layer. It has no scenario
editor, and network games do not work in it. The original defects it corrects are
listed in its `docs/retail-divergences.md`.

```text
decomp --export--> source --merge--> engine --merge--> new-world
   |                                   |                 |
   +--report--> Price of Loyalty       +-- Ironfist*     +-- Ironfist
   +--report--> classic
```

An asterisk marks a planned branch. [config/branches.toml](../../config/branches.toml)
defines each step, and the [ripple skill](../../.agents/skills/ripple/SKILL.md)
is the short procedure.

```sh
homm2 ripple status --fetch
homm2 ripple export --push                     # decomp to source
homm2 ripple merge engine --push               # source to engine
homm2 ripple merge new-world --push            # engine to New World
homm2 ripple merge new-world-ironfist --push   # New World to Ironfist
homm2 ripple status --fetch
```

Run these from a checkout of `decomp-gold-2.1-buka`. Without `--push` a step
stays on your machine. Start below the branch that owns the change: an edit
already published on engine needs only the last two merges. If somebody finds an
error in the reconstruction further down, correct it on decomp and run them all.

## Former branch names

| Before | Now |
| --- | --- |
| `port` | `new-world` |
| `port-ironfist` | `new-world-ironfist` |
| (none) | `engine-gold-2.1-buka`, started at the source commit `98dbc423b` that `port` had merged last |

If you have one of the old branches in a clone, rename it and point it at the
new one. This keeps your own commits:

```sh
git fetch origin --prune
git branch -m port new-world
git branch --set-upstream-to=origin/new-world new-world
```

Links to `github.com/sushi-shi/homm2-decomp/tree/port` lead to the new name. A
Nix reference does not: write `github:sushi-shi/homm2-decomp/new-world` in place
of `github:sushi-shi/homm2-decomp/port`.

## The graph

`[branch.KEY]` gives a branch its `ref`, or `planned = true` until it exists.
`[[edge]]` joins two branches with a `kind`:

| Kind | Edges | The downstream branch takes upstream's work by |
| --- | --- | --- |
| `export` | decomp -> source | `homm2 clean --publish`: one generated commit on top of the last, recording `Source-Commit: <decomp commit>` ([clean source](../clean-source.md)) |
| `merge` | source -> engine -> new-world -> new-world-ironfist | a Git merge of the upstream tip that keeps downstream work |
| `none` | the other editions, the copies for reading and the first Ironfist port | nothing; reported only |

An export or merge edge lists its checks:

```toml
[[edge.check]]
name = "game and editor, Russian"
run = ["nix", "build", "--no-link", ".#all"]
```

| Step | Checks |
| --- | --- |
| export | `homm2 --image game build verify` and `homm2 --image editor build verify` in the decomp checkout; then `nix build .#all` and `nix build .#all-en` in a fresh clone of the generated source |
| merge engine | `nix build .#all` and `nix build .#all-en` |
| merge new-world, merge new-world-ironfist | `nix flake check`: Linux with and without sanitizers, Windows and its tests under Wine, the browser build, the launcher and the Rust icon decoder |

The generated source has the typed enums and needs a current compiler, so it
cannot reproduce the original programs byte for byte. That is why the export
checks the decomp checkout first (`where = "upstream"`), with the compiler and
the original programs of the build shell. All other checks run as from a fresh
shell: only `HOME`, `USER`, the locale, `TERM`, `TZ`, Nix's own variables and
`CMAKE_BUILD_PARALLEL_LEVEL` pass through, and `PATH` without its `/nix/store`
entries.

## status

```sh
homm2 ripple status [--fetch] [--json]
```

`--fetch` first updates the remote-tracking refs of every branch in the graph
that exists on `origin`. The branch table compares each local branch with
`origin`. The edges are judged on the newer of the two (the local one when they
diverged), so an export that is not pushed yet shows as level on its edge and as
not pushed in the table.

- **export:** the decomp commit that the source tip records against decomp's
  tip, with the number of commits between.
- **merge:** level when the downstream branch contains the upstream tip.
  Otherwise the number of upstream commits it lacks. Their files can still
  differ. If source advances, engine is behind first, and new-world only after
  engine has merged it.
- **none:** where the two last shared history and how far the upstream moved
  since. It never counts as behind.

It exits 0 when every edge is level and nothing is left to push, 1 when
something is behind or not pushed, and 2 on an error.

## export

```sh
homm2 ripple export [--push] [--fetch]
```

Run it inside `nix develop .#build` in a checkout of `decomp-gold-2.1-buka` (the
branch, not a work branch) with nothing uncommitted, and with both original
programs staged (`homm2 init --exe ... --editor-exe ...`). It:

1. refuses, with `--push`, when the decomp commit is not on `origin` yet;
2. brings the local source branch up to `origin`'s when it is missing or behind,
   and refuses when the two diverged or the branch is checked out somewhere;
3. checks that decomp is byte-exact, and stops there if it is not;
4. runs `homm2 clean --out build/ripple/export-<time>/tree --publish
   source-gold-2.1-buka`, which adds the generated commit to the local source
   branch, or changes nothing when it already records this commit;
5. clones the source branch into `build/ripple/export-<time>/clone` and builds
   both programs there in both languages;
6. removes the scratch directory and, with `--push`, pushes the source branch
   as a fast-forward.

When a build fails, the local source branch goes back to where it was, and the
clone stays for inspection. Correct the cause on decomp, in the source or in the
generator (`scripts/homm2/clean`), and export again. The output is also in
`build/ripple/export-<time>.log`.

## merge

```sh
homm2 ripple merge engine [--push] [--fetch]
homm2 ripple merge new-world [--push] [--fetch]
homm2 ripple merge new-world-ironfist [--push] [--fetch]
```

Each command does one step. It checks the receiving branch out in
`build/ripple/merge-<key>`, merges the upstream tip, runs the checks and removes
the checkout. It refuses when the local branch and `origin`'s diverged, or when
the branch is checked out somewhere else. With `--push` the upstream has to be
published already, and the push is a fast-forward after the checks have passed
in the same run.

- **Conflict.** The files are listed and the checkout stays. Resolve them there,
  `git commit`, and repeat the command for the checks. Keep the intent of both
  sides: if source corrects a comparison that engine moved into a helper, correct
  it inside that helper.
- **Files that differ on purpose.** `README.md` and `AGENTS.md` describe their
  own branch. Keep the receiving branch's file and carry over what still applies.
- **Files New World does not have.** It deleted the scenario editor, the
  DirectPlay and Winsock code, the vendored sound and movie headers and the
  Ninja build. When a merge changes one of them, delete it again (`git rm`), and
  look whether the same correction belongs in the SDL3 platform layer.
- **Failed check.** The merge stays local in its checkout. Correct the problem on
  the branch that owns it and repeat the step.

## Tests

`scripts/homm2/workflow/test_ripple.py` builds temporary repositories with a local bare
repository as `origin`. The checks are stubs, so nothing compiles and nothing
goes to the network:

```sh
PYTHONPATH=scripts python3 -m unittest homm2.workflow.test_ripple
```
