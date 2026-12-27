# Deriving a clean source tree

The matching tree carries scaffolding that exists only to prove the source
reproduces retail object code: RVA annotations (`VA`, `DATA`, `VTBL`), delinker
metadata (`DATA_COMPGEN`), codegen steering hacks (`OD_STEER`, `OR_STEER`), the
frozen retail file/line operands threaded through every allocation, and the
dual-build enum machinery (`H2_ENUM_*`).

All of it is load-bearing for matching and none of it belongs in anything else
built from this source. Most comments also describe reconstruction evidence, so
the generated tree omits comments entirely.

```sh
homm2 clean --out build/clean            # generate
homm2 clean --out build/clean --verify   # build
homm2 clean --out build/clean \
  --publish source-pol-2.0                                  # publish source branch
homm2 clean \
  --classic-from ../source-pol-2.0 \
  --publish-parent decomp-pol-2.0 \
  --out build/classic --publish classic-pol-2.0             # publish classic branch
homm2 clean \
  --classic-from ../source-gold-2.1-buka \
  --classic-russian \
  --publish-parent decomp-gold-2.1-buka \
  --out build/classic-gold --publish classic-gold-2.1-buka  # readable Russian
```

`homm2 ripple export` runs the source publication with its checks: both
programs byte-exact here, then both built from a fresh clone of the result, and
`--push` to publish it. [Moving changes between branches](tooling/ripple.md)
describes it and the branches downstream.

## Why it is safe

Metadata and codegen-steering rules reproduce the *production* expansion of
their macros — the expansion the pinned MSVC already performs when building matching
objects. The enum rules deliberately select the strict typed branch. Keep the
rule table and its regression tests in step with `include/match.h`,
`include/Domains.h` and `include/H2/Macros.h`. The tree omits `match.h` and
`H2/Macros.h` and every `#include` of them; an `#include <match.h>` becomes
`#include <H2/Ints.h>`, which keeps the integer aliases.

Selecting the typed branch is the one choice the generator makes. Generated
conversions in `GENERATED_PATCHES` bridge the few integer-only expressions
that remain in the matching source.

Every patch declares how many sites it expects to hit, and any other number ends
the run naming the file. Strict typing conversions move directly into the
reconstructed Gold/Buka source whenever that change remains byte-exact; only
the proven codegen-sensitive cases stay in the generated patch table. That
table also carries the two narrow modern-build compatibility shims: the
pre-const DirectPlay input-string signature and Audiere's missing C string
header include.

Nothing the generator does changes what the game *does*. The clean tree targets
Win32 exactly as retail did, so there is nothing to adapt — only scaffolding to
resolve away.

The verifier reports, but does not promote, `-Wformat-security`. Retail contains
two-argument `sprintf(destination, text)` calls whose safe replacement changes
behavior when `text` contains a percent conversion. The exact and generated
historical trees retain that behavior; the portable `new-world` branch replaces those calls and
treats this diagnostic as an error.

The lexer distinguishes comments from string and character literals, matches
balanced parentheses, and removes comments without joining adjacent tokens.
Macro arguments are transformed recursively, innermost first.

Two self-checks run after generation and fail the run:

- no comment or scaffolding macro survives anywhere in the output;
- no construct expanded to nothing while stranding its punctuation. A `VTBL(...)`
  used to leave a bare `;` behind. This is measured as a delta against the input,
  because a lone `;` is also legitimate — the game writes `if (easy) ;` to leave
  a branch of an if/else chain empty.

Generation also fails closed before recursive deletion. Output inside the
repository must be a child of `build/`; every existing output directory must
carry the generator marker from a previous run; and a Git worktree is never a
valid output target.

## What it produces

