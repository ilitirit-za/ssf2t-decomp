# Browser build: Ryu vs AI Ryu, first to five or ten

This is a WebAssembly build of the game with one mode in front of it: **VS Mode, Ryu against the supplied AI Ryu,
first to 5 or 10 match wins**. The start screen has four choices, **First to 5**, **First to 10**, **Set Controls** and **Graphics Options**. There is no
character select, no other mode, no other AI and no other menu.

The game runs on the board model and the same decompiled program as the native window. This port uses:

- **Software rendering.** The board's 384 x 224 software frame is copied into a 2D canvas by `app.js` (`putImageData`,
  `willReadFrequently`). There is no Vulkan. With `?draw=webgl` on
  the page's address the frame is a WebGL texture instead; a browser without WebGL falls back to the 2D canvas.
- **Arcade timing.** The 68000's fine cycle timing (`program_cycle_timing(2)`) and the board's 59.64 frames/second
  schedule, with the 2D canvas presented each game frame.
- **Reduced frame delay.** `game_frame_delay_reduced = 1`, and player 1's controls are read at the start of each game
  frame, immediately before the frame is run.
- **The supplied AI Ryu.** `ports/web/neural/ryu-ryu-sample-ai.nrl`, a sample, is the only opponent (another model
  is chosen at configure time with `-DSSF2T_WEB_MODEL_NAME=NAME`, its file `ports/web/neural/NAME.nrl`). Player 2 is always the
  network; the stock computer player and the Shadow are not used.
- **A Ryu mirror.** Player 1 is walked to Ryu and chooses him on the board's character screen automatically; the
  network chooses Ryu on the other side. The series is stopped if either side is not Ryu.
- **First to 5 or 10 match wins.** Each match is the board's normal best-of-three-rounds match. The next match starts at
  once, on the same characters, until one side has won the five or ten matches chosen. A drawn match counts for neither side and is
  replayed. Each match is on a new stage.
