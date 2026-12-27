# Heroes of Might and Magic II — Gold 2.1 (Buka) source, reading view

The generated C++ source of the Buka release of Heroes of Might and Magic II
Gold 2.1 (`HMM2PL.exe`) and its scenario editor (`EDT2PL.exe`, `src/EDITOR/`)
with their text written out in Russian. Every text reference of the source
tree is replaced by the Russian string the retail program shows, as readable
UTF-8. Code is that of `source-gold-2.1-buka`, with the original integer-enum
and name-mangling model.

## Branches

```text
decomp-gold-2.1-buka
    | export
    v
source-gold-2.1-buka ----> classic-gold-2.1-buka
    | merge
    v
engine-gold-2.1-buka
    | merge
    v
new-world
    | merge
    v
new-world-ironfist
```

| Branch | Contents |
| --- | --- |
| [`decomp-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-gold-2.1-buka#branches) | The reconstruction of the Gold 2.1 (Buka) game and scenario editor, byte-identical, with its evidence and tools |
| [`source-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/source-gold-2.1-buka#branches) | The same source without the tools, in English and Russian. Generated from the branch above. |
| [`engine-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/engine-gold-2.1-buka#branches) | Small C++ improvements. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm2-decomp/tree/new-world#branches) | Large refactors and the native port: Linux, Windows and the browser |
| [`new-world-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/new-world-ironfist#branches) | Project Ironfist on the native port |
| [`source-ironfist`](https://github.com/sushi-shi/homm2-decomp/tree/source-ironfist#branches) | The first port of Project Ironfist, replaced by the branch above |
| [`decomp-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/decomp-pol-2.0#branches), [`source-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/source-pol-2.0#branches) | The reconstruction of Price of Loyalty 2.0 (1997) and the source generated from it |
| [`classic-gold-2.1-buka`](https://github.com/sushi-shi/homm2-decomp/tree/classic-gold-2.1-buka#branches), [`classic-pol-2.0`](https://github.com/sushi-shi/homm2-decomp/tree/classic-pol-2.0#branches) | Copies of the two sources for reading, with plain integer enums. The Gold one has its text in Russian. |

A change starts on the branch that owns it and reaches the ones below it in
this order. [How changes move between branches](https://github.com/sushi-shi/homm2-decomp/blob/decomp-gold-2.1-buka/docs/tooling/ripple.md)

## Reading, not building

This view is for reading. Its strings are UTF-8, while the retail program
stores them as Windows-1251, and it carries no build files. To build, use
`source-gold-2.1-buka`, which keeps the text in an English and Russian catalog
and compiles either language.

## Regeneration

`decomp-gold-2.1-buka` generates this branch with `homm2 clean --classic-from`
and `--classic-russian` from `source-gold-2.1-buka`. Make source changes there
and regenerate; do not edit this branch by hand.

## License

Original project contributions are dedicated to the public domain under
[CC0 1.0](LICENSE), to the extent of the contributors' rights. This does not
grant rights to New World Computing's or Buka's game or to the Microsoft, RAD
Game Tools or other third-party material it uses. Game assets are not included.
