# Known bugs and quirks

Everything unusual found in *Super Street Fighter II Turbo*'s own logic while it was decompiled and studied: likely
bugs in the original game, quirks that are deliberate or harmless but surprising, and the computer opponent's
exploitable habits. Everything here was read from the game's logic; nothing has been changed (the decompiled game
plays exactly as the arcade board does). Where a point is an inference rather than read directly, or has not been
seen in play, it says so. Time is counted in **ticks** (one step of the game's logic, about one frame at the normal
speed). The other gameplay documents explain the systems these belong to:
[special moves](gameplay-special-moves.md), [hits and damage](gameplay-hits-damage.md) and
[the arcade ladder](gameplay-arcade-ladder.md).

## Likely bugs

These look like mistakes in the original game: code that does something other than what its surroundings suggest.

### Special moves

- **Cammy's Spin Drive Smasher as a reversal** stores its strength in the Cannon Spike's strength instead of its own.
  The super itself reads no strength, so the only effect is that the Cannon Spike's stored strength is overwritten.
- **Reversals that ignore the latch.** Several moves note themselves as the stored reversal without first checking
  whether another move already has, unlike most moves, so they can overwrite a reversal already waiting from earlier
  in the same tick: Guile's Sonic Boom, E. Honda's Super Zutsuki and Dhalsim's Yoga Teleport; and among the old
  versions, Blanka's Rolling Attack, Vega's Rolling Crystal Flash, Dee Jay's Double Rolling Sobat, M. Bison's Psycho
  Crusher, Balrog's Dash Straight, Ryu's Tatsumaki, Guile's Sonic Boom, Chun-Li's Spinning Bird Kick, E. Honda's
  Super Zutsuki, Dhalsim's Yoga Teleport and Fei Long's Rekka Ken.
- **Vega's Flying Barcelona Attack:** a kick *pressed* (not released) during the move's button step hands on a fixed
  "all kicks" value where the strength should be, so the attack's strength comes from a wrong value. Old Vega does the
  same.
- **Dee Jay's Sobat Carnival** works out the strength of the button that finished it and then never stores it.
- **Dhalsim's Yoga Teleport as a reversal** uses the strength of the **last teleport used**, not the button of the
  reversal, so it may land somewhere other than the button asked for.
- **Cammy's Hooligan Combination** checks its strength against its button window even when the punch comes on the
  up-forward step, where that window may be left over from an earlier attempt. *(Inference.)*
- **E. Honda's Super Zutsuki** effectively has no strength timing rule: the values it checks are all zero, so every
  strength is accepted for as long as the button window lasts.

### Throws and dizzies

- **Zangief's Final Atomic Buster** looks up a throw box beyond the end of Zangief's own, which lands on Dhalsim's
  first box: its reach is smaller than the Spinning Pile Driver's. *(Inference that this is unintended.)*
- **The stun of a throw** is judged against the **thrower's** dizzy threshold (30, 34, then 35, by how many times
  the thrower has been dizzied this round) and advances the thrower's step, not the thrown player's. A player who has
  been dizzied makes their own throws dizzy less easily.
- **Old characters' special cancel windows** are read with the wrong index for a human playing an old character, so
  their windows come from their neighbours' entries: old E. Honda, Chun-Li, Sagat, Dhalsim, Vega and Dee Jay get 7
  ticks where their new versions have 5 or 6, while old Blanka and Cammy get 5 (new: 6), and old Zangief and T. Hawk
  get 6 (new: 5).

### The computer opponent

- **Linked play's time pressure:** in the linked (multi-cabinet) game, the computer's check for a running-out clock
  compares the clock, stored as decimal digits, against plain numbers, so it fires at 39 and 19 seconds instead of 60
  and 30.

### Other

- **Old Cammy's medium jump** never tries an air throw, and her standing kick throw is tested with her punch throw's
  reach. *(Old Cammy is the old version selected by code.)*
- **The guard's cross-up memory** (a short "the sides just switched" mark set while guarding) is read from the
  **attacker** instead of the defender. Starting an attack clears it, so in practice it is almost never used.

