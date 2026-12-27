# Native port

A change passes through the branches in this order:

```text
decomp-gold-2.1-buka -> source-gold-2.1-buka -> engine-gold-2.1-buka -> new-world -> new-world-ironfist
```

`new-world` is the portable Gold 2.1 line. Platform, localization and runtime
changes belong there and flow onward to this branch, `new-world-ironfist`, which
adds Project Ironfist.

Bugs of the original are [optional fixes](optional-fixes.md). What differs with
and without them is in [retail-divergences.md](retail-divergences.md).

```text
include/PLATFORM/          interfaces
include/PLATFORM/WIN32/    Win32 declarations used by the game
src/PLATFORM/WIN32/        Win32 translation
src/PLATFORM/SDL3/         native SDL3 implementation
```

All 97 game translation units compile directly. There are no override units.

## Run

The native build needs an installed copy of the game data:

```sh
HOMM2_DATA=/path/to/heroes2 nix run .
```

On this branch, install the pinned Ironfist
resource payload into the same writable game directory first:

```sh
nix run .#ironfist-resources -- /path/to/heroes2
```

`HOMM2_DATA` wins when it is set. Surrounding blanks, one pair of surrounding
double quotes (cmd keeps them in `set HOMM2_DATA="C:\Games\Heroes II"`) and a
trailing separator are removed. Otherwise the engine looks for a directory
holding both `DATA/HEROES2.AGG` and `DATA/HEROES2X.AGG`. It checks the
executable folder, then the current directory. On Linux it also checks
`$XDG_DATA_HOME/homm2`, `$XDG_DATA_HOME/homm2/data` and `~/games/homm2`. Names below the root are matched case-insensitively on every
host, and host paths are UTF-8 (the wide API on Windows). When an archive
cannot be opened, the error names the host path that was tried.

These archives are tested (SHA-256):

```text
7a11c86db8ec8fbf19d810c1f7ebf9d8520f63fbdc42d6f51f7538654004315d  HEROES2.AGG   (GOG, English)
1f3edad1bb88052da50b3fae5d00e8f7e73dd977f356463022aab132b54f4d41  HEROES2X.AGG  (GOG, English)
da08a14cc545f6708bd2b746edd7ea7fa0eb7d0ed26f6e54ab8e6ccb2e735e19  heroes2.agg   (Buka, Russian)
68f12a2ca2dd1a000e1136ad70f38b19116686c2a7a0e9a0860528d998b52afd  heroes2x.agg  (Buka, Russian)
```

Other targets:

```sh
nix build .#homm2
nix build .#homm2-debug
nix build .#homm2-linux
nix build .#homm2-windows
nix build .#homm2-web
```

The Windows package cross-compiles and statically links the SDL3 platform,
libbz2, and minimal FFmpeg: `result/bin` holds `HMM2PL.exe` and `lang/` and
nothing else, and the build fails if a program imports a DLL that is neither
part of Windows nor shipped beside it. No retail Audiere, Miles, Smacker, or
Wing DLLs are required.

`nix build .#checks.x86_64-linux.windows-tests` runs the Windows build's path
tests under Wine. With an installed game,

```sh
HOMM2_DATA=/path/to/heroes2 nix run .#windows-smoke
```

copies `result/bin` into a game folder holding only `DATA/HEROES2.AGG` and
`HEROES2X.AGG`, and checks under Wine and Xvfb that the game reaches its main
menu when started from that folder, from another folder, and with a quoted
`HOMM2_DATA`.

## Install with Nix

The installable package (`packages.x86_64-linux.default`, `nix/game.nix`)
puts a `heroes2-ironfist` launcher (`nix/launch.sh`) on the native program,
with a menu entry and the icon of your copy's Windows program (`HMM2PL.exe`
or `HEROES2W.EXE`). Its `game` may be an installed game folder, the Buka
disc's files, a `.zip`/`.7z`/`.iso`/`.rar` of one, or a folder holding only
that archive (`game = homm2-game;`). `tools/game_data.py` unpacks archives (a
`.rar` with unar, and an archive inside one in turn), finds the folder with
`DATA/HEROES2.AGG` or else unpacks the disc's InstallShield installer that
lists `HEROES2.AGG` with unshield, taking the disc's `Tracks2` music and
`Anim2` movies beside it; it then checks both resource archives (they must parse as AGG
archives; the tested GOG and Buka ones are named) and copies `DATA`, `MAPS`,
`GAMES`, `HELP`, `HEROES2`, `MUSIC`, `TRACKS2` and the campaign texts into the
store, locally and never from a binary cache. The pinned Ironfist resource
payload (`ironfist-resource-payload`) is then installed over that copy with
`scripts/install-ironfist-resources.sh`, as `nix run .#ironfist-resources`
installs it into a writable folder. Without `game` the launcher runs on
`HOMM2_DATA` or the folders the program searches, which must already hold
the Ironfist resources.

The launcher sets `HOMM2_DATA` to the store's copy and `HOMM2_USER_DATA` to
`$XDG_DATA_HOME/homm2/<stateName>`, unless they are set already. Ironfist's
`stateName` is `ironfist`, so its XML saves stay apart from the Gold port's
`$XDG_DATA_HOME/homm2/homm2`. `HOMM2_USER_DATA` is honoured by the program
itself: saved games, high scores, `HEROES2.CFG`, the display and language
settings and crash reports go there instead of SDL's preference folder. The
store copy is read-only and never written. The package overrides as
`.override { game = ...; locale = "ru"; stateName = "..."; }`; the module's
options (`programs.homm2.game`, `.locale`, `.package`, and `.edition`, which
is `ironfist` here and `gold` on `new-world`) do the same. The bare program stays
available as `nix run .#native`.

