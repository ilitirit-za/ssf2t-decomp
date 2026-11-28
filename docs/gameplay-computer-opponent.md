# The computer opponent

How the computer plays *Super Street Fighter II Turbo*: what it notices, how it decides what to do, the plans it
follows, how it guards and attacks, how often it reacts, and how the difficulty makes it stronger. Everything here was
read from the game's own logic and its data (the World version, 940223); where a point is an inference rather than
read directly, it says so. Time is counted in **ticks**, one step of the game's logic, about one frame at the normal
speed. A chance written as "n in 32" is exactly that: almost every random decision the computer makes picks one of 32
bits from a pattern that has n of them set.

The other gameplay documents explain the systems this one leans on: [special moves](gameplay-special-moves.md),
[hits and damage](gameplay-hits-damage.md), [the arcade ladder](gameplay-arcade-ladder.md) and
[bugs and quirks](gameplay-bugs-quirks.md), whose last part lists the computer's exploitable habits.

## In short

- The computer does not read your joystick or buttons. It reads the game's own state: whether you have started an
  attack, how far that attack reaches, whether you are in the air, where your fireball is.
- It plays from **scripts**: short plans for each character (walk to a distance, attack, jump in, wait, guard),
  chosen by how the fight is going, with answers ready for when you attack it and for a few chances it watches for.
- It enters special moves directly, with no motion and no charge. Its super needs a full meter, as yours does.
- Whether it reacts to an attack at all is a **roll**, and the odds improve with its **strength level**, which follows
  the game's difficulty and rises during play. A failed roll locks that reaction out for 30 ticks.
- It guards only when its plan or its answer says so, standing or crouching as the plan says, not by looking at the
  attack's height.

## What it sees

The computer's only window on you is the game's own data:

- **Your attacks.** When you start a normal or special move, the game marks you as attacking, and every animation
  frame of the move carries a **reach rank**. The computer looks the rank up in a table of reaches for your character
  and checks whether it is within that reach, measured from your front edge **on the side you face**. If you are
  closer than your own body width plus a little, it does not count as a threat in this test.
- **Your projectile.** A fireball (or any projectile) in flight is checked first, the same way, from the projectile's
  position with the projectile's own rank.
- **Your jump.** Whether you are in the air, rising or falling, and how high, is read directly. Some jumping attacks
  near either edge of the screen, moving toward that edge and within a set distance of the computer, are given a reach
  rank of their own, so that it answers them with its own answers.
- **Your stance.** When it starts an attack it copies whether your current animation is standing or crouching, and
  follows with crouching actions against a crouching opponent (inference from how the flag is used).
- **Your state.** Whether you are dizzy, how much life you have, whether you have hurtable boxes this frame, whether
  you can be thrown.

The only place the computer's code reads the joystick is a probe used for the human side. So an empty jump (no attack
pressed) does not register as an attack, and an attack registers on the very tick it starts.

## How it decides, tick by tick

Every tick, a computer-controlled player does this, in order:

1. **Bookkeeping.** Its strength level is copied from the difficulty, and its **AI level** (below) and its wait
   lengths are worked out again.
2. **Its timers and watches.** The plan's change timer runs; the **request checks** run (chances it watches for: you
   dizzy, you close, itself just recovered); the **threat watch** runs (whether you are attacking it, and whether it
   will answer).
3. **Its script** runs a step (not while it is being hit or thrown).
4. **Its state** (standing, crouching, walking, jumping, guarding, attacking) asks a ladder of questions, and the
   first that says yes acts:
   1. the round is over: win or lose pose;
   2. it is facing the wrong way: turn;
   3. it is following up a crouching opponent: crouch;
   4. a **request** is waiting: answer it;
   5. a **threat** is waiting: answer it;
   6. its script wants an attack: attack;
   7. its script wants a jump: jump;
   8. its script wants a guard: guard;
   9. otherwise: walk (or stand) as the script says.

   It can go round this more than once in the same tick, so it can decide and act in one tick.

## Scripts: the computer's plans

Each character has its own set of scripts. A script is a list of steps, each one of:

- **Step or walk** to a distance from you (a fixed one or a random one), or straight to a point.
- **Attack**: a particular normal, a special move, a throw attempt, or a projectile after a delay.
- **Jump attack**: jump in a direction and attack in the air when you come within a set range (a throw, an air special,
  a kick or a punch). The decision to attack in the air is itself a roll.
- **Guard**: hold a standing or crouching guard for a time (below).
- **Wait**: for a number of ticks; while its own fireball is out; while you are in the air above a height; while your
  fireball is still far; while you have no hurtable frame; or a random 60, 80, 100 or 120 ticks while you stay far.
- **Tests**: skip ahead unless you are within or beyond a distance, rising or falling within a height, dizzy, its meter
  is full, a throw is possible, or a random chance passes.
- **Control**: go back to the start of the script, hand over to another script, set its reaction mode, or (in some
  scripts) a short spell during which your strikes and fireballs pass through it.

A script never ends by itself: it loops or hands over.

### Which script

