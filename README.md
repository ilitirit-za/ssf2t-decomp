# Super Street Fighter II Turbo

Capcom's *Super Street Fighter II Turbo* (CPS2 arcade board, World version 940223), decompiled into C++: the game's
68000 program and its Z80 sound program, running on a model of the CPS2 board, in an SDL2 window, with rollback
netplay. It plays exactly as the arcade board does: the same frames, the same pictures, the same sound.

**No game data is included.** You need your own copy of the game: MAME's `ssf2t` ROM set and the QSound chip's
`dl-1425.bin` (MAME's `qsound.zip` or `qsound_hle.zip`).

## Building

Needs CMake 3.20+, a C++20 compiler (GCC, Clang or MSVC) and SDL2. With Vulkan and `glslc` found, the window also
gets its Vulkan display backend; without them it uses SDL's renderer.

```bash
cmake -S . -B build
cmake --build build -j
```

The executables are in `build/bin`: `ssf2t` (the game), `ssf2t_extract` (the asset extractor) and the headless
runners used by the tests.

Windows: build with MSVC as above (see `.github/workflows/windows.yml`), or cross-compile from Linux with MinGW
(`cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake`).

### Installing

```bash
cmake --install build --prefix ~/.local
```

The game and the extractor go into `bin/`, with the three files the game looks for beside itself: its menu letters
(`font.bmp`), the input display's pictures (`icons.bmp`) and the window's icon (`ssf2t.bmp`). On Linux the launcher
(`ssf2t.desktop`) and the application's icon go into the desktop's menu and its icon theme, so the game is in the
menu with its own picture; on Windows the executable carries the icon in its own resources
(`ports/sdl2/icon/ssf2t.rc`).

## Running

```bash
build/bin/ssf2t_extract path/to/ssf2t.zip assets    # once: the game's data out of your ROM set
build/bin/ssf2t --assets assets
```

`ssf2t_extract` checks the set (every file by its hashes), deciphers the program and writes the game's data into the
folder, which the game then runs from; the ROM set is not needed afterwards. With no assets, a set in a `rom/` folder
beside the game is extracted at its first start. `--rom FOLDER` runs straight from a set.

Escape or F1 opens the options (display, sound, controls, game settings).

## What the window adds

- **Modes:** Arcade Mode, VS Mode, Training Mode, Online and the Colour Editor from a title menu, always on free
  play; the game's own Turbo and Difficulty settings; the boot screens skipped.
- **Training Mode:** infinite health and meter, stage and music choice, the dummy (stand, crouch, jump, walk, record
  and replay eight slots, guard modes and styles, reversals on hit, guard and wake-up), position resets, the readouts
  (damage, inputs, frame data, the game's own boxes) and save states with shortcuts. The panel's options are kept in
  `settings.ini` as the panel is closed, so a session starts where the last one left off; Recording and the
  reversals' answers are a session's own (the recordings themselves are not saved, and what a reversal answers with
  is player 2's character's move list).
- **Colour Editor:** any character's colours (each of its twelve: the six buttons, Start, held, old and computer)
  changed over the character drawn large, in any frame of its animations, from the game's data: pick a colour from
  the palettes or by clicking the character, set its red, green and blue, compare with the game's, undo and redo.
  Custom colours of your own too, as many as you like for each character (New copies the colours shown, Rename
  names them). Saved in the assets' `palettes` folder, drawn over the game's and sent to the other players in
  netplay.
- **Custom colours on the select screen:** hold Select and press Left or Right while choosing a character to step
  through its custom colours (or none: the button's colours, as ever); while Select is held a panel shows the
  colour and the character in it, and nothing is over the game's screen once it is let go. Each player's choice is
  remembered for each character, and used whichever button chooses it. The computer's characters keep the game's
  colours. Works online too.
  Samples to start from are in `samples/palettes` (Ryu's Purple Gi and Sakura): copy them into the assets' folder,
  `cp -r samples/palettes assets/`.
  The mouse works all of it; on the keyboard Tab moves between its parts (the arrows work the one framed), Page
  Up/Down change the character, Home/End the colour, Space plays the animation, `[` `]` step its frames and `,` `.`
  the animations, N finds a frame using the chosen colour, C compares, B changes the backdrop, R/G/U raise red, green
  and blue (with Shift lower them), Delete puts the game's colour back, Ctrl+Z/Y undo and redo, Ctrl+C/V copy and
  paste a colour, Insert makes a custom colour and F2 names it, Ctrl+S saves. A controller works it too (Heavy Punch and Heavy Kick move between the parts).
- **Arcade order:** the game's prepared orders of opponents, or a random one.
- **Frame delay:** Original, or Reduced: the game hands each frame's sprites and scrolling to the video one frame
  sooner, so what you press is on the screen 16.8 ms earlier (2 frames for movement, 3 for attacks, rather than 3
  and 4). The game itself plays the same; in netplay both players take the host's setting.
- **Select time:** Original, or 60 seconds: the character select's clock starts at 60 rather than the arcade's 25,
  which gives about 61 seconds to choose instead of 26 before the game picks the character under the cursor.
  Nothing else of the screen changes; in netplay both players take the host's setting.
- **DSP panel (F4):** the QSound chip's mixing, changed while the game plays on under the panel and heard as you
  change it: each of the 19 voices silenced or soloed with a meter of its own, how wide the voices are placed (the
  chip's pan tables), its 95-tap filter off for a flat stereo, the echo's feedback and length, the filtered and
  unfiltered buses, and a master level. Tab holds the board's own sound for comparing, R puts everything back and
  Ctrl+S keeps it in `settings.ini`. It changes the chip's mixing only: the game's state is the same byte for byte
  (an integration test checks exactly that), and in netplay it is not applied at all, so both sides hear the match
  the board plays it.
- **Netplay:** rollback netplay, direct (`--host PORT` / `--join HOST:PORT`) or in rooms of up to eight players with
  invite codes and no server (winner stays, the others spectate). See [docs/netplay-rooms.md](docs/netplay-rooms.md).
- **Editable tables:** `python3 tools/extract_tables.py assets` writes the program's data tables into
  `assets/tables/` as C arrays; the game reads them back, so a value changed there changes the game. Netplay peers
  whose tables differ do not connect.

## Gameplay documents

How the game works, read from its logic:

- [Special moves](docs/gameplay-special-moves.md): how inputs become special moves, cancels, reversals, Turbo and
  slowdown.
- [Hits and damage](docs/gameplay-hits-damage.md): damage, stun, guarding, knockdowns, dizzies and throws.
- [The arcade ladder](docs/gameplay-arcade-ladder.md): how Arcade Mode picks its opponents, and Akuma.
- [The computer opponent](docs/gameplay-computer-opponent.md): what the computer sees, its plans, its reactions,
  guarding and attacking, and how the difficulty makes it stronger.
- [Bugs and quirks](docs/gameplay-bugs-quirks.md): the original game's bugs and oddities.

## Layout

| Folder | What |
|---|---|
| `src/` | The decompiled game: the 68000 program (characters, players, objects, scenes, system) and `src/sound/`, the Z80 sound program |
| `runtime/` | The CPS2 board's model, the ROM set's reader and cipher, the asset loader, the task kernel, save states, the picture and the sound boards |
| `ports/sdl2/` | The window: display, controls, menus, Training Mode, netplay screens |
| `netplay/` | The netplay library: rollback engine, spectators, rooms, NAT traversal (no game or SDL code) |
| `tests/` | Unit tests, and integration tests that need the ROM set |
| `tools/` | The table extractor and the assets check |
| `docs/` | The documents above |

## Tests

```bash
ctest --test-dir build -L unit                       # no ROM set needed
cmake -S . -B build -DSSF2T_TEST_ROM=path/to/rom     # the integration tests need the set (rom/ by default)
ctest --test-dir build -L integration
```

## Licence

The code is under the BSD 3-Clause licence (`LICENSE`). Parts follow MAME's BSD-licensed sources; see
`THIRD_PARTY.md`. *Super Street Fighter II Turbo* is Capcom's; this project is not affiliated with or endorsed by
Capcom, and contains none of the game's data.
