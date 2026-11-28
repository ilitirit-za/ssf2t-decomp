# Special moves: how the game reads them

How *Super Street Fighter II Turbo* turns stick and button inputs into special moves and super combos, what decides
whether a move comes out, and why the same input sometimes works and sometimes does not. Everything here was read
from the game's own logic; where a point is an inference rather than read directly, it says so.

## Ticks, not frames

The game counts time in **ticks**, one step of its logic. Every displayed frame (about 60 a second) brings a tick,
so at the normal speed a tick and a frame are nearly the same thing. At the Turbo speeds the game slips extra ticks in
between frames, so every count below (windows, charge times, press timers) passes faster in real time. See
[Game speed and slowdown](#game-speed-and-slowdown).

The controls are read once per tick. On a tick with no new frame of input (an extra Turbo tick), the game sees the
same controls as the tick before.

## How the stick is read

- **Relative to facing.** Commands are written as forward and back, and the game reads the stick turned to the way
  the character faces. A character's facing only changes while they stand, walk, crouch or guard (not in the air or
  during an attack), and it follows the other player a moment late as they cross over. A motion begun facing one way
  and finished after a side switch is read with the new facing, so its forward has become back.
- **Exact directions.** A command step asks for one exact position of the stick. *Down-forward* means down-forward:
  down alone does not count, and neither does forward. The exceptions are said where they come (charges, which
  accept any position containing the charge direction, and some release steps, which accept any upward position).
