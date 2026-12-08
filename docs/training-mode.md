# Training Mode

Training Mode is on the title menu. Everything here is the window's own (`ports/sdl2/training.cpp` and
`ports/sdl2/training_aids.cpp`); the game underneath is the arcade game, unchanged.

## Starting a session

- Both players are put in play for you, and the game goes straight to the character select.
- **Player 1 chooses both characters**: first its own, then its stick and buttons move player 2's cursor and choose
  player 2's character. A button still held from player 1's choice is ignored until it is let go, so it does not
  choose for player 2 straight away.
- The match is fought on the stage the panel's **Stage** option names (Cammy's at first).
- The round clock never runs down.
- With Infinite health on, nobody can be knocked out and the clock is held, so a match never ends. With it off, a
  won match does not go on to the continue screen: the same match starts again from round 1.

## The panel

Press **player 1's Start** during a match to pause the game and open the panel. It has seven tabs:
**BASIC, DUMMY, GUARD, RECORD, REVERSAL, DISPLAY, STATES**.

| | Keyboard | Game controller |
|---|---|---|
| Move between rows | Up, Down | Stick up, down |
| Change a value | Left, Right | Stick left, right |
| Choose (run an action, open a reversal's list) | Enter or Space | Light Punch or Light Kick |
| Next tab, previous tab | Tab / Shift+Tab, Page Down / Page Up, `]` / `[` | Heavy Punch, Heavy Kick |
| Back: from a reversal's list to its tab, or from a tab back to the match | Escape or Backspace | Medium Punch, Medium Kick or Select |
| Close the panel and resume, from anywhere in it | Start | Start |

The line under the rows explains the row you are on.

## BASIC

| Option | Choices | What it does |
|---|---|---|
| Resume | | Closes the panel and goes back to the match. |
| Infinite health | Off, **On** | On: neither player can be knocked out by damage. Each life becomes a large hidden pool, so every hit still shows its full reaction, and the life bar goes down by the damage done. Three seconds (180 frames) after a player's last hit, once that player is standing or crouching, the life fills again. Turning it off sets both lives back to full. |
| Infinite super meter | **Off**, On | On: both players' super meters are filled after every frame. |
| Stage | The ladder's, Ryu, E. Honda, Blanka, Guile, Ken, Chun-Li, Zangief, Dhalsim, M. Bison, Sagat, Balrog, Vega, **Cammy**, T. Hawk, Fei Long, Dee Jay | The stage of the next match, from the next character select. "The ladder's" lets the game choose as it would. |
| Music | **The stage's**, any of the 16 stages' themes, Akuma | The music the round plays. Changed during a match, it changes at once, and stays for the rounds after. |
| Position reset | **Player 2 cornered**, Player 1 cornered | Says who goes against the wall when you reset to a corner (see [Position reset](#position-reset)). |
| Back to character select | | Both players choose their characters again. |
| Exit to title | | Starts the game again from the title menu. |

### Position reset

During a match, **player 1's Select** resets both players' positions when it is let go:

- **Select** alone: both players go back to where the round started.
- **Select + Left** or **Select + Right**: both players go to that corner of the stage, the player the Position reset
  option names against the wall, the other in front of them at the round start's distance.

The game is run for you, unseen, while the players are moved, so the camera and the stage's background scroll there as
they would in a fight. While Select is held, the game sees nothing player 1 presses.

## DUMMY

| Option | Choices | What it does |
|---|---|---|
| Action | **Player 2**, Stand, Crouch, Jump, Walk forward, Walk back | What player 2 does. Player 2: player 2's own controls (a second player or controller). Stand, Crouch, Jump: holds still, holds down, or keeps jumping. Walk forward, Walk back: walks towards player 1, or away. |

Guarding (the GUARD tab), reversals (the REVERSAL tab) and a recording being played (the RECORD tab) take over from
the Action while they are doing something.

## GUARD

| Option | Choices | What it does |
|---|---|---|
| Guard | **Off**, Always, After first hit, Random | When player 2 guards. Always: every attack. After first hit: from the first hit player 2 takes, until it has been left alone for half a second (30 frames). Random: each attack decides for itself. Off: never. |
| Guard style | **Auto**, Standing, Crouching, Random | How player 2 guards. Auto: crouching, but standing against an attack while player 1 is in the air (a jump-in). Standing: always standing, so low attacks hit. Crouching: always crouching, so jump-ins hit. Random: each attack decides for itself. |

Player 2 only holds back while it is actually attacked, as the game's own guard check sees it: player 1 attacking
within reach, or player 1's projectile coming at it within reach. So walking or jumping in without attacking is not
guarded against, and player 2 does not walk backwards. Guarding is not done while a recording is being played.

## RECORD

| Option | Choices | What it does |
|---|---|---|
| Recording | **Off**, Record, Replay, Replay any | Record: player 1's controls work player 2, and what you do is kept in the chosen slot, up to 20 seconds. Choosing Record again starts that slot afresh. The standing about before the first press and after the last (the time spent in the panel) is cut off when recording stops. Replay: player 2 plays the slot's recording over and over, a second apart. Replay any: each time, a recording from any filled slot at random. |
| Slot | **1** to 8 | Which slot Record records into and Replay plays. |

- While recording or replaying, a line above the bottom of the picture shows `REC 1  3.2 s` or `PLAY 1  1.0 / 3.2 s`
  (`NOTHING RECORDED` for an empty slot).
- A recording plays from either side: it is kept as if player 2 were on the right, and turned round when player 2 is
  on the left, so "forward" stays forward.
- A recording starts again from its beginning at each round's start.
- Recordings last until the game is closed. They are not written to disk, and Recording is set back to Off at each
  session's start.

## REVERSAL

Player 2 can answer the moment it is able to act again, after one of three things:

| Row | When player 2 answers |
|---|---|
| On hit | Coming out of a hit. |
| On guard | Coming out of a guarded hit. |
| On wake-up | Getting up from a knockdown or a throw. This counts any stun in which player 2 was in the air, was thrown, or that lasted more than 40 frames. |

Each row's value is **Off**, **On** or **Random** (one time in two). Press **Enter** (or Light Punch) on a row to open
its list:

- **Mode**: Off, On or Random, the same as the row.
- **Player 2's character's moves**: its normals, specials and supers. Each is On or Off; Enter or Left/Right toggles
  it. The line below gives the move's command.
- **Recording 1 to 8**: player 2 plays that recording as its answer ("(empty)" for an unrecorded slot).

When several are On, one is picked at random each time. The row shows what is chosen, such as `On: Shoryuken`,
`Random: 3 moves` or `On: nothing chosen`.

How the answer is done:

- **Specials and supers** are started by the game's own reversal check, on the first frame player 2 can act, with the
  game's own rules. A super needs a full super meter (turn on Infinite super meter).
- **Normals and jumps** are pressed on the last frame of player 2's stun, the one the game first lets it act from. For
  a kind of stun not seen before in the session, the timing is learnt from its first occurrence, so the very first
  one may come a frame late.
- **Recordings** play from the first frame player 2 is free.

The reversal choices belong to the session, and the move lists are player 2's character's: changing player 2's
character clears the moves chosen.

## DISPLAY

All four readouts are drawn over the match, not into it, and are **Off** to begin with.

| Option | What it shows |
|---|---|
| Damage | At each player's side, near the bottom: **LAST** (the last hit's damage), **COMBO** (the current combo's damage and hit count) and **BEST** (the best combo's damage and hit count) that player has taken. LAST and COMBO are bright for four seconds after a hit, then dim. |
| Inputs | At each player's side, what that player holds, newest at the top, up to 15 lines: how many frames it was held (up to 999), the stick's direction as an arrow (as pushed on the screen) and the buttons pressed. Without `icons.bmp` beside the game, the same in numpad notation instead (5 the middle, 6 forward). |
| Frame data | Under the clock. **P1** and **P2**: each player's last move as startup / active / recovery frames (frames of hit stop are not counted). **ADV**: after a hit or a guarded hit, which player could act first and by how many frames, with `HIT` or `GUARD`. |
| Boxes | The boxes the game itself tests, over each player: **green** the push box, **blue** the boxes that can be hit, **red** the attack box, and a **yellow line** the throwable area. |

## STATES

A state is the whole game at a moment: both players, the stage, the round, the music, everything.

| Option | Choices | What it does |
|---|---|---|
| State slot | **1**, 2, 3 | The slot Save state and Load state use. |
| Save state | | Saves the game as it is now into the slot, and closes the panel. |
| Load state | | Puts the slot's game back, and closes the panel. Nothing happens if the slot is empty. |
| Shortcuts | Off, **On** | On: during a match, player 1's **Select + any punch** saves into the slot, and **Select + any kick** loads it, without opening the panel. (Select let go without a punch or a kick is a position reset.) |

States are kept in memory only: they last until the game is closed.

## What is kept between sessions

These options are saved in `settings.ini` (beside the game's other settings) and are as you left them when Training
Mode is next started:

| Option | `settings.ini` key | Default |
|---|---|---|
| Infinite health | `training_health` | On |
| Infinite super meter | `training_meter` | Off |
| Stage | `training_stage` | Cammy |
| Music | `training_music` | The stage's |
| Position reset | `training_position` | Player 2 cornered |
| Action | `training_dummy` | Player 2 |
| Guard | `training_guard` | Off |
| Guard style | `training_guard_style` | Auto |
| Damage, Inputs, Frame data, Boxes | `training_damage`, `training_inputs`, `training_frames`, `training_boxes` | Off |
| State slot | `training_state_slot` | 1 |
| Shortcuts | `training_shortcuts` | On |
| Slot (recording) | `training_recording_slot` | 1 |

Not kept: **Recording** (Off at each session's start), the **reversal** choices, the recordings themselves and the
saved states, which last only until the game is closed.
