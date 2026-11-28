# Hits, damage, dizzies and throws

What happens in *Super Street Fighter II Turbo* from the moment an attack connects until both players can act again:
how damage is worked out, how long the pauses and stuns last, how guarding is decided, how knockdowns, juggles and
dizzies work, and how throws are made, ranged, softened and escaped. Everything here was read from the game's own
logic; where a point is an inference rather than read directly, it says so. Time is counted in **ticks**, one step of
the game's logic, about one frame at the normal speed (see the special moves document for Turbo).

## Strength level: the hidden number behind damage

Every player has a **strength level** from 0 to 31 that scales both the damage they deal and the damage they resist.

- **A human player is always 16.**
- **The computer's** follows the game's difficulty (its strength level is the difficulty divided by 8). The
  difficulty rises during a fight: every guarded hit and every throw, by either player, raises it, as do the human
  player's special moves and the passing time (it also falls back after rounds and fights, and in this version never
  goes below a floor set by the difficulty setting). So a computer opponent tends to hit harder and take less as the
  fight goes on. The [computer opponent](gameplay-computer-opponent.md) document has the full rules.
- **In a two-player game**, the player behind in rounds gets a random bonus of 0 to 8 for the next round, most often
  3 to 5: a small comeback rule.

## Damage

A hit's damage is worked out in steps:

1. **Base damage.** Each attack has a damage class. The class gives a value that grows with the attacker's strength
   level. At the human level (16) the classes run 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 38, 42, 46 and 50,
   plus one class that always does 4. Across strength levels 0 to 31 the weakest class goes from 7 to 17 and the
   strongest from 40 to 55 (in some regions' versions of the game the values climb faster above level 16, up to 22
   and 60). A few classes take a share of the defender's remaining life instead of a fixed amount (half or three
   quarters of it, within set limits). Light, medium and heavy have no rule of their own: stronger attacks simply use
   stronger classes. **Projectiles** use strength level 0 for their base damage unless the projectile is marked to
   use its thrower's level.
2. **Variation.** A random amount is added, from a spread the attack names: small spreads such as -2 to +3, larger
   ones such as -10 to +10, or a fixed bonus (+6 up to +64) for some attacks. **An attack may use a different
   variation when its attacker's life is below 60 (of 144)**, so some moves hit harder (or less hard) when their
   user is in danger. *(Which moves use which variation was not surveyed.)* For a projectile the test reads the
   projectile's own value rather than its thrower's life, so a given projectile always uses the same one of its two
   variations. The result is at least 1.
3. **Defence.** The defender's defence takes off a share of the damage: at the human strength level, **5/32** for
   most characters, **7/32** for E. Honda, Blanka, M. Bison, Sagat, Balrog and T. Hawk, and **10/32** for Zangief.
   The share grows with the defender's strength level (Zangief's from 3/32 to 14/32 across levels 0 to 31), so a
   strong computer opponent takes noticeably less. The old versions have the same defence as the new.
4. **Low life.** A defender with little life left takes less: below 31 life, damage is cut by 4/32 (life 26 to 30)
   up to 24/32 (life 5 or less). The last few points of life are the hardest to take.