- **The 360 and 720 motions** of Zangief and T. Hawk are the exception to facing: they read the stick as it is, not
  turned (see [Full-circle motions](#full-circle-motions-360-and-720)).

## Motion commands (quarter circles, dragon punches, half circles)

Each special move has its own **detector**, a small machine that runs every tick whatever the character is doing,
including while being hit. Ryu, for example, has five: Tatsumaki, Shinku Hadouken, Shoryuken, Shakunetsu Hadouken and
Hadouken, run in that order every tick. Each detector waits for its command's steps one at a time:

1. **The first direction** must be held exactly. Anything else keeps the detector at its start.
2. **Each following direction** must come within a **time window**. Other positions in between do not break the
   motion; they only use up the window. Down, (anything), down-forward, (anything), forward is still a Hadouken as
   long as each next exact direction arrives in time. If the window runs out, the motion is forgotten.
3. **The last direction opens the button window**: 12 ticks to press the button. A button pressed on the same tick
   as the last direction completes the move at once.

### The windows are random

The window for each next step is **not fixed**. When a step is completed the game draws the next window at random
from a table of 32 values, using the same random number generator that drives the computer's decisions and many
other things in the game. Every motion and charge in the game draws from the same mix:

| Window | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|
| Chances in 32 | 16 | 4 | 4 | 3 | 2 | 1 | 1 | 1 |

A window of *w* means the next direction must come within *w* − 1 ticks. So the chance that a step succeeds, by the
gap between it and the step before:

| Gap (ticks) | 1 to 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 or more |
|---|---|---|---|---|---|---|---|---|---|
| Succeeds | always | 1 in 2 | 3 in 8 | 1 in 4 | 5 in 32 | 3 in 32 | 1 in 16 | 1 in 32 | never |

**This is the main reason the same input sometimes fails.** A motion done with 7 ticks or less between its
directions always works. Done at 9 or 10 ticks per step it works only part of the time, and which time depends on
the random number generator, whose state everything in the game advances. Two identical inputs can draw different
windows.

The one table that differs is Zangief's Banishing Flat, whose windows are more generous (only 7 in 32 are 8 ticks;
most are 9 or 10).

### Super combos get longer windows

The super combo motions (double quarter circles and the like) add 8 to every window drawn, so each step allows 15 to
22 ticks. Their button windows are 12 to 18 ticks depending on the move, and most supers come out at the same
strength whichever button finished them. A super needs a **full super meter** (48 points) at the moment its button
is accepted; the game checks this when the move would come out, not when the motion starts. Specials add to the
meter as they come out, for example Ryu's Hadouken 2, Tatsumaki 6 and Shoryuken 7.

### The button: pressed or released

The button step accepts a button **newly pressed** or **newly released**. Letting go of a button counts as much as
pressing it (often called negative edge). So:

- a motion can be finished by releasing a button held since before the motion started;
- a button pressed too early (before the last direction) can still finish the motion if it is released inside the
  button window.

When several buttons count on the same tick, the **lightest wins**: light punch over medium over heavy.

### Late buttons lose the stronger versions

The stronger versions of a move need the button sooner after the last direction. For motions, counted from the tick
of the last direction:

| Version | Button within |
|---|---|
| Heavy | 8 ticks |
| Medium | 10 ticks |
| Light | 11 ticks |

A heavy button that comes too late does **not** become a lighter version: it is ignored, and the detector keeps
waiting. Another button newly pressed or released within the rest of the window can still finish the move, at a
strength the remaining time allows. Some characters' checks differ slightly; Blanka's Vertical Rolling, oddly,
forgets the whole motion when the strength comes too late instead of waiting for a lighter one.

### Priority between moves

Since every detector runs every tick in a fixed order, one input can complete two commands on the same tick: a
sloppy Hadouken that also contains forward, down, down-forward is a Shoryuken too. The first detector in the order
that completes takes the move; the others find the character already in a special move and do nothing. For Ryu the
order is Tatsumaki, Shinku Hadouken, Shoryuken, Shakunetsu Hadouken, Hadouken, which is why a Shoryuken motion
followed by a Hadouken-like finish gives the Shoryuken.

## Charge commands

Charge characters (Blanka, Guile, Chun-Li, E. Honda, M. Bison, Balrog, Vega, Dee Jay) have detectors with four
steps: **charge**, **let go**, **release direction**, **button**.

1. **Charge.** Hold the charge direction while a counter runs down. Any position containing the direction counts:
   back, down-back and up-back all charge back; down, down-back and down-forward all charge down. Letting go of the
   direction before the counter finishes starts the charge again from the beginning.
2. **Let go.** Once charged, the charge is **kept as long as the direction is held**, with no time limit. Walking
   back, blocking or crouching all keep it, as long as the stick never leaves the charge direction.
3. **Release direction.** When the charge direction is released, a random window is drawn from the same table as
   the motions (so the next direction must come within 7 ticks to be certain). Back charges need **exactly forward**
   (Balrog's ground dashes: exactly down-forward). Down charges accept **any upward position**.
4. **Button.** For most charge moves a **press window** opens: heavy within 8 ticks, medium 10, light 12. The rest
   use the 12-tick motion rule (heavy 8, medium 10, light 11) or a plain window for any strength.

### Charge times

| Character | Move | Charge | Time (ticks) |
|---|---|---|---|
| Blanka | Rolling Attack, Backstep Rolling | back | 60 |
| | Vertical Rolling | down | 60 |
| Guile | Sonic Boom | back | 60 |
| | Flash Kick | down | 60 |
| Chun-Li | Kikoken, Spinning Bird Kick | back | 60 |
| | Up Kicks | down | 60 |
| E. Honda | Super Zutsuki | back | 60 |
| | Sumo Smash | down | 60 |
| M. Bison | Psycho Crusher | back | 60 |
| | Double Knee Press | back | **78** |
| | Head Stomp, Devil Reverse | down | 60 |
| Balrog | Dash Straight, Dash Ground Straight | back | **70** |
| | Dash Upper | back | 60 (old Balrog 62) |
| | Dash Ground Upper | back | 62 |
| | Buffalo Headbutt | down | 65 |
| Vega | Rolling Crystal Flash | back | **70** |
| | Scarlet Terror | down-back | **70** |
| | Flying Barcelona, Sky High Claw | down | 60 |
| Dee Jay | Air Slasher, Double Rolling Sobat | back | 60 |
| | Jackknife Maximum, Machine Gun Upper | down | 60 |

Each move counts its own charge, so one back charge feeds every back-charge move at once. A Psycho Crusher is ready
after 60 ticks of back, a Double Knee Press only after 78.

### Charge supers

The charge supers charge first, then ask for forward, back, forward (or forward, back, up) with motion windows:

| Super | Charge | Then | Notes |
|---|---|---|---|
| Guile: Double Somersault | down (not down-forward), 60 | forward, back, up + kick | holding down-forward resets the charge; moving from down-back to down-forward counts as the release at once |
| Blanka: Ground Shave Rolling | back, 60 | forward, back, forward + punch | 16-tick button window, any strength |
| Chun-Li: Senretsukyaku | back, 60 | forward, back, forward + kick | holding forward keeps the button window open; a window running out restarts the charge rather than dropping it |
| E. Honda: Oni Muso | back, 60 | forward, back, forward + punch | as Chun-Li's |
| M. Bison: Knee Press Nightmare | back, 70 | forward, back, forward + kick | |
| Balrog: Crazy Buffalo | back, 70 | forward, back, forward + punch or kick | windows +8; punch or kick picks the version |
| Vega: Rolling Izuna Drop | down (not down-forward), 60 | forward, back, up + kick | windows +8 |
| Dee Jay: Sobat Carnival | back, 60 | forward, back, forward + kick | |

### Charge quirks

- **Vega's Scarlet Terror** must be charged in **exactly down-back**; any other position drops it. Once fully
  charged, any back position keeps it.
- **Projectiles:** Guile's Sonic Boom, Chun-Li's Kikoken and Dee Jay's Air Slasher are refused while that
  character's previous projectile is still on screen. The motion projectiles (Hadouken and the rest) are refused the
  same way.

## Full-circle motions (360 and 720)

Zangief's Spinning Pile Driver and T. Hawk's Mexican Typhoon are read differently from every other motion:

- The stick is read **as it is, not turned to the facing**, and only the four **exact cardinal** directions count.
  Diagonals and neutral do not break the motion; they use up the window.
- The **first direction can be any of the four**, and the second sets the way round (either way works). Then the
  opposite of the first, then the opposite of the second. That is three quarters of a circle through all four
  cardinal directions, so **up is always needed**.
- Each step has a random window from the usual table. The button window counts up to 14 ticks: heavy within 8,
  medium 10, light any time.
- **Pressing up does not lose the move to a jump.** A command completed while the jump is only starting still comes
  out on the ground; in the air it never does. *(Inference: the part of the jump where it still works is its
  start-up, before the character leaves the ground.)*
- **Range.** The throw needs the opponent on the ground, not in hit stun, and inside the throw's reach (the Pile
  Driver's reach is longer than the Typhoon's). Out of range, the Pile Driver comes out as its whiffed grab, and
  another punch during the whiff tries again; the Typhoon simply waits, and another punch inside the window tries
  again.
- **Final Atomic Buster and Double Typhoon** are the same idea twice over (eight cardinal directions, 630 degrees),
  with windows of 16 to 23 ticks and an 18-tick button window for any punch, which may be pressed again inside it
  if the first was out of range.

## Mash moves

E. Honda's Hundred Hand Slap, Blanka's Electric Thunder and Chun-Li's Lightning Legs start from repeated presses of
one button:

- Each button keeps its own count of **new presses** (releases do not count here).
- Each press restarts that button's timer: 15 ticks for light, 12 for medium, 9 for heavy. If the timer runs out the
  count goes back to zero, so the gap between presses may be at most 14, 11 or 8 ticks.
- **E. Honda starts on the 4th press of one button; Blanka and Chun-Li on the 5th.**
- The version is the lightest button that has reached its count and was pressed on that tick.

Keeping the move going:

- **Blanka, Chun-Li (and old E. Honda):** each press keeps it going for 15 more ticks, and pressing another button
  changes its strength on the spot. It stops when the presses stop. Old E. Honda can also be slid left or right with
  the stick while slapping.
- **E. Honda and Dee Jay's Machine Gun Upper:** the strength is fixed at the start; the move runs in stages of 5
  presses each (every punch press restarts a 10-tick window), at most three stages. It stops early when a stage's
  window runs out. *(Inference: mashing faster finishes the move sooner, since 15 presses complete all three
  stages.)* Modern E. Honda slides forward while slapping (the medium and heavy versions faster).

## Holds and escaping them

Several characters' throws hold the opponent and hit repeatedly (Zangief, T. Hawk, E. Honda, Blanka, Dhalsim, Ken,
Balrog). Both players mash:

