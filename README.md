# Super Street Fighter II Turbo

Capcom's *Super Street Fighter II Turbo* (CPS2 arcade board, World version 940223), decompiled into C++: the game's
68000 program and its Z80 sound program, running on a model of the CPS2 board, in an SDL2 window, with rollback
netplay. It plays exactly as the arcade board does: the same frames, the same pictures, the same sound.

**No game data is included.** You need your own copy of the game: MAME's `ssf2t` ROM set and the QSound chip's
`dl-1425.bin` (MAME's `qsound.zip` or `qsound_hle.zip`). It is the original, encrypted set, with its `ssf2t.key`:
the extractor deciphers the program with that key itself. Decrypted ("phoenix") sets such as `ssf2td` do not work,
as every file is checked against the original's hashes.

## Building

What it needs:

| | Needed | What for |
|---|---|---|
| CMake 3.20 or newer | yes | the build |
| A C++20 compiler: GCC 11+, Clang 14+ or Visual Studio 2022 | yes | everything |
| SDL2 (or sdl2-compat) | for the window | without it only the extractor, the headless runners and the tests are built (`No SDL2: no window` when configuring) |
| `glslc` (the shader compiler) | no | the Vulkan display backend's shaders; without it the window uses SDL's renderer alone, with the same pictures. Vulkan's headers come with the source (`ports/sdl2/third_party/vulkan-headers`) and Vulkan is not linked: the game looks for it as the window opens, and a machine without it runs on SDL's renderer |
| git | no | the version and build number in the title (`v0.1.0 build N (commit)`); without it, the version alone |
| Wine | no | running a MinGW cross build's tests on Linux |

The build type is Release unless you choose another (`-DCMAKE_BUILD_TYPE=Debug`). Whatever the build folder, the
executables are written to `build/bin` in the source tree: `ssf2t` (the game), `ssf2t_extract` (the asset
extractor), the headless runners and the test programs. `-DSSF2T_TESTS=OFF` leaves the tests out.

### Linux

Install the tools and libraries:

```bash
# Arch, CachyOS, Manjaro
sudo pacman -S --needed base-devel cmake git sdl2 shaderc
# Debian 12, Ubuntu 22.04 and newer
sudo apt install build-essential cmake git libsdl2-dev glslc
# Fedora
sudo dnf install gcc-c++ cmake git SDL2-devel glslc
```

(`shaderc` / `glslc` can be left out: see above. Ubuntu 22.04 has no `glslc` package; the window then uses SDL's
renderer.) Then build:

```bash
git clone <this repository> ssf2t-turbo && cd ssf2t-turbo
cmake -S . -B build
cmake --build build -j
```

The configure step reports what it found; the window is `build/bin/ssf2t`. `cmake --install build --prefix ~/.local`
puts it in your menu (below).

### Windows, with Visual Studio

1. Install Visual Studio 2022 (Community is enough) with the **Desktop development with C++** workload; it brings
   the compiler, CMake and MASM (the x64 build assembles `runtime/src/tasks_win64.asm` with it). Install
   [git](https://git-scm.com/) too, for the version number.
2. Download SDL2's Visual C++ development package, `SDL2-devel-2.x.y-VC.zip`, from
   [SDL's releases](https://github.com/libsdl-org/SDL/releases) (an SDL2 release, not SDL3) and unpack it, for
   example to `C:\SDL2`.
3. Optional, for the Vulkan backend: `glslc`, the shader compiler, which the
   [Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows) brings (it sets `VULKAN_SDK`, so CMake finds it by
   itself). Nothing else of Vulkan is needed to build or to run: a machine without Vulkan runs on SDL's renderer.
4. In a **Developer PowerShell for VS 2022** (or x64 Native Tools Command Prompt), from the source folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DSDL2_DIR=C:/SDL2/cmake
cmake --build build --config Release -j
copy C:\SDL2\lib\x64\SDL2.dll build\bin\
```

`SDL2_DIR` is the `cmake` folder of the unpacked package (adjust it to where you put it). The game needs `SDL2.dll`
beside `ssf2t.exe`; `font.bmp`, `icons.bmp` and `ssf2t.bmp` are copied there by the build. Opening the folder in
Visual Studio (File, Open, Folder) works too, with `SDL2_DIR` set in its CMake settings. Without SDL2 the build
still makes the extractor and the tests (that is what `.github/workflows/windows.yml` does on every push).

### Windows, cross-compiled from Linux with MinGW-w64

This makes a `ssf2t.exe` with SDL2 and the C++ runtime linked in, so it runs with nothing beside it but its three
`.bmp` files. With `glslc` on the Linux machine (`shaderc` above) it has the Vulkan backend too, used where the
Windows machine has Vulkan (its graphics drivers bring `vulkan-1.dll`), SDL's renderer elsewhere.

1. Install MinGW-w64 and SDL2 built for it:

```bash
# Arch: the compiler, and SDL2 for MinGW from the AUR
sudo pacman -S --needed mingw-w64-gcc wine
yay -S mingw-w64-sdl2    # (or another AUR helper)
# Debian, Ubuntu: the compiler, then SDL2's MinGW development package
sudo apt install g++-mingw-w64-x86-64-posix wine
```

   Where there is no package of SDL2 for MinGW, download `SDL2-devel-2.x.y-mingw.tar.gz` from
   [SDL's releases](https://github.com/libsdl-org/SDL/releases), unpack it and install it into the compiler's root
   with `sudo make cross CROSS_PATH=/usr` in its folder (it goes to `/usr/x86_64-w64-mingw32`, where
   `cmake/mingw-w64.cmake` looks). On Debian and Ubuntu choose the POSIX threads compiler if asked
   (`sudo update-alternatives --config x86_64-w64-mingw32-g++`): the build uses `std::thread`.

2. Build it in a folder of its own:

```bash
cmake -S . -B build/win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build/win -j
```

The executables land in `build/bin` beside the Linux ones, as `.exe`. With Wine installed, `ctest --test-dir
build/win` runs the tests under it.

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

Escape or F1 opens the options (display, sound, controls, game settings). During a game they also have Exit to main
menu (back to the title menu) and, in Arcade Mode, Restart (Arcade Mode again from the character select).

### Browser build (WebAssembly)

A separate Emscripten build offers one mode: **VS Mode, Ryu against the supplied Neural Ryu, first to 5 or 10 match wins**,
with **Set Controls** as the only other start-screen choice. It uses the game's software frame on a 2D canvas (or
WebGL, with `?draw=webgl`), the arcade's cycle timing and 59.64 Hz frame rate, the reduced frame delay, automatic Ryu selection
on both sides, automatic rematches until one side has the match wins chosen, and a downloadable `.ssf2trp` replay of the
whole series. See [ports/web/README.md](ports/web/README.md) for the build and run commands. The target is
`ssf2t_web`; the game data and the Neural Ryu checkpoint are preloaded into the module, and the ROM set is still
needed only to produce the game data.

## What the window adds

- **Modes:** Arcade Mode, VS Mode, Training Mode, Online and the Colour Editor from a title menu, always on free
  play; the game's own Turbo and Difficulty settings; the boot screens skipped. In VS Mode, as online, the next match
  starts at once with the same characters on another stage (a drawn game too); holding Start for a second asks for
  the character select after the match ("CHAR SELECT" on that side), Select takes it back.
- **Training Mode:** infinite health and meter, stage and music choice, the dummy (stand, crouch, jump, walk, record
  and replay eight slots, guard modes and styles, reversals on hit, guard and wake-up), position resets, the readouts
  (damage, inputs, frame data, the game's own boxes) and save states with shortcuts. The panel's options are kept in
  `settings.ini` as the panel is closed, so a session starts where the last one left off; Recording and the
  reversals' answers are a session's own (the recordings themselves are not saved, and what a reversal answers with
  is player 2's character's move list). Every option is explained in [docs/training-mode.md](docs/training-mode.md).
- **Colour Editor:** any character's colours (each of its twelve: the six buttons, Start, held, old and computer)
  changed over the character drawn large, in any frame of its animations, from the game's data: pick a colour from
  the palettes or by clicking the character, set its red, green and blue, compare with the game's, undo and redo.
  Custom colours of your own too, as many as you like for each character (New copies the colours shown, Rename
  names them). Saved in the assets' `palettes` folder, drawn over the game's and sent to the other players in
  netplay.
- **Akuma on the select screen:** he has his own place, right of M. Bison's at the end of the bottom row, with his
  portrait as the arcade draws it (a silhouette) shrunk to the grid's size; move onto it with Right from M. Bison and
  choose him with any button, like any other character. It uses the game's own Akuma code underneath (Start and the
  three punches, done for you), so he is the game's Akuma in every way. Works online too, unless the host's Online
  screen says Akuma is not allowed.
- **Custom colours on the select screen:** hold Select and press Left or Right while choosing a character to step
  through its custom colours (or none: the button's colours, as ever); while Select is held a panel shows the
  colour and the character in it, and nothing is over the game's screen once it is let go. Each player's choice is
  remembered for each character, and used whichever button chooses it. The computer's characters keep the game's
  colours. Works online too.
  Samples to start from are in `samples/palettes` (Ryu's Purple Gi and Sakura, Akuma's White Gi): copy them into
  the assets' folder, `cp -r samples/palettes assets/`.
  The mouse works all of it; on the keyboard Tab moves between its parts (the arrows work the one framed), Page
  Up/Down change the character, Home/End the colour, Space plays the animation, `[` `]` step its frames and `,` `.`
  the animations, N finds a frame using the chosen colour, C compares, B changes the backdrop, R/G/U raise red, green
  and blue (with Shift lower them), Delete puts the game's colour back, Ctrl+Z/Y undo and redo, Ctrl+C/V copy and
  paste a colour, Insert makes a custom colour and F2 names it, Ctrl+S saves. A controller works it too (Heavy Punch and Heavy Kick move between the parts).
- **Aspect ratio:** 4:3 (the arcade monitor's shape), Square pixels, 16:9 stretched (the picture stretched across a
  wide screen) or Fill (the whole window or screen, whatever its shape).
- **Integer scaling:** the picture a whole number of times the game's size, a border round it: with Square pixels a
  multiple of 384 x 224, every pixel the same size; with 4:3 or 16:9 a multiple of the 224 lines, every line the same
  height (the scanline and CRT shaders' lines even), the width keeping the shape. Not with Fill.
- **Arcade order:** the game's prepared orders of opponents, or a random one.
- **Frame delay:** Original, or Reduced: the game hands each frame's sprites and scrolling to the video one frame
  sooner, so what you press is on the screen 16.8 ms earlier (2 frames for movement, 3 for attacks, rather than 3
  and 4). The game itself plays the same; in netplay both players take the host's setting.
- **AI reaction delay:** Off, 5, 10, 15 or 20 frames. The computer player normally answers an attack, a projectile
  or a jump in the frame it starts; with a delay it notices each of them only once it has lasted that many frames
  (about 83 ms to 333 ms), so quick attacks can land before it reacts. Off plays exactly as the arcade. Offline only
  (there is no computer player online).
- **Run-ahead:** Off, 1 frame or 2 frames. Offline, each frame the game is run that many frames further on the
  inputs as they are and that picture is shown, then put back: what you press shows 1 or 2 frames (16.8 ms each)
  sooner. It adds to Reduced frame delay (the two take frames off different parts of the lag), and the game plays
  exactly the same with it (an integration test holds it to that). Not in netplay (rollback is netplay's own) or
  Training Mode.
- **Select time:** Original, or 60 seconds: the character select's clock starts at 60 rather than the arcade's 25,
  which gives about 61 seconds to choose instead of 26 before the game picks the character under the cursor.
  Nothing else of the screen changes; in netplay both players take the host's setting.
- **Custom music:** the stages' music from your own files. Put them (WAV, Ogg Vorbis, MP3 or FLAC) in a `music`
  folder beside `settings.ini`, then Options, Sound, Music: Mode Custom, and each stage's music Original, Random (a
  file of the folder at random as its music starts, kept through the match) or one of the files. Mode Mute plays
  none of the game's music anywhere, its sound effects and voices kept (play your own in the background); Original
  is the arcade's. A track that ends starts again, follows the game's own fades at a round's end, and plays at Music
  volume. A stage whose file cannot be played (missing, damaged, not a music file) has the arcade's music, or none,
  as On error says; the page marks such files and says why, and the log has a line for each. The choices are kept
  in `music.ini` beside `settings.ini`, which can be written by hand too:

  ```ini
  mode=custom            # custom | original | mute
  on_error=original      # original | mute
  volume=100             # 0-200 percent
  ryu=Ryu Theme Remix.ogg
  ken=random
  guile=random: Guile 1.ogg, Guile 2.ogg
  akuma=Akuma.flac       # (M. Bison's stage with Akuma)
  ```

  Stages: `ryu honda blanka guile ken chunli zangief dhalsim bison sagat balrog vega cammy thawk feilong deejay akuma`;
  a stage not given plays the arcade's music. Only what you hear changes: the game plays the same (online too, where
  each player hears their own), and `--record` footage has the music in it. The sound plays at 48 kHz.
- **DSP panel (F4):** the QSound chip's mixing, changed while the game plays on under the panel and heard as you
  change it: each of the 19 voices silenced or soloed with a meter of its own, how wide the voices are placed (the
  chip's pan tables), its 95-tap filter off for a flat stereo, the echo's feedback and length, the filtered and
  unfiltered buses, and a master level. Tab holds the board's own sound for comparing, R puts everything back and
  Ctrl+S keeps it in `settings.ini`. It changes the chip's mixing only: the game's state is the same byte for byte
  (an integration test checks exactly that), and in netplay it is not applied at all, so both sides hear the match
  the board plays it.
- **Netplay:** rollback netplay, direct (`--host PORT` / `--join HOST:PORT`) or in rooms of up to eight players with
  invite codes and no server (winner stays, the others spectate). See [docs/netplay-rooms.md](docs/netplay-rooms.md).
- **Replays:** every netplay match, direct or in a room, is kept by both players as a replay in the game's folder
  (`replays/`, beside `settings.ini`), named for when it was played and both players' online names
  (`2026-12-07_15-28-52_Ryu_vs_Ken.ssf2trp`; P1 and P2 for a player without one). Replays on the title menu lists
  them, newest first: Enter watches one, Delete deletes it. Watching: Space pauses, Tab held runs fast, Left held
  rewinds, and while paused Left and Right (or `,` and `.`) step one frame back or on; Escape asks whether to end it
  (Y or N). A replay is the host's options and every frame's inputs, a few kilobytes; it is checked against the game's
  state as it plays, so a build that plays it otherwise says so. `--replay FILE` watches one from the command line. A
  sample to try it on: `samples/replays/Ryu_vs_Ken_sample.ssf2trp`, two minutes of generated play (copy it into
  `replays/` to see it in the list).
- **Replay takeover:** while watching, Enter opens the takeover panel (or 1 and 2 at once): after the Takeover
  countdown (Options, Game: 3 seconds by default, 0 to 10) you play Player 1 or Player 2 from that frame on with
  your controls (either player's bindings), the other side keeps to the replay's inputs while they last. Escape
  cancels the countdown, or asks whether to end the play. A game controller works the replay: Start opens the panel
  (which can also end the replay), Cross (A) pauses, Left and Right step; in a panel Cross (A) chooses and Circle (B)
  goes back, as in every menu.
- **Online name:** the Online screen's Name, for rooms and direct matches alike: shown to the others and used in the
  replays' file names.
- **Version:** the window's title and the bottom left corner of the title and attract screens show the version and
  build number (`v0.1.0 build 20 (70fad04)`: the latest tag, the commits so far and the commit, with `+` after it
  for a build with changes not committed); a replay records the build that made it.
- **The Shadow (experimental):** an opponent that plays as you do, after Killer Instinct's Shadow AI. Whenever a
  person plays in Arcade Mode or VS Mode, what they do is kept, cut into short pieces each with the situation it was
  done in (the distance, both players' heights, what each is doing and how fast each moves, the opponent's attack
  and where it is, the move each is doing and whether it is starting, out or recovering, both projectiles and how
  fast each comes, the room behind and each player's distance to their corner, whether either is knocked down or
  dizzy, the lives, both super meters, how long a stun has left, what was done just before and the two steps
  before that) and what came of it (the damage dealt and taken while it ran, a
  projectile's hit to the piece that threw it; an attack guarded, a throw and a knockdown count as damage would). A special move or super is kept whole as well, as you did it. A piece done again in a like situation
  is counted, not kept twice. Options, Game, **VS Mode Shadow** puts it on player 2 (player 1 chooses both
  characters) or on both players (each chooses a character it knows): it looks up the situations nearest the one it
  is in, against this opponent, and does what was done there, the oftener done and the better it went, the sooner.
  Against itself it adds nothing new, but what it does is thought better of when it works and worse when it is
  punished. **Shadow profile** names what it learns into and plays by: a folder under `shadow` beside
  `settings.ini` (`default` to begin with), a file in it for each character against each opponent
  (`ryu_vs_ken.dat`, the newest 100000 situations each); copy a friend's folder in and **Shadow plays as** has the
  Shadow play by theirs (player 2's, with both players: theirs against yours). The sides that are yours in a replay
  you watch (your netplay name's, or `--learn-side 1|2`'s) are learnt from too. **Shadow reaction** is how many
  frames late it sees what the opponent does (8, a person's), **Shadow surprise** how often it does something other
  than its best choice; a profile's own `profile.ini` (`reaction=8`, `surprise=20`) overrides them. A charge
  character keeps its charge between what it does; a reversal recorded in a stun is timed to the stun's end; a
  character the profile has nothing for borrows the profile's other characters' play. **Shadow readout** shows over
  the match what each Shadow chose and why, and the log says what specials each did in a round.
  `shadow_dump FILE.dat [--chunks N]` says what a file holds. A match played elsewhere can be learnt from too:
  a capture of it (one line a step of what the Shadow reads of the game) is learnt from by `ssf2t --learn-capture
  FILE`, each side into a profile named after its player where the capture names them, or `--learn-side 1|2` one
  side and `--profile NAME` a profile of your naming. `ssf2t --replay-capture FILE` turns a replay of the window's
  into one.
- **The neural Ryu (experimental):** a network taught by playing itself in the training environment
  (`runtime/src/env.cpp`), Ryu against Ryu and nothing else. With its file at `neural/ryu_vs_ryu.nrl` beside
  `settings.ini` (written from a trained policy by the learner's `export.py`), it is the first row of the Shadow
  Battle screen: Ryu against your Ryu, the network on player 2. It sees the game and acts on it exactly as it did
  while it was taught (`ssf2t_env --neural FILE` checks that), and a file whose actions are not this build's is
  refused rather than played wrong. A sample network, `ports/web/neural/ryu-ryu-sample-ai.nrl` (in a release,
  `samples/neural/`), is the browser build's opponent; copied into that `neural` folder it is a choice of the Shadow
  Battle screen too.
- **Check for updates:** at most once a day, as the game starts, GitHub is asked for the latest release (its API,
  over HTTPS: WinHTTP on Windows, libcurl elsewhere when it is installed); a newer one adds a row to the title menu
  ("V0.3.0 AVAILABLE") that opens its page in the browser. Nothing is downloaded or installed. Options, Game, Check for
  updates turns it off; with it on, GitHub sees the address the request comes from, as with any web page. A check
  that cannot be made (no connection) is only noted in the log.
- **Editable tables:** `python3 tools/extract_tables.py assets` writes the program's data tables into
  `assets/tables/` as C arrays; the game reads them back, so a value changed there changes the game. Netplay peers
  whose tables differ do not connect.
- **QSound songs:** `qsf_player` plays any sound ID in the ROM set, or a native QSound song pack, through
  the game's own Z80 sound program and QSound chip. [QSound songs](docs/qsf-songs.md) describes the pack,
  the player, the extracted original Cammy stage theme, and the converted extended example.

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
| `ports/web/` | The WebAssembly build: the first-to-five or first-to-ten series, the page, and its source |
| `netplay/` | The netplay library: rollback engine, spectators, rooms, NAT traversal (no game or SDL code) |
| `tests/` | Unit tests, and integration tests that need the ROM set |
| `tools/` | The table extractor, the QSound song converter and player, and the assets check |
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