## Quirks

Behaviour that is deliberate or harmless, but surprising.

### Inputs

- **Motion windows are random.** Each step of a motion has a time limit drawn at random, from 8 to 15 ticks (half the
  time 8), so the same input can work once and fail the next. Steps within 7 ticks always work.
- **A heavy button too late is ignored**, not turned into a lighter version; a lighter button within the rest of the
  window still works.
- **Blanka's Vertical Rolling** is the exception: a strength that comes too late forgets the whole motion.
- **A released button counts as a press** everywhere a command's button is read (negative edge), including
  reversals, which gives two chances at the one-tick reversal timing.
- **Reversals are one tick.** A stored reversal only comes out if its command completes on the exact tick the stun
  ends.
- **The 360 motions ignore facing** and need all four cardinal directions, up included.
- **Chun-Li's Senretsukyaku and E. Honda's Oni Muso:** holding forward keeps the button window open, and a window
  that runs out restarts the charge rather than dropping it.
- **Vega's Scarlet Terror** must be charged in exactly down-back; any other position drops it. **Guile's Double
  Somersault** is reset by holding down-forward, and counts a move from down-back to down-forward as the release.
- **Projectiles:** a fireball or boom is refused while that character's previous one is still on screen.
- **Command detectors run during hit freeze and during stun**, so motions can be prepared while reeling.
- **Special cancels need no contact**: every normal gets the same short cancel window from its start, paused during
  hit freeze, so a special can cancel a normal that misses (if early enough).
- **Old characters cannot cancel into supers** (they have none), cannot soften throws, and gain no super meter.

### Damage and stun

- **The computer gets stronger during a fight:** its strength level, which scales both its damage and its defence,
  follows its difficulty, which rises during the fight.