There are four kinds, and the computer is always running one of them:

| Kind | When | How it is chosen |
|---|---|---|
| **Main plan** | normally | the one for its current **AI level** |
| **Second plan** | when the main plan's timer comes up, or the plan hands over | a random one of 32, from one of two sets: the first set in round 1, the second from round 2 (except that in round 2 a computer that has already won a round goes back to the first set) |
| **Threat answer** | when it decides to answer your attack | a random one of 32 for the reach rank of your attack |
| **Request answer** | when a watched chance comes up | a random one of 32 for that chance |

The main plan's timer only counts while you are near (within your body width plus 64 pixels); when it comes up, a
roll decides whether it hands over now or waits another 30 ticks. When the threat or the request is over, it goes back
to the script it was running.

A second set of threat answers is used when its life is almost gone: when its life is no more than a random 0, 1 or 2
points.

### The AI level: life and clock

The **AI level** (0 to 7) picks the main plan and the set of second plans. It is the **lower** of two ranks, both of
which fall as the round goes on:

| Its own life (of 144) | 0-2 | 3-36 | 37-53 | 54-70 | 71-87 | 88-104 | 105-121 | 122-144 |
|---|---|---|---|---|---|---|---|---|
| Life rank | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |

| Seconds left | under 10 | 10-29 | 30-39 | 40-49 | 50-59 | 60-69 | 70-79 | 80 or more |
|---|---|---|---|---|---|---|---|---|
| Time rank | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |

So a computer that is losing life, or running out of time, switches to the plans written for lower levels. In the final
fight of the ending and in the linked game without damage it stays at level 7.

## Reacting to your attacks

The **threat watch** runs every tick. What happens when it finds one of your attacks in range depends on the
computer's **reaction mode**, which its scripts set:

- **Mode 0**: it ignores threats altogether.
- **Mode 1**: it answers every threat at once.
- **Mode 2** (how every round starts): it rolls. If the roll passes it answers; if it fails, it will not answer a
  threat for **30 ticks**.

When it answers, it switches to a threat answer for the reach rank of your attack. It goes back to its plan when the
threat is over (when your attack stops counting as one), unless the answer is marked to finish first.

The roll's chance depends on its strength level and its character. Ryu's, as an example:

| Strength level | 9 | 11 | 16 | 21 | 27 | 31 |
|---|---|---|---|---|---|---|
| Answers a threat (mode 2) | 16 in 32 | 18 in 32 | 21 in 32 | 28 in 32 | 31 in 32 | 32 in 32 |

Other characters differ by a point or two (Zangief a little less, M. Bison a little more).

### Watched chances (requests)

Besides threats, the computer watches for a few chances, each switched on and off by its scripts, and each a roll:

- **You are close**: you have come within its reach box.
- **You are dizzy**: always taken when the watch is on.
- **It has just got up** from a knockdown, **recovered from a hit**, or **recovered from guarding**.

For the first and the last ones, the chance by strength level is the same for every character:

| Strength level | 9 | 11 | 16 | 21 | 27 | 31 |
|---|---|---|---|---|---|---|
| Takes the chance | 13 in 32 | 14 in 32 | 16 in 32 | 18 in 32 | 22 in 32 | 26 in 32 |

A failed roll locks that watch out for 30 ticks. A request is answered before a threat.

## Guarding

The computer guards only when a script step says so (a guard step in its plan, or in a threat answer):

- **Standing or crouching** comes from the script step, not from the height of your attack. While it guards it can
  switch between the two as the script says.
- **How long**: a time from the script, or a random one: 20 ticks (1 time in 8), 30 (1 in 8), 42, 44 or 49 (1 in 4
  each).
- **It lets go early** when your attack (or your fireball) reaches the part of its animation that no longer
  threatens, or when the threat watch drops your attack.

Whether a hit is guarded is decided by the same rules as for a human player (the guarding animation and the attack's
height). A computer guarding standing against a low attack is hit, and so is one whose threat roll failed.

## Attacking

- **Special moves without motions.** The computer's scripts start a special move directly: there is no motion to
  enter and no charge to hold, so a charge character can use its specials at any moment its plan says.
- **Supers need a full meter**, and a script step that asks for one is skipped otherwise.
- **Hit confirms.** A script can pair an attack with a special move to follow. If the attack hits, the computer starts
  the special at once, cutting its own hit freeze short by 4 ticks.
- **Repeated normals.** During a normal, a roll can start the same attack again from its first frame, up to a count
  the script gives (inference: this is how it chains or repeats quick normals).
- **Throws** come from script steps that first check that a throw is possible: not locked out, you not in the air,
  not already hit or thrown, with hurtable boxes, and inside its throw box.
- **Akuma's second air fireball.** The computer's Akuma can throw a second fireball in the same jump, which the human's
  code cannot.

## Being thrown, dizzy and held

- **Softening a throw**: a human has 14 ticks to press a direction with a punch or kick; the computer gets a single
  roll. In this version:

  | Strength level | 9 | 11 | 16 | 21 | 27 | 31 |
  |---|---|---|---|---|---|---|
  | Softens a throw | 3 in 32 | 4 in 32 | 7 in 32 | 16 in 32 | 24 in 32 | 26 in 32 |