5. **Guarding**, if the hit was guarded (see [Chip damage](#chip-damage)).

What the game does **not** have: no combo damage scaling, no counter-hit bonus for hitting an opponent mid-attack, no
first-hit bonus to damage, and no difference between specials and supers beyond their damage classes. Each hit of a
multi-hit move is worked out in full on its own.

Full life is **144**. A hit that takes life below 0 knocks the player out.

### Chip damage

A guarded special or super still does damage, reduced by an amount the attack sets (halved, quartered and so on, at
least 1). An attack that sets no reduction but is marked for chip does a quarter, which is how projectiles chip.
Guarded normals do none. **Chip damage can knock out**:
a guarded hit that empties the life counts as a landed knockout.

### Knockouts and time

- The round ends on the first tick a player's life is below 0.
- Both below 0 on the same tick is a **double knockout**: a draw.
- When time runs out, the player with more life wins; equal life is a draw.
- The hit that knocks out starts the slow motion described in the special moves document.

## Hit freeze, hit stun and block stun

When an attack connects, three things follow:

1. **Hit freeze.** Both players stop for **14 ticks** (the screen-shaking pause). Some moves set their own values
   (many specials use shorter ones). **A projectile hit does not freeze its thrower at all**: the defender stops for
   14 ticks, and the projectile itself pauses for 14 (10 for the strongest, super-type projectiles). The freeze is
   the same whether the hit was guarded or not. During it the defender shakes, the attacker's animation waits, and
   the command detectors keep running (see the special moves document on cancels).
2. **Pushback.** After the freeze, the defender slides back a step each tick along a set path, by the attack's
   strength:

   | Strength | Ticks | Distance (pixels) |
   |---|---|---|
   | Light | 11 | 30 |
   | Medium | 16 | 54 |
   | Heavy | 20 | 78 |

   A move may name a different path on a hit (shorter or longer), but never on a guard, and some kinds of attack
   always use the heavy or the light path whatever their strength.
3. **Recovery.** The defender can act once the path ends.

So with the usual freeze, a hit or a guard leaves the defender unable to act for about **26, 31 or 35 ticks** for a
light, medium or heavy attack. **Standing and crouching take the same time, and a guarded attack takes as long as a
landed one** (unless the move sets its own path on hit).

**In the corner,** a defender who cannot slide back stays put, and the **attacker is pushed back** by the same amount
instead.

**Trades.** On a tick when both players' attacks connect, both hits land, each with its own freeze and reaction.

**Multi-hit attacks** wait a set time between their hits on the same opponent (10 or 18 ticks by the attack's kind).

## Guarding

### When a guard starts

Holding back does not guard on its own: it walks backwards. A guard starts only when back is held **and** there is a
threat:

- the opponent is attacking within **224 pixels**, or
- the opponent's projectile is within 224 pixels and coming towards you (112 pixels once it has passed and is going
  away).

So a character holding back stops walking and guards as soon as an attack starts nearby, even one that will not reach.

### High and low

A hit is guarded only if the defender's current pose is a guard: standing or crouching.

| Attack | Standing guard | Crouching guard |
|---|---|---|
| Most normals and specials | guards, except a hit on the legs | guards |
| Jump-ins and overheads | guards | **hit** |
| Sweeps and lows | **hit** | guards |
| Some other attacks (many specials and projectiles) | guards | guards |

*(The leg exception is inferred from which part of the body the hit touched.)*

### No guard in the air

An airborne player cannot guard.

### Cross-ups

Back is judged from your facing, and **facing only turns once the players are more than 24 pixels apart**. A jump-in
that crosses over and lands closer than that is guarded by holding the old back, the direction away from where the
attacker came from.

## In the air: air hits and juggles

- **Most hits on an airborne player** send them up and back down **onto their feet**, straight back to neutral, with
  no time on the floor. No input is involved.
- **Some attacks knock an airborne player down** instead.
- **Juggles.** Certain attacks put the opponent in a juggle state; a juggled player can only be hit by juggle
  attacks, and only up to 3 or 5 hits depending on the attack. Getting up resets the count. *(Inference: what
  otherwise stops a player being hit again after an air hit is that their falling poses cannot be hit.)*

## Knockdowns and getting up

- **Knockdowns** come from sweeps (which only a crouching guard stops), from the launching specials, and from some
  air hits.
- A knocked-down player lies on the floor for **10 ticks**, then plays their get-up animation. **There is no quick
  rise**: nothing pressed on the floor makes it shorter.
- A player knocked into a wall is held there for 12 ticks; a knockdown into the corner pushes the attacker back up
  to 54 pixels (for as long as the knocked-down player touches the corner).
- **On getting up** (and on landing from an air hit), the player **cannot be thrown** for a random **11 to 29
  ticks** (rarely only 1).
- A reversal is checked on the first tick a player can act after **any** recovery: getting up, the end of hit stun or
  block stun, and landing from an air hit (see the special moves document).
- Getting up gives **no protection from stun**: hits after a knockdown add stun as usual.
- *(No timed invulnerability on getting up was found in the code; any would come from the get-up animations.)*

## Dizzies

Every landed hit adds **stun points**; when they cross the threshold, the player is dizzied.

### How much stun a hit adds

- **Normal attacks and most specials:** by strength, **2** for light, **8** for medium, **13** for heavy (a few hit
  reactions use slightly different amounts, such as 4, 8 and 14).
- **Some attacks** set their own amount, from 1 up to 31. **Throws** add 10. Projectiles add 8 or 12.
- **A small random part** is added to every hit: -3 to +3, balanced to average zero.
- **Some characters are easier to dizzy:**
  - Guile, Cammy and Dee Jay take an extra point now and then (1 hit in 8);
  - Dhalsim and Vega take about one extra point per hit on average (up to 3).
- **Guarded hits add nothing.**
- **A throw on a dizzied player** standing in the stun adds no stun and ends the dizzy; a throw while they are still
  falling re-dizzies them.

### The threshold

**30** points for the first dizzy, **34** for the second and **35** after that. It is the same for every character,
and the count **starts again every round**. A throw's stun is judged against the **thrower's** own count instead of
the thrown player's (see the bugs and quirks document).

### How stun wears off

Each hit also adds time to a **stun timer** (between 20 and 130 ticks per hit, more for heavier hits; 100 for a
throw). The timer runs down by one each tick, and **when it reaches zero all the stun points are wiped at once**.
Stun does not drain gradually. A combo landed before the timer runs out keeps adding to the same total, and each hit
also extends the timer.

### Protection

- **A hit on a dizzied player ends the dizzy**, adds no stun, and then hits add no stun for **60 ticks**.
- Waiting or mashing out of a dizzy gives **no** such protection, and nor does getting up from a knockdown.
- **While a dizzied player is falling** (knocked down dizzy), any hit re-dizzies them at once.
- There is no "never twice in a row" rule; the rising threshold does most of that job.

### How long a dizzy lasts

The knockdown, then a standing stun of **60 to 210 ticks**, drawn at random. The first dizzy of a round tends to be
shorter: most often 90 to 120 ticks, against 150 to 180 later (a re-dizzy while falling counts as a dizzy too).

**Mashing out:**

- Each direction pressed **out of neutral** scores 2, and a tick with any new button press scores 1.
- Every 3 points skip the rest of the current frame of the dizzy animation.
- Tapping the stick out of neutral and back is worth twice as much as pressing buttons; rolling it round without
  passing through neutral scores nothing.

The computer mashes by chance, faster at higher difficulty. Zangief, M. Bison and T. Hawk mash fastest.

**Akuma** has no standing stun after a dizzy: he falls with the stars but gets up straight away (and then has the
60 ticks of stun protection).

## Throws

### Making a throw

A standing **medium or heavy** button pressed with a direction held first tries a throw; if the opponent is not in
range, the normal attack comes out instead.

- **Direction:** left or right for most characters. E. Honda, Blanka, Chun-Li, Guile and one of Balrog's punch throws
  also accept up (any direction but down); Zangief's crouching throw takes left, right or down.
- **Buttons** (punch throws and kick throws are separate throws where a character has both):

  | Character | Throws |
  |---|---|
  | Ryu, Ken, Akuma, Dee Jay, Fei Long, Cammy | medium/heavy punch, medium/heavy kick |
  | E. Honda | medium punch, heavy punch, heavy kick |
  | Blanka | heavy punch |
  | Chun-Li | medium or heavy punch |
  | Guile, Dhalsim | medium punch, heavy punch |
  | T. Hawk | medium punch, heavy punch, heavy kick |
  | Zangief | medium/heavy punch and kick standing, and crouching medium/heavy punch |
  | M. Bison, Sagat, Balrog, Vega | medium/heavy punch |

### Range

A throw reaches a set distance in front of the thrower, and the opponent can be thrown from slightly further by their
own **throwable width**. Normal throws reach about **48 pixels** for most characters (Ryu, Ken, Guile, Chun-Li, Sagat,
Vega, T. Hawk, Dee Jay), **52** for M. Bison, **64** for E. Honda, Blanka, Dhalsim and Balrog, **69** for Zangief,
and only **42** for Cammy and **40** for Fei Long.

How far out a character can be thrown from:

| Throwable width (pixels) | Characters |
|---|---|
| 25 | Chun-Li, Cammy |
| 27 to 30 | Ryu, Ken, Akuma, Balrog, E. Honda, M. Bison, Vega, Fei Long, Blanka, Guile, Dee Jay |
| 32 | Sagat |
| 35 | Dhalsim, T. Hawk |
| 45 | Zangief |

**Zangief is by far the easiest character to throw, and Chun-Li and Cammy the hardest.** The command throws reach
further: the Spinning Pile Driver about 111 pixels, T. Hawk's Mexican Typhoon about 83.

### When a throw fails

- The opponent is in the air (except for air throws), being hit or thrown already (a dizzied player, though, can
  be thrown), or in a pose that cannot be hit.
- The opponent got up from a knockdown in the last 1 to 29 ticks (random).
- Either player was hit or blocked on that tick, or has no life left.
- **The tick a jump lands:** a throw pressed on landing comes out as the normal attack instead.
- **Ryu, Ken and Akuma** cannot throw for 2 ticks after landing from an air Tatsumaki.
- The computer's scripts can make it unthrowable for a while.

*(Inference: there is no throw protection after block stun or hit stun ends, so a player can be thrown on the first
tick they can act after a guard.)*

### Both players throw at once

Each tick, the game picks at random which player it handles first. **When both throw on the same tick, the one handled
first wins: a coin toss.**

### Softening a throw

A thrown player can **soften** the throw by holding left or right and pressing a medium or heavy punch or kick within
the first **14 ticks** of being thrown. A softened throw does **half damage**, and the thrown player recovers from a
hit reaction rather than being thrown fully. *(Inference: this is the landing on their feet.)*

- **Command throws cannot be softened** (the Spinning Pile Driver, the Final Atomic Buster, the Flying Power Bomb, the
  Typhoons, E. Honda's Oicho Throw, Vega's Izuna Drop, Cammy's Hooligan grab).
- A human playing an **old character** cannot soften.
- A throw that dizzies is not softened; a throw that would knock out still knocks out, softened or not.
- The computer softens by a random chance by its strength level.

### Air throws

Some characters can throw an airborne opponent while jumping, as long as the thrower is high enough above the floor,
with left, right or down held: Chun-Li (medium/heavy punch), Guile (medium/heavy punch or kick), Ken (medium/heavy
kick), Cammy (medium/heavy punch or kick), Fei Long (medium/heavy punch), Zangief (punches and kicks), and Vega
(medium/heavy punch when high enough, and the Izuna Drop from his wall dive).

### Throw damage

- A throw's damage comes from its damage class and the thrower's strength level, with the low-life cut but **no random
  variation and no defence**. Some special throws use the full calculation instead.
- The damage is decided at the grab and **taken when the thrown player lands** (or hits a wall). A throw that would
  knock out does so at once.
- No damage once the round is won.
- Every throw adds **10 stun points** and 100 ticks to the stun timer.
- **Each hit of a hold throw can knock out** (Blanka's bite, E. Honda's, Zangief's, Dhalsim's, Ken's, Balrog's and
  T. Hawk's holds); the hold lets go at once on a knockout. Only the in-between slams of a few multi-part throws stop
  at 0 life (Vega's Rolling Izuna Drop, T. Hawk's Double Typhoon, Zangief's Flying Power Bomb and Final Atomic
  Buster), leaving the knockout to the throw's last hit.
- For 28 ticks after a throw, the players do not push each other apart.

Escaping holds by mashing is described in the special moves document (the stick out of neutral 3 points a tick, a
tick with a new button press 1).

## Summary

- Damage depends on the attack, the attacker's and defender's **strength levels** (16 for humans), a **random
  variation**, the defender's **defence** (Zangief the toughest), and the defender's **remaining life** (the last
  points are the hardest to take). There is no combo scaling and no counter-hit bonus.
- A hit or a guard freezes both players **14 ticks**, then pushes the defender back for **11, 16 or 20 ticks** by
  strength; in the corner the attacker is pushed instead.
- Guarding needs back held **and** an attack or projectile nearby. Crouch against lows, stand against jump-ins, and
  there is no guard in the air.
- There is **no quick rise**. Getting up gives **11 to 29 ticks** (rarely 1) of throw protection, and no stun
  protection.
- Dizzy at **30** stun points (then 34, 35, starting again each round); stun wipes all at once when its timer runs
  out; tap the stick out of neutral to wake up.
- Throws reach about 48 pixels, are easier against wide characters (Zangief) and harder against narrow ones (Chun-Li,
  Cammy), can be softened within 14 ticks, and a same-tick throw is a coin toss.
