# HoMM2 Buka reconstruction

Byte-matching C++ reconstruction of Buka's Gold 2.1 Windows `HMM2PL.exe`
(`config/retail/targets.json`), built with the pinned Visual C++ 6.0 SP5
toolchain. Retail bytes are the authority. Every function and data byte
matches, and both the game and the scenario editor (`EDT2PL.exe`, the second
image: `homm2 --image editor`, [docs/editor.md](docs/editor.md)) link
byte-identical to retail.

**Target MAX, not CUR (standing rule).** The score goal is each function's MAX for its current source. A CUR dip on a function whose own source did not change (TU state, handle or register tie-breaks caused by edits elsewhere) is expected noise: do not chase it, do not block a push on it, and never add declarations or other source just to steer it back; name it in the commit message and move on. Only a source edit that lowers a function's own MAX needs a justification.

## Shared game sources

Choose the first branch that owns the change.

- `decomp-gold-2.1-buka` (this branch) owns the reconstruction, original source
  facts, matching tools and exporter. Keep both programs byte-exact. Bring a
  reconstruction fix found downstream back here first.
- `source-gold-2.1-buka` is a read-only export. A fresh clone must build the
  game and the editor in both languages. Never target it with a hand edit. It is
  GitHub's default branch, so name yours in a clone (`git clone --branch`) and in
  a pull request (`gh pr create --base`).
- `engine-gold-2.1-buka` takes small, hand-written C++ improvements and stronger
  types. Machine code may change. Preserve Gold 2.1 behavior, including bugs,
  and compatibility with maps, saves, campaigns and network peers. Fixes of
  original bugs go behind `HOMM2_FIX_BUGS`, which is off by default; check both
  settings and add the fix to that branch's `docs/optional-fixes.md`.
- `new-world` owns large refactors and the native port (Linux, Windows,
  browser). Preserve the original gameplay; its `docs/retail-divergences.md`
  lists what differs on purpose.
- `new-world-ironfist` carries Project Ironfist on `new-world`.

Follow [config/branches.toml](config/branches.toml) with
[`homm2 ripple`](docs/tooling/ripple.md) and the
[ripple skill](.agents/skills/ripple/SKILL.md). Run `export`, `merge engine`,
`merge new-world`, then `merge new-world-ironfist`. Publish each step before the
next. Preserve downstream edits when resolving a merge. A published engine
change needs only the steps after it.

`classic-gold-2.1-buka` is the generated source with plain integer enums and its
text written out in Russian; `homm2 ripple export classic` makes it from the
source branch. `decomp-pol-2.0` is another edition with its own compiler and
tools, from which `export source-pol` and `export classic-pol` make its two
branches. `source-ironfist` stays as the first port of Project Ironfist was.
Commit and staging rules are in [docs/workflow.md](docs/workflow.md#git).

## Build and gates

- Work inside `nix develop .#build` in the assigned worktree (`HOMM2_DIR`
  resolves there; `HOMM2_JOBS` caps parallel work). Run `homm2 build` after any
  source, claim, config or tooling change; run `homm2 delink` first after a
  claim, signature or data-owner change.
- Every commit keeps `homm2 build verify` passing (every function and data byte
  exact, both linked images byte-identical) and `homm2 clean --verify`
  building the generated tree. Never weaken a gate to pass it.
- `homm2 build verify` includes `homm2 verify behaviour`, the game-behaviour
  tests (`scripts/homm2/verify/behaviour/`). They assert retail behaviour, so
  change one only on purpose.
- The README status block is generated (`homm2 verify readme`); never edit
  it by hand. `homm2 verify bank` updates the score ledger
  ([score tracking](docs/match-status.md)).

## Source rules

- Ordinary C++ with real types. No decompiler output, byte blobs, naked
  assembly, dummy bodies, address masking, C-style casts, or compiler-state
  steering in retained source; game code uses the `H2/Ints.h` aliases.
- One TU is `src/<TIER>/<TU>.cpp`. A class and its unit's free functions are
  declared in one camelCase header (`include/SOURCE/hero.h`), a unit without
  a class in `include/<TIER>/<TU>.h`, shared types in camelCase `*Types.h`.
  Functions are in retail-RVA order, marked `VA(...)`,
  globals `DATA(...)`, vtables `VTBL`/`VTBL2`. Data identities, types and
  initializers come from retail bytes and their code users.
- Compiler profiles live in `config/units.toml`; changing one needs
  retail-backed evidence.
- Comments describe behaviour or an enduring codegen fact, never queue state,
  scores, maxima or how a match was achieved.
- What a score or retained MAX proves: [evidence](docs/workflow.md#evidence).
- The full rules: [source](docs/workflow.md#source-rules) and
  [data and linking](docs/workflow.md#data-and-linking).

## Layout

| Path | Contents |
| --- | --- |
| `src/{BASE,SOURCE,EDITOR}`, `include/` | reconstructed source, resource scripts and owner headers |
| `imports/`, `locales/` | reviewed import ABI, text catalogs |
| `vendor/` | third-party SDK headers (Audiere, Miles, Smacker, WinG) |
| `config/`, `config/retail/`, `config/reviews/` | build contracts; retail facts; review ledgers |
| `scripts/homm2/` | tooling; keep `homm2.core.usage.logged` on entry points (`homm2 audit usage`) |
| `docs/`, `docs/patterns/` | reference docs; measured compiler mechanisms |
| `build/` (ignored) | retail images, toolchain, Wine prefix, generated files |

## Skills

`.agents/skills/` (linked from `.claude/skills`): `ripple` for carrying a change
to the other branches, `era-review` for judging whether code is what the
developers wrote, `matcher` for reconstruction, `permute` for compiler-state
experiments, `orchestrator` for parallel lanes with serial integration.