- The held player has a counter set to a base value plus a random amount. **Each tick, moving the stick out of
  neutral takes 3 off, and a new button press takes 1 off.** When it falls below zero, they escape. Rolling the
  stick is worth three times as much as pressing buttons.
- The holder has a counter of their own; their mashing empties it, and each time it empties the next hit of the
  hold comes at once. Mashing as the holder makes the hold hit faster.
- The computer, held, escapes by chance each tick according to its strength level instead.
- Zangief's holds: the held player starts around 35, Zangief around 12, and the hold lasts at most 150 to 180 ticks.
  An escape or the end of the hold is followed by a short recovery.

## Hold-and-release moves

**Balrog's Turn Punch:** hold all three punches or all three kicks, then let go. Released before 30 ticks it does
nothing. Otherwise the time held sets its level, 0 to 7:

| Held (ticks) | under 121 | 121 | 241 | 481 | 961 | 1441 | 1921 | 2401 |
|---|---|---|---|---|---|---|---|---|
| About | under 2 s | 2 s | 4 s | 8 s | 16 s | 24 s | 32 s | 40 s |
| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |

## Other special inputs

- **Dhalsim's Yoga Teleport:** forward, down, down-forward, or back, down, down-back, then all three punches or all
  three kicks on the **same tick** (pressed or released). Every step, the buttons included, has a random window from
  the usual table, so there is no fixed 12-tick button window here. Where he lands depends on punch or kick, the side
  he starts on and the side the opponent is on.