- **The player behind in rounds** (two players) gets a random strength bonus of 0 to 8 for the next round.
- **Some moves change their damage variation when their user's life is below 60** of 144.
- **The last few points of life are the hardest to take**: damage is cut by up to three quarters below 31 life.
- **No combo scaling and no counter-hit bonus.**
- **Chip damage can knock out**, and so can each hit of a hold throw (Blanka's bite, Zangief's headbutts and the
  like: a hold lets go at once when a hit knocks out). Only the in-between slams of a few multi-part throws stop at
  0 life (Vega's Rolling Izuna Drop, T. Hawk's Double Typhoon, Zangief's Flying Power Bomb and Final Atomic Buster),
  leaving the knockout to the throw's last hit.
- **Stun resets all at once** when its timer runs out, rather than draining; the dizzy threshold rises from 30 to 34
  to 35 with each dizzy.
- **Some characters are easier to dizzy:** Dhalsim and Vega take about one extra stun point per hit; Guile, Cammy and
  Dee Jay take one now and then.
- **A hit on a dizzied player ends the dizzy**; while a dizzied player is still falling, any hit re-dizzies them.
- **Akuma gets up from a dizzy with no standing stun.**
- **Region difference:** one attack's stun is 31 in one region's version of the game and 24 in the others.

### Hits, guarding and throws

- **Guarded hits stun as long as landed ones** (about 26, 31 or 35 ticks for light, medium and heavy).
- **Holding back is a guard only when an attack or projectile is near** (within 224 pixels); otherwise it walks back.
  A character holding back stops and guards as soon as any attack starts nearby, even one that will not reach.
- **Facing only turns once the players are more than 24 pixels apart**, so a close cross-up is guarded with the old
  back.
- **No quick rise**: nothing pressed on the floor shortens a knockdown.
- **Throw protection on getting up is random**, 11 to 29 ticks (rarely 1). *(Inference: there is none after block
  stun or hit stun.)*
- **Two throws on the same tick are a coin toss**: the game picks at random which player it handles first.
- **A throw pressed on the tick a jump lands** comes out as the normal attack.
- **Zangief is the easiest character to throw** (by far the widest throwable box), Chun-Li and Cammy the hardest.

### Speed and slowdown

- **Turbo comes from spare processor time.** The extra Turbo ticks are earned from the time each frame leaves over,
  so the game slows down when busy, and input windows (counted in ticks) get longer in real time with it.
- **A knockout plays the fight at one tick in three for 180 ticks.**

### Arcade Mode

- **Only 8 possible orders per character**: the first eight opponents always follow one of the character's 8
  prepared orders, picked at random.
- **The four new characters can meet themselves** in their first eight fights; the original eight never do. The
  bosses always meet themselves in the boss block.
- **The ladder is drawn once per game**: continuing with another character keeps the first character's order.
- **Beating a human challenger crosses their character off** the ladder, skipping that fight.
- **Akuma** replaces M. Bison when the fights so far took under 1,501 counts of the round clock (about 16 to 17
  minutes at the normal speed) or the score is 1,200,000 or more, but only in a game with **no continue and no second
  player joining**: either one switches the test off for the rest of the game.

## The computer opponent's exploitable habits

From reading the computer's logic. These are mechanisms; how much they matter in play depends on data the code
reads (its reaction scripts), so the confidence of each is given.

1. **Empty jumps draw the same reaction as jump-ins** (likely). The computer registers a threat only once an attack
   has actually started, and its reactions to a jumping player ask only whether the player is in the air and how
   high. An empty jump triggers the same response as a real jump-in; pressing the attack late in the jump avoids
   giving it a threat early.
2. **Cross-ups that land a little behind it** (possible). Its threat test only counts attacks right on top of it or
   in front of the attacker's facing; mid-air, the attacker still faces the way they took off.
3. **Staying just outside close range** (likely). The timer that moves it from waiting to its active plan restarts
   whenever the players are further apart than its body width plus 64 pixels, horizontally only.
4. **A fixed half-second lockout** (certain). In its main mode, when it fails its random roll to answer an attack up
   close, that answer stays locked out for 30 ticks while the threat lasts (it is lifted the moment the threat ends),
   and a 30-tick lockout also follows its other failed rolls.
5. **Scripted, not judged, guarding** (likely). Whether it guards standing or crouching comes from its script for the
   attack, not from the attack's actual height, and it drops the guard the moment the attack stops counting as a
   threat; while it is still answering one attack, a follow-up of the same reach gets no new reaction.
6. **Running the clock** (possible). Its level is the lower of a life rank and a time rank, so late in a round the
   clock alone limits which plans it uses.

Also: in one of its modes it ignores attacks entirely (every round starts in another mode); below a randomly drawn
life it switches to a second set of reactions; it plays different plans in the first round. It judges projectiles by
horizontal distance only. **"The computer reads your inputs" is half right**: it does not read the stick or buttons,
but it reacts on the very tick an attack starts, by that attack's reach, and in one of its modes without even
rolling a chance.

## Harmless oddities in the program

Found during the decompilation; they make no difference to play, and are listed only for completeness.

- Blanka's normal attacks have a piece of code that would pick their animation with a number partly taken from the
  distance between the players, but its button test can never pass, so it never runs.
- The start of each mash move clears the light button's press count three times and never the medium or heavy
  counts; it makes almost no difference, because a button not pressed on the very first tick has its count cleared
  then anyway.
- M. Bison's computer logic uses the Double Knee Press's working space as scratch for its Head Stomp and Psycho
  Crusher.
- Old Zangief's 360 kick hands a random number on in two of its steps; the Spinning Pile Driver's otherwise identical
  steps do not.
- Player 1's Hadouken fireball sets its colours twice.
- One channel of the linked game's cabinet link checks another channel's mailbox (probably harmless; not proven).
- Some strength values are counted 0, 1, 2 for a few moves (Blanka's specials, old Zangief's spins, the Final Atomic
  Buster) where every other move counts 0, 2, 4.
- The game's data sits among its code, and the game needs the program whole: leaving the code bytes out of the data
  changes how the game plays, so the data cannot simply be stripped of its code.