## Web

The WebAssembly build cross-compiles SDL3, libbz2, and a minimal FFmpeg. Game
data is kept outside the Nix store:

```sh
HOMM2_DATA=/path/to/heroes2 nix run .#web
```

The launcher packages the installed data, opens a local server, and stores the
web bundle under `~/.cache/homm2-web`. Set `HOMM2_WEB_OUTPUT` to change it.

## Current platform

Linux uses a 32-bit SDL3 build. The 32-bit target preserves retail pointer
width and packed layouts. Additional systems belong under `PLATFORM`.

Video, input, audio, and cinematics use the platform layer. Network transports
are not supported yet.

The legacy renderer can perform several low-level blits while temporarily
drawing and restoring the software cursor. Those blits update the platform
framebuffer, but the completed result is presented only once by the owning
high-level screen blit. This keeps intermediate cursor and sprite composition
out of the visible SDL frame while preserving the original scrolling source
rectangle.

## Instrumented native checks

`nix build .#homm2-sanitized` builds the native game and runs CTest with
AddressSanitizer and UndefinedBehaviorSanitizer. This check is also included in
`nix flake check`. Sanitizer findings fail the run; address, alignment, and
integer-undefined-behavior diagnostics are not suppressed.

For a local build, configure a separate build directory:

```sh
cmake -S . -B build/sanitized -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DHOMM2_SANITIZERS=ON
cmake --build build/sanitized
ctest --test-dir build/sanitized --output-on-failure
```

Run the instrumented game with installed resources to check gameplay paths;
the asset-free CTests do not exercise a complete game. Windows and Web retain
their own build checks; this option supports native GCC and Clang only.

## Display controls

The game keeps its 640×480 logical surface. Use these shortcuts while playing
or in a game dialog; the window title shows the current settings:

| Shortcut | Setting |
| --- | --- |
| F4 | Toggle borderless desktop fullscreen |
| Shift+F4 | Cycle nearest, linear, and integer scaling |
| Ctrl+F4 | Toggle VSync, when the render driver supports it |

Nearest and linear modes preserve the aspect ratio with borders. Integer mode
uses whole-number scaling; windows smaller than the logical surface may crop
it, so resize the window or select another mode to see the whole game.
Mouse input follows the current presentation transform. Changing modes preserves
the screen buffer, palette, and composed software cursor. Holding F4 performs
one change per press. Shift takes precedence if both Shift and Ctrl are held.
F1 help keeps the current display mode; only the TCP setup, assertion and
shutdown messages leave fullscreen.

Settings are saved in `HEROES2.DISPLAY` beside the user's `HEROES2.CFG`; the
retail binary configuration format is unchanged. Delete that text file to reset
scaling/VSync and fall back to the legacy fullscreen preference. Malformed files
are ignored. A valid file has this format:

```text
H2DISPLAY 1
fullscreen 0
scaling nearest
vsync 0
```

Native startup restores fullscreen when the window system accepts it. Browsers
start windowed because fullscreen requires a user gesture; use F4 after starting
the game. A denied fullscreen/VSync request is logged and keeps the available
mode. Web preferences use the existing browser storage mechanism; saving this
small preference file does not itself acknowledge durable IndexedDB persistence.
The browser can restore its canvas backing store after SDL's fullscreen resize
callback. Presentation checks the final canvas dimensions against SDL's pixel
size and reconciles a mismatch before drawing, preserving the viewport and
mouse-coordinate mapping when CSS scales the canvas to fit the page.

The `display_settings` CTest exercises the production SDL backend with its dummy
render driver: repeated fullscreen transitions, all three scaling policies,
resizing above/below the logical size, outside-border mouse mapping, device
reset, cursor/palette frame preservation, F4 repeat suppression, preference
round trips, and malformed preference files. Driver-specific display behavior
still needs testing on the intended desktop/browser.

## Deterministic input replay

The SDL3 host can replay timestamped framebuffer input without coupling the
parser or clock to SDL. Set `HOMM2_INPUT_REPLAY` to a UTF-8 text file. Each
non-comment line begins with a millisecond offset and one of these actions:

```text
0 move 320 240
20 left-down 320 240
40 left-up 320 240
60 key-down Return
61 key-up Return
80 text Привет
```

Mouse actions are `move`, `left-down`, `left-up`, `right-down`, and
`right-up`; their coordinates are in the 640x480 logical framebuffer. Key
names use SDL's key-name vocabulary. Quote names containing spaces, such as
`key-down "Left Shift"`, and send the matching `key-up` event after the chord. Blank lines and lines beginning with `#`
are ignored. Timestamps must be nondecreasing, and events sharing a timestamp
retain file order. A malformed line rejects the complete new replay and is
reported with its line number instead of being silently skipped.

The parser and wrapping-millisecond scheduler are covered by the
`input_replay` CTest. A headless gameplay test can therefore run the ordinary
binary under Xvfb with a checked-in replay and compare an independently chosen
observable result such as a save, log record, or screenshot. The explicit
[retail gameplay round-trip check](gameplay-checks.md) runs two real game
processes and checks replacement, save bytes and complete frame captures.

Keypad movement preserves the original physical keypad scan codes with Num Lock
on or off. Replay accepts SDL names such as `Keypad 1`, `Keypad 8`, and
`Keypad +`, independently of the dedicated navigation keys.