- **Fei Long's Rekka Ken:** the next rekka's motion is read on every tick of the one before, hit freeze included.
  A good input readies the next hit for 10 ticks, and it takes the new button's strength. Whether the earlier rekka
  hit or missed does not matter.
- **Cammy's Hooligan Combination:** its first step accepts any position containing back, unlike other motions.
- **Vega's back flip:** all three punches or all three kicks together.

## When a completed command is allowed out

Finishing the input is not enough: the move only comes out if the character can act. When the command completes the
game checks, in this order:

- **Nothing comes out** while the players are frozen (round start, a super's pause), after the round is won, during a
  throw's hold, or while already in a special move.
- **While being hit or thrown,** the move is stored as a reversal instead (see below).
- **During a normal attack** the move needs the attack's **cancel window** to be open:
  - The window opens as the normal starts and lasts about **6 ticks** for specials (5 for E. Honda, Zangief,
    T. Hawk and Fei Long), counted only outside hit freeze; for supers about **7 ticks** (6 for those four),
    counted through hit freeze too.
  - Every normal gets the same window, and **contact is not needed**: a special can cancel a normal that misses,
    as long as it comes early enough. *(Inference from the order the game runs things: the counts above are from
    the tick the normal starts.)*
  - **Hit freeze** (the pause when an attack connects) stops the specials' count, so a normal that connects early
    keeps its cancel open for the length of the freeze. The command detectors keep running during the freeze, so a
    motion finished during it comes out at once.
  - A super cancel uses its own count, which keeps running through hit freeze, and needs a full meter.
- **The old characters** (picked by code at the select screen) cannot cancel into a super: they have no supers.
- **From the air:** only moves made for the air come out there (Ryu's, Ken's and Akuma's air Tatsumaki, for
  example), during a jump attack's cancel window, and only above a minimum height that differs by move. Ground
  specials never come out in the air.
- **Not on a tick when the character blocks or takes damage.**

If the move is held back, its detector does not forget the motion: it stays at the button step until its window runs
out. A button *release* inside that window can then still bring the move out once the character can act. This is
why releasing a button just after a normal's recovery, or just after a block, can give a special that seemed too
late.

## Reversals

A reversal is a special move that comes out on the very first tick a character can act after being hit, blocking,
being knocked down or being thrown.

- The detectors run during stun, so the motion can be done while still reeling.
- A command completed while stunned (its button pressed or released) is noted as a reversal **for that tick only**:
  the game clears the note at the start of every tick. So **the move comes out only if its command completes on the
  exact tick the stun ends**; one tick too early or too late gives nothing.
- Because a release counts as much as a press, there are two chances in one button: press during the stun to finish
  the motion, then release on the tick the stun ends.
- If two commands complete on the same tick during stun, the first in the detector order is the one stored.

## Game speed and slowdown

**Turbo.** The speed chosen at the select screen (or the operator's setting) does not shorten anything in the game's
counts. It adds **extra ticks** between frames, paid for by the processor's **spare time**. Each frame brings one tick;
besides that, the game counts the passes its main loop makes while it has nothing else to do, and every so many passes
runs an extra tick. The higher the speed, the fewer passes an extra tick takes: one every 129, 113, 97, 81 or 65
passes, from the normal speed up to the fastest Turbo (the speed's threshold sits at `0xFF8CD3`, the pass counter at
`0xFFE1CC`). How many extra ticks that makes in a second depends on how much spare time each frame leaves.

So at the Turbo speeds:

- every window, charge time, press window and mash timer passes faster in real time, in proportion to the extra
  ticks;
- an extra tick sees the same controls as the tick before it, so a stick position held for one frame can count for
  two ticks.

**Slowdown.** Because the extra ticks come from spare time, the game slows down when it is busy. With more on screen
(projectiles, hit sparks, both characters in large animations, stage effects) the main loop makes fewer spare passes
each frame, fewer extra ticks are earned, and the game falls back towards one tick per frame: the familiar Turbo
slowdown. Input timing slows with it, since every window counts ticks, so a motion is easier to complete during
slowdown than at full Turbo speed. The faster the speed setting, the more there is to lose, so the slowdown is most
noticeable at the fastest Turbo.

**The knockout's slow motion.** The hit that knocks a character out starts a slow motion counter of **180 ticks**
(`0xFF82F2`, set by the knockout's effect once the hit freeze is over). While it runs, the fight's logic steps on
only **one tick in three** (the frame-skip counter at `0xFF830F`, reloaded from `0xFF8310`); on the others only the
picture is drawn. At the normal speed that is 3 seconds of real time and 60 steps of the fight. The win poses wait
until it is over. *(A shorter half-speed slow motion of 60 ticks exists too; the knockout of a clean hit uses the
180-tick one.)*

## Summary: making a move come out

- Keep each step of a motion within **7 ticks** of the one before and it always works; slower steps are a gamble.
- Press the button within **8 ticks** of the last direction for the heavy version.
- A **released** button counts as a press: use it to finish motions late, to buffer through blocks and recoveries,
  and as a second chance at reversals.
- Charge for at least **60 ticks** (70 or 78 for a few moves), then release and press **exactly forward** within
  7 ticks for a certain charge move.
- Cancel a normal into a special in its **first few ticks**, or during its hit freeze.
- Reversals are **one tick**.
- At Turbo speeds all of this is shorter in real time, and longer again during slowdown.
