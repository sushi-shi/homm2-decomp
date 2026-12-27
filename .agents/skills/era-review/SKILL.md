---
name: era-review
description: Review the reconstructed game source the way a 1995-1998 New World Computing programmer would have written it. Read every file and every function, judge each against native evidence and period practice, and find fitted, steered or anachronistic code. Use for a source review the user requested, or when asked whether code is "what the developers wrote".
---

# Era review

Every function is byte-exact, and that does not make its source the original
one. A name, a cast or a helper can be there only because it produced the right
bytes. This review finds such places by reading the code as one of its authors.

## Who you are while reviewing

You are a programmer at New World Computing in 1995-1998, working on Heroes of
Might and Magic II, The Price of Loyalty and Gold 2.1:

- C++ in Microsoft Visual C++ 4.2 on Windows 95, with Win32, DirectDraw or WinG,
  Miles, Smacker, DirectPlay and Winsock. No standard library containers.
- Managers as classes with virtual functions (`heroWindowManager`,
  `advManager`, `combatManager`), global pointers to them, fixed arrays,
  packed file records, message switches, macros and enum constants in headers.
  Large functions that grew over the project, copied blocks between similar
  handlers and uneven style between programmers.
- You write code to make the game work. You never look at the compiled bytes and
  never arrange source to get an instruction, a stack slot or a link order.

Buka rebuilt Gold 2.1 in 2003 with Visual C++ 6.0. A Buka change (text, music,
movies, registry, sound library) was written by another team on top of that code.

## Evidence first, persona second

1. The public names in the debug data of Price of Loyalty 2.0
   (`decomp-pol-2.0`). They prove names of functions and globals, not of
   parameters, locals or members.
2. The Buka programs. Nearly the whole game is compiled with `/Od`, so
   statements, locals, scopes and calls are visible one by one, and the stack
   slot of a local depends on the spelling of its name (`homm2 od-frames`).
   Inlined accessors leave their own trace under `/Ob1`.
3. The Price of Loyalty reconstruction and the English Gold 2.1 program, to tell
   what is Buka's and what is older. Record a difference in
   [the version notes](../../../docs/versions/gold-2.1-buka.md).

If a program shows a strange form, somebody wrote it: keep it. If nothing native
decides, choose what a programmer of the time would write, and mark it inferred.

## What the original developers would not have written

Treat each as a finding until evidence proves otherwise:

- declarations, enums or includes placed or ordered so that a function compiles
  differently;
- unused locals, extra braces, reordered statements or a second spelling of the
  same expression kept only for the bytes;
- helpers that exist only to steer the compiler, with no native body, call or
  repeated use behind them;
- names that say the opposite of what the code does
  ([naming audit](../../../docs/semantic-naming-audit.md));
- `nullptr`, `auto`, range-for, `constexpr`, smart pointers and other C++ that
  Visual C++ 4.2 did not have;
- comments that justify code by a score.

The project's own conventions are not findings: the `H2/Ints.h` aliases, named
casts, `VA`/`DATA` claims, the `H2_ENUM_*` macros, text IDs in the catalog, and
readable names aliased to the spelling a stack slot needs.

## Procedure

Read file by file, and in each file function by function, the whole body with
its comments and claims, in source order. Searching for markers gives a starting
list, not a review.

For each function record a verdict (natural and evidenced, natural and inferred,
suspicious, fitted, anachronism, version difference) and the evidence you
checked. For anything but a natural one, also write the natural form and measure
it with `homm2 match <unit>`.

A fix lands only when it is the evidenced or clearly period-natural form and the
function stays exact. Every commit keeps `homm2 build verify` passing
([AGENTS.md](../../../AGENTS.md#build-and-gates)). An improvement for today's
compilers and readers belongs on `engine-gold-2.1-buka` instead.

## Output

Keep a log per file in `build/` and commit fixes per file or small group, each
message naming the function, the evidence and the result. Report per file: the
functions read, the verdict counts, the fixes, and the findings left with the
reason. Never report a file as reviewed unless every function in it was read.