- **A replay.** The whole series is recorded from the character choice onward as one `.ssf2trp` file, in the existing
  native replay format. After the deciding match the **Download Replay** button saves it. The file opens in the native
  `ssf2t --replay FILE` player; the tested recording played with its hashes matched.
  After its state hashes the file has a record of the series (replay.h's "META" block, which earlier builds skip):
  `player_id` (the browser's own random id, kept with the name, so that one player's series can be put together
  without knowing who they are), `winner` (1 or 2), `first_to`, `games` and `rounds` won (as `5-3`), `series_frames` and `series_ms` (the time on the
  result screen), `stage` (`stage pack` or `random`), `ai_version` (the model's name) and `app_version` (the build's
  version, build number and commit). Every match is on the training stage (the stage pack in the data folder), the
  rematches too, and such a replay says so (replay.h's REPLAY_FLAG_STAGE_PACK): the native player fights it there
  too, given the same pack.
- **Compressed preload.** The target links Emscripten's LZ4 and preloads its files with `--lz4`.

The Playwright tests used for development are not part of the build.

## Build

The build needs the same C++20 CMake tree as the window, an Emscripten SDK with its SDL2 port, and the game's
extracted assets. It does **not** include game data; extract it from your own ROM set first.

```bash
# Once, if Emscripten is not already installed. The SDK can live outside the source tree.
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
cd ..

# Once, if the assets have not been extracted.
build/bin/ssf2t_extract /path/to/ssf2t.zip assets

# Configure only the browser target.
source emsdk/emsdk_env.sh
emcmake cmake -S . -B build-wasm -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSSF2T_WEB_ASSETS_DIR="$PWD/assets"

# The target writes build-wasm/web: index.html, app.js, style.css, ssf2t_web.js/.wasm/.data.
cmake --build build-wasm --target ssf2t_web -j
```

`SSF2T_WEB_ASSETS_DIR` may be any folder written by `ssf2t_extract`, for example
`~/.local/share/ssf2t-decomp/ssf2t/assets`. `SSF2T_WEB_NEURAL_MODEL` overrides the model path (the default is
`ports/web/neural/ryu-ryu-sample-ai.nrl`). The selected assets and model are copied to a staging folder and preloaded into
the module's virtual filesystem; the browser does not fetch the ROM data.

Emscripten is asked for `-sASYNCIFY=1`: WebAssembly has no `ucontext`, and the game's 68000 tasks are cooperative C
stack switches, so `runtime/src/tasks.cpp` uses Emscripten fibers on the Asyncify stack for `__EMSCRIPTEN__` builds.
The browser build uses no native SDL window or video backend; SDL is only used for its audio device.

`SSF2T_WEB_ASSETS_DIR` is the only option needed to use another asset folder.

## Run

Serve the output folder over HTTP (a `file://` URL cannot fetch the wasm/data files):

```bash
python3 -m http.server 8765 --bind 127.0.0.1 --directory build-wasm/web
# open http://127.0.0.1:8765/
```

The page asks for a click before the match. Browsers need a user gesture to start audio; **First to 5** or
**First to 10** provides it.

## Controls

The **Set Controls** screen shows Player 1's ten actions (the four directions, six buttons). Click a keyboard or gamepad
binding, then press a key, or a gamepad button or a stick direction. Bindings are saved in the browser's
`localStorage`. **Reset Defaults** restores the arcade-style layout.

Defaults:

- keyboard: arrows; A/S/D punches; Z/X/C kicks;
- gamepad: D-pad directions; X/Y/RB punches; A/B/RT kicks. The left stick also moves. With more than one gamepad
  connected, the gamepad line at the top goes on to the next when chosen.

Start and Coin are not bound: the series starts and rematches itself. Esc cancels a binding capture and closes the
controls screen. The arrow keys move through the menus, and Enter chooses. A gamepad or stick works there too: any
connected one, its directions moving the choice, its bound punches and kicks (or A or Start) choosing, Back leaving a
sub-screen. Gamepad input uses the browser Gamepad API; the selected gamepad is polled each game frame.

## What the page shows

All of the page's text is in the game's own letters, read from its graphics once the game data is loaded
(`web_font` in main.cpp, `letters.js`): the 8x8 text font and the name entry's 16x16, shown at the size of the game's
pixels. The menus are words, the chosen one in gold.

- **Start:** the game title, **First to 5**, **First to 10**, **Set Controls** and **Graphics Options**, with the version, build number, commit and build date at the bottom (`build_info.js`, written
  by `cmake/build_info.cmake` at each build).
- **Player name:** shown on the main menu and written into each replay as player 1's name. The first visit makes one
  up (a word and an animal, as `HollowCondor`); the name screen takes up to 16 letters, digits, `-` or `_`, or makes
  another. It is kept in the browser's `localStorage`.
- **STATS:** tabs of the high scores (first to 5, first to 10: the top 20, by fewest rounds lost, then fastest) and
  the AI's statistics, for each AI model and for all of them (left and right; up and down the tabs). They are
  `stats.json`, which `tools/replay-archive/report.py --publish` puts in the replay bucket and the replay Worker
  serves (`GET /stats.json`); the page fetches it as the game loads, at most once a day, and keeps it in the
  browser. Only verified series count: each is played again from its seed (`ai_seed`) by `ssf2t_replay_check`.
- **Music:** the game's background music on or off (the effects, voices and announcer always), kept in the
  browser's `localStorage`. Off, the voices the music plays on are silenced as the window's soundtrack mutes them:
  the game and its replay are the same either way.
- **Graphics Options:** the screen **Default** (as large as the window allows at 4:3, the arcade's shape) or
  **Stretched** (the whole window). The choice is saved in the browser's `localStorage`.
- **During the series:** the match wins are drawn over the bottom of the game screen, yours first, such as
  `3 : 0 FT5`. There is no menu or character screen between matches.
- **After the series:** the winner, the statistics (games and rounds won by each, and the time the series took in
  the game's own time, from the first match's intro to the last decision), **First to 5** and **First to 10** (another series), **Set Controls**, and
  **Download Replay**.
- **Errors** (missing data or model, a boot that does not reach a fight, or a non-Ryu choice) are shown on the page
  instead of starting a wrong match.

## Files

| File | Role |
|---|---|
| `main.cpp` | Emscripten entry point: audio, the 59.64 Hz frame schedule, 2D-frame presentation, the exported JS API (including the game's fonts) |
| `web_series.h/.cpp` | the board power-on, Ryu choices, AI Ryu on player 2, the count of match wins and replay recording |
| `index.html` | the page: the start, result, error and controls screens over the game |
| `app.js` | keyboard/gamepad mapping and polling, 2D canvas copy, the screens and menus, replay download |
| `letters.js` | the page's text in the game's own letters |
| `style.css` | the page's styling |
| `neural/ryu-ryu-sample-ai.nrl` | the supplied AI Ryu model |

The frame loop is in `main.cpp`: it runs the board's start, character choice, VS screen and stage load in batches,
then one game frame per 59.64 Hz period from the first match's stage intro onward, reading player 1's pad just
before each frame. The first fight therefore shows the normal stage intro, Round 1 and Fight banner, as each
rematch does; only the character select, VS screen and stage load are run unseen. The game keeps
its own time: when the browser's refresh callbacks stop for a while (Firefox does this in short bursts), a timer runs the
frames due, and the latest picture is shown at the next refresh. A hidden browser tab drops its
backlog instead of running a burst of frames when it becomes visible again.

## Known limits

- **One replay per completed series.** It is recorded from the first character choice through the deciding match win; it
  is offered by the result screen. Abandoning a series by reloading the page loses it. It is an in-memory file, not a
  persistent browser download until the button is pressed.
- **No in-game pause, menu or quit.** The only start-screen choices are First to 5, First to 10, Set Controls and Graphics Options;
  while a series runs the next match is always automatic. Reload the page to abandon a series.
- **Reduced frame delay, not run-ahead.** The browser port uses the arcade's cycle timing, reduced frame delay and
  reads the pad immediately before each game frame, but it does not use the window's run-ahead (the fiber-based task
  kernel has no save states, and run-ahead needs them).
- **No touch controls.** Keyboard and gamepad are supported; a device with neither cannot play.
- **Only the supplied model.** The page never offers another network, character or AI. The model file is
  `ports/web/neural/ryu-ryu-sample-ai.nrl`; the display name and replay opponent name are that model.
- The page needs an HTTP(S) origin; opening it from `file://` will not load the wasm and data files. A modern
  browser with WebAssembly and Asyncify is required. Chromium was used for the automated tests.

The rewrite of the match rules in `ports/sdl2/match_rules.h/.cpp` adds one observer, `match_rules_match_decided`,
called when the match rules decide a matching game. The browser uses it to count match wins; native paths
leave it unset and behave as before.

## Hosting

`build-wasm/web` is a static site: any web server that serves those files over HTTP(S) can host it (serving
`ssf2t_web.data`, `.wasm` and `.js` gzipped saves most of the download).
Replay uploads are off unless the build is given an address to send them to, such as a deployment of
`tools/replay-upload` (its README):

```
cmake build-wasm -DSSF2T_WEB_UPLOAD_URL=https://<your upload address>/upload
cmake --build build-wasm --target ssf2t_web
```

The built page includes the game's data from your ROM set (`ssf2t_web.data`): whoever hosts it is serving that data.
That data is trimmed to what the series draws and plays (below).

## The trimmed data

The browser's data folder keeps only the graphics and samples its series uses, the rest zeros. The files are the
same, at the same sizes, so nothing is looked for elsewhere, and the zeros pack to almost nothing. Only the renderer
and the QSound chip read those two regions, never the game's program, so the game runs the same on them and its
replays' hashes match the native game's. A byte left out that was wanted is a tile drawn blank or a sound silent.

1. `ssf2t_web_usage` (tools/web_usage.cpp, the native build) plays the browser's series many times over, its frames
   drawn and its sound mixed, with a random player 1 and the forced rare endings (player 1's wins and so FINAL
   ROUND, time overs, draws, double KOs), and marks what is read (game/usage.h).
2. `tools/web_assets.py` writes the trimmed folder from the full one and the marks, with the stage pack.
3. The web build is pointed at it (`SSF2T_WEB_ASSETS_DIR`). The folder is the game's data: it is not committed.

```
for seed in 1 2 3 4; do build/bin/ssf2t_web_usage --assets FULL --model ports/web/neural/ryu-ryu-sample-ai.nrl \
    --out usage-$seed.bin --series 10 --seed $seed & done; wait
python3 tools/web_assets.py --assets FULL --out TRIMMED --pack stage_poc.bin usage-*.bin
cmake build-wasm -DSSF2T_WEB_ASSETS_DIR=TRIMMED
```

The model is chosen by its name, `SSF2T_WEB_MODEL_NAME`: the day it was trained, its matchup (its own character,
then the one it was trained against), its kind of network (`side`, `film` or `core`) and its number that day
(yyMMdd.own-opponent.kind.vN, as `261230.ryu-ryu.film.v9`; models from before the kinds were named are
yyMMdd.own-opponent.vN, as `261228.ryu-ryu.v4`), the file `ports/web/neural/NAME.nrl`.

The STATS screen's country flags (`flags.webp`, `flags.json`, made by `tools/flag_sheet.js`) are Noto Color Emoji's,
under the SIL Open Font License 1.1.