| Construct | Becomes |
|---|---|
| `DATA_COMPGEN(addr, name, value)` | `value` |
| `IDX(x)`, `HAS(f,b)`, `BIT(x)` | the typed expression |
| `VA(...)`, `DATA(...)`, `VTBL(...)` | deleted |
| `SIZE(type, bytes)` | deleted |
| `H2_ENUM_*` declarations and helpers | typed declarations and compact shared operator macros |
| `H2_ALLOC_AT` / `H2_FREE_AT` / `H2_ASSERT` | `H2_ALLOC(n)` / `H2_FREE(p)` / `H2_ASSERT(c)` |
| `H2_CONST` | `const` (empty only for the exact retail compiler view) |
| `H2_UNUSED(name)` | `name [[maybe_unused]]` |
| `H2_RETAIL_INLINE` | deleted (retail-only weak-emission hint) |
| `H2_ZERO_INIT` | `{}` (retail keeps its original `{0}` spelling) |
| `RETAIL_FILE`, `#line N` | deleted; `__FILE__` where a file operand remains |
| `OD_STEER(x)`, `OR_STEER(x)` | `x` |
| `__declspec(dllexport)`, `register` | deleted |
| `OVERRIDE` | `override` |
| `__cdecl`, `__stdcall`, `__fastcall` | preserved |
| `// ...`, `/* ... */` | deleted |
| `localization::Tr("id")`, `locales/*` | preserved in source; Russian UTF-8 literals in classic |
| `#define readable storage // frame-slot spelling` … `#undef readable` | deleted; the function keeps the readable name |
| `#define readable storage // spelling fixes .bss order` | deleted; a definition spelled `storage` takes the readable name |
| `#if H2_RETAIL_COMPILER` blocks | deleted with their retail-only spellings |
| `#ifdef HOMM2_EDITOR` blocks | preserved; the editor build defines `HOMM2_EDITOR` |
| `src/EDITOR/EDT2PL.rc` | comments and the retail icon deleted; Windows-1251 escapes become UTF-8 text under code page 65001 |

The matching source keeps readable names and aliases them to the spellings
VC6's name hashes need: an `/Od` function's frame-slot order and a unit's
`.bss` order. A frame-slot group must bracket exactly one function, be
`#undef`'d right after it, and alias only that function's locals; a malformed
or unclosed group, or a marked line that is not a plain alias, fails the
export. The residue check fails if a `#define` or `#undef` of an aliased name
survives. Ported from the HoMM1 exporter (`scripts/homm1/clean/source.py`).

Source Gold retains build-time locale selection: `./build.py --ru` (default)
or `./build.py --en`, with independent objects and executables under
`build/<locale>/`. `--target game` (default), `editor` or `all` selects the
program. The root Ninja graph builds Russian; `build-en.ninja` builds
English. Both regenerate disposable literal compiler inputs when source,
headers, or catalogs change. `nix build` and `nix build .#game-en` package those
same builds; `.#editor`, `.#editor-en`, `.#all` and `.#all-en` package the
scenario editor and both programs. No runtime lookup or matching tools are added to the source tree.

For classic Gold, `--classic-russian` reads the catalog from the source worktree
being exported, not the current decomp checkout. It resolves every ID and
decodes high-byte octal as well as legacy hexadecimal escapes into UTF-8 Russian;
controls and packed NUL separators remain escaped.

Retail threaded a frozen source path and line number through every allocation so
its leak tracker could name the site. The clean tree keeps the tracking and lets
the compiler supply `__FILE__`/`__LINE__`, which is both accurate and free.