- **Shaking off a dizzy** and **struggling out of a hold**: each tick a roll decides whether it "mashes". At strength 9
  the chance is 3 in 32, at 16 it is 5 in 32, and at 31 about 20 in 32 (22 for the dizzy).
- **A gap at strength 21**: the dizzy roll's chance is 0 at strength 21 exactly, so a computer at that strength never
  shakes a dizzy off faster than the dizzy lasts. Difficulty 6 ("Hard") starts the computer at strength 21.

## Difficulty and strength

### The strength level

Every player has a **strength level** from 0 to 31 (see [hits and damage](gameplay-hits-damage.md)). A human is always
16. The computer's is the game's **difficulty level** (0 to 255) divided by 8, so it moves as the difficulty does. A
computer Akuma always plays at 31.

The strength level makes the computer:

- **Hit harder**: an attack that does 12 at strength 16 (a human's) does 11 at strength 9 and 22 at 31; one that does
  50 at 16 does 47 at 9 and 60 at 31 (before the random variation and the defence).
- **Take less**: the damage it takes is cut by about 6-12% at strength 9, 16-22% at 16 (a human's), and 31-37% at 31.
- **React more often**: every roll above.
- **Wait less**: most of the timed waits in its scripts last from 7 to 26 ticks at strength 9, 4 to 19 at 16, and 1
  tick at 31 (plus a small random amount; one kind of wait is always about 10).

### Where the difficulty starts and how far it goes

In this version the difficulty setting (1 to 8, the window's Game page; the game's service menu 0 to 7) sets only the
**floor**; the ceiling is always 255, and the progress through the ladder does not change it:

| Setting | 1 Easiest | 2 Very easy | 3 Easy | 4 Medium | 5 Medium hard | 6 Hard | 7 Very hard | 8 Hardest |
|---|---|---|---|---|---|---|---|---|
| Lowest difficulty | 72 | 88 | 104 | 120 | 136 | 168 | 216 | 255 |
| Lowest strength | 9 | 11 | 13 | 15 | 17 | 21 | 27 | 31 |

(Other regions' versions use a second table, with ceilings that rise along the ladder.)

### What moves it

The difficulty is kept for the whole game (it starts again at the floor with a new game) and moves with play, outside
two-player games:

| Event | Change |
|---|---|
| Every 240 ticks of fighting | +3 |
| A throw that connects, by either player | +2 |
| A guarded hit, by either player | +1 |
| A special move you start | +1 |
| End of a round: your attack presses that round | +1 for 31-40, +2 for 41-50, +3 for 51-59, +4 for 60 or more |
| End of a round: your hits on the computer, for each 100 attacks you started | +1 for 61-80, +2 for 81-90, +3 above 90 |
| End of a round you lost, by seconds left | -4 (20-39), -6 (40-59), -9 (60-79), -15 (80 or more) |
| End of a round the computer lost, by seconds left | +3 (under 20), +1 (20-39), +1 (60-79), +3 (80 or more) |
| A round you won, by your life left | +4 (113 or more), +3 (81-112), +1 (17-80), +3 (under 17) |
| A round the computer won, by its life left | -12 (113 or more), -9 (81-112), -3 (17-80), -6 (under 17) |
| A drawn round | +0 for the first, then +2, +8, +16, +20, +24, +32, +40, and +48 from the ninth on |
| Each step on along the ladder | a random -0, -2, -8, -10, -16, -20 or -32 |
| A continue | -24, -32, -40 ... rising with each continue, up to -99 |

So the computer gets stronger within a fight (the clock alone adds 3 every 4 seconds or so), more so the more you
attack, guard and throw, and eases off after it beats you, after a continue and between fights.

Two oddities in these rules:

- **"Your hits for each 100 attacks"**: the game counts hits landed on the computer against attacks the human started,
  so it measures your accuracy, not the computer's, despite how the counters are named.
- **Who "won"** a round, for the life rule, is judged by the side that won the previous match, which in a one-player
  game is the human's; in the very first match it is player 1's side. A player who starts a one-player game on player
  2's side therefore makes the computer weaker for the rounds they win, and stronger for the rounds they lose, until
  they win a match (inference from the rule as written).

## Character differences

Most of the computer's numbers are shared: the wait lengths are the same for every character, and so are the chances
for the watched chances. What differs is each character's scripts (their plans and answers), the reaches it measures
your attacks against, small differences in the threat chances, and each character's own move code (the computer's
special moves are separate code from the human's, and some differ in detail, such as Guile's Sonic Boom recovery being
picked by animation rather than button strength).

## See also

- [Bugs and quirks](gameplay-bugs-quirks.md), "The computer opponent's exploitable habits": empty jumps, cross-ups
  that land behind it, staying just outside its range, the 30-tick lockout, scripted guarding and the clock.
- [Hits and damage](gameplay-hits-damage.md): the strength level, guarding and throws in full.