The branch carries `include/`, `src/` (with the game's `src/SOURCE/HMM2PL.rc`
and the editor's `src/EDITOR/EDT2PL.rc`), vendor SDK headers,
import definitions, `build.ninja`, and a standalone Nix flake. The Ninja graph
builds `build/<locale>/HMM2PL.exe` and, as its `editor` target,
`build/<locale>/EDT2PL.exe` for 32-bit Windows with Clang at `-O0`, x87
floating point, and LLD. The compiler runtime is linked statically. The editor
compiles every unit `config/units.toml` links into it (`images` naming
`editor`): its own `src/EDITOR/` units, the editor-only `BASE/icon2bsd` and
`BASE/tile2bs`, and the shared units again with `HOMM2_EDITOR` defined, which
also compiles the music flags inside `BASE/Midi` as the editor's BASE library
did. Each program's resources compile with `llvm-windres` and link into it.
The matching build's per-unit VC6 profiles, including the editor's `/Ob2` rule
(`homm2.manifest.unit_flags`), do not apply: every generated unit compiles
with the same Clang flags.

The matching toolchain, delinker, objdiff plumbing, and MSVC are absent. A direct
Ninja build requires Ninja, Clang, LLD, LLVM dlltool, and a 32-bit MinGW
toolchain. Nix supplies all of them:

```sh
nix build
cp result/HMM2PL.exe result/run-game.sh /path/to/installed/game/
cd /path/to/installed/game
./run-game.sh
```

The runner creates `.wineprefix` beside the game on first use. Set
`HOMM2_WINEPREFIX` to use another prefix. On Niri it also opens the game as a
640×480 floating window.

`--publish` accepts only a generated source checkout and either creates a new
generated branch or advances a branch whose tip already carries the generator
provenance marker. It refuses dirty generated worktrees, stages only generated
project files, and records unchanged output with an empty descendant commit
instead of rewriting published history.

`--publish-parent` decouples content provenance from branch ancestry. Classic
trees are transformed from their clean source sibling but are anchored directly
to the matching decompilation commit, preserving the documented branch graph.

The verifier invokes the generated flake's pinned Nix build of `.#all`, which
in turn runs the generated Ninja graph with the correct MinGW/Clang cross
environment. Every game translation unit, including portable replacements for
the two old inline-assembly units, must compile and link into `HMM2PL.exe`,
and every editor unit into `EDT2PL.exe`.

## Type information is preserved, not discarded

The matching tree must spell each enum domain as a plain integer, because that
is what the pinned MSVC lowers identically to retail. But it already carries the
properly typed variant behind `#if H2_STRICT_ENUMS` — for example
`OppositeCampaignSide` is `1 - side` in production and a typed ternary in the
strict build.

The generator resolves those conditionals to the **typed** branch, so the clean
tree gets real `enum class` domains and the game's own typed logic rather than
integer arithmetic that happens to work:

```cpp
enum class CampaignSide : i32 { CAMPAIGN_ROLAND, CAMPAIGN_ARCHIBALD };
using enum CampaignSide;

inline CampaignSide OppositeCampaignSide(CampaignSide side) {
    return side == CAMPAIGN_ROLAND ? CAMPAIGN_ARCHIBALD : CAMPAIGN_ROLAND;
}
```

Struct fields keep their retail width through `H2EnumStorage<Enum, Storage>`,
which presents the enum type while retaining each audited field width.

## Classic view

`--classic-from` keeps the supplied clean project's sources and changes only
their type presentation. The classic tree builds like its source: `nix build`,
`nix build .#editor` and `.#all`, or `python3 build.py`. It has no catalog, so
there is no English build, and no Visual Studio solution, which offers both
languages. Domains reconstructed through `H2_ENUM_CLASS_*` become anonymous enums
with integer typedefs, packed fields become their proven storage type, and
strict-only index, storage, and operator helpers disappear.

The domain widths come from the matching tree, including split domains whose
public type is `i32` but whose serialized fields are narrower. Remaining scoped
enums become integer typedefs with prefixed constants, avoiding name collisions
without requiring `enum class`. Inline assembly is copied unchanged.

With `--classic-russian`, retail `\\xNN` byte escapes inside literals are decoded
as Windows-1251 and rendered as ordinary Russian text in UTF-8 C/C++ files. This
keeps the source readable both locally and on UTF-8-only source hosts such as
GitHub. The classic `build.py` writes every such letter back as the escape of its
Windows-1251 byte, in the copies under `build/ru/localized/` that it compiles.

`MapTriggerCode` is a class on the typed side of the matching source. The classic
view takes the integer side of that `#if` from the matching tree
(`CLASSIC_INTEGER_SIDES`), so it has to be generated in the checkout that its
source was exported from. `homm2 ripple export classic` checks this.
