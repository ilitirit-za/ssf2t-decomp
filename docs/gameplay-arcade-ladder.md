# Arcade Mode: how the opponents are chosen

How *Super Street Fighter II Turbo* decides the order of opponents in a one-player game, how a run moves through it,
when Akuma replaces M. Bison as the final opponent, and the window's option for a random order. Everything here was
read from the game's own logic and data; where a point is an inference rather than read directly, it says so. Time
is counted in **ticks** (one step of the game's logic, about one frame at the normal speed).

## The ladder

Every character has **8 prepared orders** of opponents, stored in the game. When a player chooses their character
for a one-player game, the game picks one of that character's 8 orders at random (each equally likely), using the
same random number generator as the rest of the game, so in practice the order cannot be predicted or chosen.

Every order has the same shape, **12 fights**:

| Fights | Opponents |
|---|---|
| 1 to 8 | eight of the regular characters, in the order's own sequence |
| 9 | Balrog |
| 10 | Vega |
| 11 | Sagat |
| 12 | M. Bison (or Akuma, see below) |

So a run always ends with the same four bosses in the same order; only the first eight fights vary.

### Who appears in the first eight

The first eight are drawn from the twelve regular characters (Ryu, E. Honda, Blanka, Guile, Ken, Chun-Li, Zangief,
Dhalsim, Cammy, T. Hawk, Fei Long, Dee Jay). Each order leaves a few of them out, so no single run meets every
regular character.

- **The original eight** (Ryu, E. Honda, Blanka, Guile, Ken, Chun-Li, Zangief, Dhalsim) never meet themselves: their
  first eight are drawn from the other eleven.
- **The four new characters** (Cammy, T. Hawk, Fei Long, Dee Jay) meet themselves in about half of their orders: a
  mirror match somewhere in the first eight.
- **The four bosses**, played by a player, always meet themselves in the boss block: playing Sagat, the 11th fight is
  against Sagat.

The old versions of the characters (picked by code at the select screen) use the same orders as the new ones.
*(Inference: a player choosing Akuma, who is a hidden form of Ryu's slot, gets Ryu's orders.)*

## Moving through the ladder

The next opponent is not picked by counting wins (the game keeps a win count, but only for other purposes). When a
player beats an opponent, that opponent's entry in the ladder is **crossed off**, and the next fight is always the
first entry not yet crossed off. So:

- **Losing and continuing** brings back the same opponent: nothing was crossed off.
- **A human challenger** who joins in mid-run: whoever loses the versus match, the loser's character is crossed off
  the ladder (once per character; M. Bison is never crossed off). A beaten challenger's character that was still
  ahead is skipped, so being challenged by the next opponent on the list and winning moves the run on by one; a
  challenger who wins crosses off the original player's character.
- The fight after the last entry crossed off is M. Bison's (or Akuma's), after which the ladder ends.

### When a new ladder is drawn

The ladder is drawn **once per game**: the first time a character is chosen after a game starts. A "ladder built"
mark then stops it being drawn again until the game's match work is cleared, which happens only when a **new game**
starts (from the attract, or after a game over). So:

- **Continuing with a different character keeps the original ladder.** The game does not switch to the new
  character's orders; the remaining opponents are those left in the ladder drawn for the first character, which may
  now include the new character (a mirror match the new character's own orders might not have had).
- **A human challenger who wins and carries on** against the computer also carries on with the same ladder.
- **A continue (or a challenger joining) changes the Akuma rule** for the rest of the game; see below.

## The final fight: M. Bison or Akuma

When the ladder reaches M. Bison, the game decides whether **Akuma** comes instead.

### A game with no continue and no challenger

Akuma appears if **either**:

- **the rounds played so far took under 1,501 counts of the round clock in total**, or
- **the player's score is 1,200,000 or more**.

Otherwise the final opponent is M. Bison.

The round clock counts down once every **40 ticks** (in two regions' versions the first count of each round comes
after 36), so 1,501 counts are about 60,000 ticks: roughly **16 to 17 minutes** of fighting at the normal speed. The
rounds of every match won count, including rounds lost along the way; only the clock's counts count, not the time
between rounds. At the Turbo speeds the clock runs faster in real time along with everything else, so the limit is
shorter in real time too.

To put the limit in proportion: eleven matches of two rounds each are 22 rounds, so staying under it means averaging
under about 68 clock counts a round, against a clock that starts at 99 each round. Fast wins (or a high score) bring
Akuma out.

### After a continue, or with two players

**The time and score test only applies to a game with no continue and no second player.** As soon as a player
continues, or a second player joins in (or both players started the game together), the game switches it off until
the next new game. From then on, Akuma comes only for a player who has **earned him** and has a **request pending**:

- **Earned:** by meeting him once already, or by **11 versus wins in a row**. Losing to any computer opponent other
  than Akuma takes it away again.
- **Requested:** by losing to the computer's Akuma (so a continue after losing to Akuma brings him back), or, for the
  winner of a versus match, by **holding a button for 2 seconds** (120 ticks) at the end of the versus screen's
  countdown. The request is cleared at every match's end screen, so only the screen just before the final fight
  counts.

Otherwise the final opponent is M. Bison. In practice, after a continue, Akuma only returns for a player who lost to
him.

Akuma fights on M. Bison's stage, as the hidden form of Ryu's slot in his own colours.

## The window's Arcade order option

The window adds an option the arcade game does not have: **Options, Game page, Arcade order**, either **Original** (the
default: everything above) or **Random**.

With **Random**, the moment the game builds the ladder (the first character choice of a game), the window replaces
the first eight fights:

- **Eight of the twelve regular characters** (Ryu, E. Honda, Blanka, Guile, Ken, Chun-Li, Zangief, Dhalsim, Cammy,
  T. Hawk, Fei Long, Dee Jay) are picked, **never the player's own character**, so there is no mirror match among
  them. Playing any of the twelve leaves eleven to choose from; playing one of the bosses leaves all twelve.
- **Their order is shuffled at random**: any eight of them, in any order, are equally likely, instead of one of the
  character's 8 prepared orders.
- **Fights 9 to 12 are unchanged**: Balrog, Vega, Sagat, then M. Bison or Akuma. A boss played by a player still meets
  themselves in that block.
- The draw uses the **window's own random numbers**, not the game's, so the game's random sequence (the windows of
  special move commands, the computer's choices) goes on exactly as it would have.

Everything else behaves as described above: the ladder is still drawn **once per game** (continuing keeps the same
order, even with another character), beaten opponents are still crossed off, a beaten human challenger's character
is still crossed off if it is still ahead, and the rules for Akuma are the same.

The option only matters where the ladder is played, in Arcade Mode against the computer (and when a two-player
game goes back to one player against the computer). Netplay never uses it.

## The prepared orders

The 8 orders for each character, fights 1 to 8. Fights 9 to 12 are always **Balrog, Vega, Sagat, M. Bison**. A
character's own name in bold marks a mirror match.

### Ryu

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | T. Hawk | Chun-Li | Guile | Blanka | Fei Long | Dee Jay | Dhalsim | Ken |
| 2 | Zangief | T. Hawk | Dee Jay | Guile | E. Honda | Blanka | Cammy | Ken |
| 3 | Fei Long | Zangief | T. Hawk | E. Honda | Blanka | Cammy | Ken | Dee Jay |
| 4 | Ken | Chun-Li | Zangief | E. Honda | Fei Long | Cammy | Dhalsim | Dee Jay |
| 5 | Dee Jay | Chun-Li | Blanka | T. Hawk | Dhalsim | Guile | Zangief | Cammy |
| 6 | Cammy | E. Honda | Guile | Zangief | Fei Long | Chun-Li | T. Hawk | Dhalsim |
| 7 | Guile | Fei Long | Blanka | Dee Jay | Ken | T. Hawk | E. Honda | Zangief |
| 8 | Ken | Dee Jay | Dhalsim | Cammy | T. Hawk | Blanka | Guile | Fei Long |

### E. Honda

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Chun-Li | Fei Long | Cammy | Ryu | Dhalsim | Blanka | T. Hawk | Dee Jay |
| 2 | Cammy | Zangief | Dee Jay | T. Hawk | Guile | Ken | Chun-Li | Fei Long |
| 3 | Dhalsim | T. Hawk | Blanka | Ryu | Fei Long | Zangief | Dee Jay | Cammy |
| 4 | Guile | Cammy | Ken | Dee Jay | T. Hawk | Ryu | Blanka | Zangief |
| 5 | Fei Long | T. Hawk | Dee Jay | Cammy | Dhalsim | Blanka | Ryu | Chun-Li |
| 6 | Ken | Cammy | Dhalsim | Guile | Chun-Li | Fei Long | Blanka | T. Hawk |
| 7 | Dee Jay | Fei Long | Chun-Li | Ryu | Cammy | Ken | Dhalsim | Guile |
| 8 | T. Hawk | Ken | Zangief | Dee Jay | Fei Long | Guile | Cammy | Dhalsim |

### Blanka

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Fei Long | Guile | Ryu | Cammy | Dee Jay | T. Hawk | Zangief | Chun-Li |
| 2 | Zangief | E. Honda | Ryu | Dee Jay | Guile | Cammy | T. Hawk | Dhalsim |
| 3 | Cammy | Dhalsim | Ryu | Dee Jay | T. Hawk | Ken | Fei Long | Chun-Li |
| 4 | T. Hawk | Dee Jay | Guile | Chun-Li | Cammy | Ken | Zangief | Fei Long |
| 5 | E. Honda | Dee Jay | Guile | Cammy | Fei Long | Ken | Ryu | T. Hawk |
| 6 | Dee Jay | Fei Long | Chun-Li | Ken | E. Honda | Dhalsim | T. Hawk | Cammy |
| 7 | Guile | Zangief | Chun-Li | Fei Long | T. Hawk | Dhalsim | Ryu | Dee Jay |
| 8 | E. Honda | Zangief | Dee Jay | Ken | Fei Long | Dhalsim | Cammy | Guile |

### Guile

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Zangief | Cammy | Ken | Fei Long | T. Hawk | Dhalsim | Ryu | Chun-Li |
| 2 | Dhalsim | Fei Long | Ken | Cammy | Dee Jay | E. Honda | Ryu | T. Hawk |
| 3 | Dee Jay | Dhalsim | T. Hawk | Chun-Li | Zangief | Cammy | E. Honda | Blanka |
| 4 | T. Hawk | Ryu | Blanka | Dee Jay | Ken | Zangief | Cammy | Fei Long |
| 5 | Fei Long | Chun-Li | Zangief | T. Hawk | Cammy | Ryu | Dee Jay | Blanka |
| 6 | Cammy | Blanka | Fei Long | Dhalsim | E. Honda | Ryu | Dee Jay | Ken |
| 7 | Chun-Li | E. Honda | Ryu | Dee Jay | T. Hawk | Fei Long | Zangief | Cammy |
| 8 | Cammy | Fei Long | E. Honda | Blanka | Dee Jay | T. Hawk | Dhalsim | Ken |

### Ken

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Guile | Zangief | Dee Jay | Cammy | Ryu | Chun-Li | E. Honda | Fei Long |
| 2 | Blanka | E. Honda | T. Hawk | Ryu | Cammy | Dee Jay | Dhalsim | Guile |
| 3 | Fei Long | Chun-Li | Blanka | Dee Jay | T. Hawk | Cammy | Zangief | Ryu |
| 4 | Ryu | Chun-Li | Cammy | Fei Long | Dhalsim | T. Hawk | Dee Jay | Blanka |
| 5 | Cammy | Blanka | Fei Long | T. Hawk | Ryu | Chun-Li | Guile | Zangief |
| 6 | Dhalsim | Dee Jay | Guile | Cammy | E. Honda | Fei Long | Zangief | T. Hawk |
| 7 | Dee Jay | Dhalsim | Guile | Zangief | Chun-Li | E. Honda | Cammy | Fei Long |
| 8 | Ryu | T. Hawk | Fei Long | Dhalsim | Guile | Blanka | E. Honda | Dee Jay |

### Chun-Li

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Ken | Dhalsim | E. Honda | Fei Long | T. Hawk | Dee Jay | Zangief | Ryu |
| 2 | Guile | Fei Long | Blanka | Cammy | T. Hawk | E. Honda | Ryu | Dhalsim |
| 3 | T. Hawk | Dee Jay | Cammy | Ken | E. Honda | Fei Long | Blanka | Guile |
| 4 | Cammy | Ken | Dee Jay | Zangief | Ryu | T. Hawk | Fei Long | Blanka |
| 5 | Fei Long | Ryu | Dee Jay | Cammy | T. Hawk | Ken | Zangief | Guile |
| 6 | Dee Jay | T. Hawk | E. Honda | Dhalsim | Fei Long | Cammy | Ken | Zangief |
| 7 | Ryu | Zangief | Dee Jay | Blanka | Dhalsim | Guile | Cammy | T. Hawk |
| 8 | Dhalsim | T. Hawk | Blanka | E. Honda | Cammy | Fei Long | Dee Jay | Ken |

### Zangief

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Guile | Fei Long | Cammy | Ken | Dhalsim | E. Honda | Chun-Li | T. Hawk |
| 2 | Fei Long | E. Honda | Ken | Cammy | Dhalsim | Dee Jay | Blanka | T. Hawk |
| 3 | Dee Jay | Cammy | E. Honda | T. Hawk | Blanka | Guile | Fei Long | Ryu |
| 4 | T. Hawk | Chun-Li | Dee Jay | Dhalsim | Fei Long | Cammy | Ryu | Ken |
| 5 | Blanka | Cammy | Fei Long | Guile | T. Hawk | Ryu | Dee Jay | E. Honda |
| 6 | Ryu | Dee Jay | Chun-Li | Dhalsim | Fei Long | T. Hawk | Ken | Blanka |
| 7 | Cammy | Guile | Ryu | Dee Jay | Chun-Li | T. Hawk | E. Honda | Fei Long |
| 8 | Chun-Li | Ryu | Dhalsim | Dee Jay | E. Honda | Guile | Ken | Cammy |

### Dhalsim

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Ryu | Guile | Cammy | Fei Long | E. Honda | T. Hawk | Chun-Li | Blanka |
| 2 | Ken | Zangief | Ryu | T. Hawk | Cammy | E. Honda | Dee Jay | Guile |
| 3 | Blanka | Cammy | Dee Jay | Ken | Zangief | Chun-Li | T. Hawk | Fei Long |
| 4 | Fei Long | T. Hawk | Ryu | Cammy | Dee Jay | Guile | Ken | E. Honda |
| 5 | Dee Jay | Fei Long | Guile | Blanka | T. Hawk | Ryu | Ken | Cammy |
| 6 | Cammy | Dee Jay | Chun-Li | Fei Long | Zangief | E. Honda | Blanka | T. Hawk |
| 7 | T. Hawk | Chun-Li | Cammy | Dee Jay | Blanka | Fei Long | Ryu | Zangief |
| 8 | Zangief | Chun-Li | E. Honda | Dee Jay | Fei Long | Cammy | Guile | Ken |

### M. Bison

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | E. Honda | Dhalsim | Ryu | Chun-Li | Blanka | Ken | Fei Long | Guile |
| 2 | Fei Long | Dee Jay | E. Honda | Blanka | Ken | Cammy | Zangief | T. Hawk |
| 3 | Zangief | Cammy | Ken | Dee Jay | T. Hawk | E. Honda | Dhalsim | Chun-Li |
| 4 | T. Hawk | E. Honda | Guile | Zangief | Blanka | Fei Long | Ryu | Cammy |
| 5 | Fei Long | Ken | Dhalsim | T. Hawk | Cammy | Blanka | Dee Jay | Guile |
| 6 | Dee Jay | Fei Long | Ryu | Zangief | T. Hawk | Chun-Li | E. Honda | Cammy |
| 7 | Ken | Zangief | Dee Jay | Dhalsim | Ryu | Chun-Li | Blanka | T. Hawk |
| 8 | Ryu | Fei Long | Cammy | Dhalsim | E. Honda | Guile | Ken | Chun-Li |

### Sagat

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | E. Honda | Fei Long | Cammy | Guile | Chun-Li | T. Hawk | Ken | Zangief |
| 2 | Cammy | Chun-Li | Zangief | Dhalsim | Dee Jay | E. Honda | Fei Long | Ryu |
| 3 | Fei Long | Dhalsim | Dee Jay | Ken | Blanka | Ryu | Guile | E. Honda |
| 4 | Dee Jay | Cammy | Ryu | Fei Long | E. Honda | Zangief | Chun-Li | Dhalsim |
| 5 | Blanka | Dee Jay | E. Honda | Ken | Fei Long | Cammy | Zangief | T. Hawk |
| 6 | T. Hawk | Ken | Dee Jay | Dhalsim | Guile | Blanka | Cammy | E. Honda |
| 7 | Ken | Cammy | Blanka | T. Hawk | Dee Jay | Chun-Li | Guile | Fei Long |
| 8 | Guile | Zangief | Ken | Cammy | T. Hawk | Ryu | Blanka | Dhalsim |

### Balrog

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | T. Hawk | Cammy | Ryu | Dee Jay | Blanka | Chun-Li | Fei Long | Ken |
| 2 | Blanka | Chun-Li | T. Hawk | Fei Long | Ryu | Dee Jay | Zangief | Cammy |
| 3 | T. Hawk | Dhalsim | Dee Jay | E. Honda | Fei Long | Blanka | Ken | Guile |
| 4 | Dee Jay | Zangief | Ken | Chun-Li | Ryu | Guile | Dhalsim | E. Honda |
| 5 | Dee Jay | E. Honda | Dhalsim | Blanka | Fei Long | T. Hawk | Cammy | Zangief |
| 6 | Fei Long | Ken | Guile | Zangief | Dhalsim | Ryu | Chun-Li | Dee Jay |
| 7 | Cammy | Zangief | Fei Long | E. Honda | T. Hawk | Guile | Dhalsim | Ryu |
| 8 | Ken | Guile | Chun-Li | Cammy | Blanka | Fei Long | E. Honda | T. Hawk |

### Vega

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Zangief | T. Hawk | E. Honda | Dee Jay | Ryu | Dhalsim | Blanka | Ken |
| 2 | E. Honda | Guile | Dee Jay | Cammy | T. Hawk | Zangief | Fei Long | Chun-Li |
| 3 | Chun-Li | Cammy | Ryu | Fei Long | Dhalsim | Blanka | Zangief | Guile |
| 4 | T. Hawk | Ken | Dee Jay | Blanka | Guile | Cammy | E. Honda | Fei Long |
| 5 | Chun-Li | E. Honda | Guile | Dee Jay | T. Hawk | Zangief | Ken | Cammy |
| 6 | Fei Long | T. Hawk | Ken | Chun-Li | Dee Jay | Ryu | Dhalsim | Blanka |
| 7 | Cammy | Chun-Li | Guile | E. Honda | Ryu | Ken | Zangief | Dhalsim |
| 8 | Dee Jay | Ryu | Dhalsim | Blanka | Fei Long | Chun-Li | T. Hawk | Cammy |

### Cammy

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Chun-Li | Zangief | Ken | **Cammy** | Ryu | Blanka | Dhalsim | T. Hawk |
| 2 | Guile | T. Hawk | E. Honda | Dhalsim | Fei Long | Ken | **Cammy** | Chun-Li |
| 3 | E. Honda | Dee Jay | Fei Long | Ken | Chun-Li | Ryu | Zangief | Guile |
| 4 | T. Hawk | Fei Long | Dee Jay | Blanka | **Cammy** | Guile | Ryu | Ken |
| 5 | Fei Long | Ryu | Chun-Li | Dee Jay | Zangief | E. Honda | Ken | Dhalsim |
| 6 | Dee Jay | Blanka | Zangief | T. Hawk | Fei Long | Ryu | **Cammy** | E. Honda |
| 7 | Blanka | Fei Long | Dee Jay | Guile | Ken | Chun-Li | T. Hawk | Dhalsim |
| 8 | Guile | T. Hawk | Dhalsim | Ryu | Zangief | **Cammy** | E. Honda | Blanka |

### T. Hawk

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | E. Honda | Fei Long | Cammy | Ryu | Dhalsim | **T. Hawk** | Blanka | Zangief |
| 2 | Fei Long | Dee Jay | E. Honda | Chun-Li | Cammy | Zangief | Ken | Dhalsim |
| 3 | Dhalsim | Ken | Guile | **T. Hawk** | Blanka | Ryu | Fei Long | E. Honda |
| 4 | Dee Jay | Cammy | Chun-Li | Zangief | Ken | Dhalsim | Guile | Blanka |
| 5 | Blanka | Chun-Li | Zangief | Ryu | **T. Hawk** | Dee Jay | E. Honda | Guile |
| 6 | Zangief | Blanka | Ryu | Guile | Cammy | Ken | **T. Hawk** | Fei Long |
| 7 | Guile | Cammy | Zangief | Ken | E. Honda | Chun-Li | Dee Jay | **T. Hawk** |
| 8 | Cammy | Ryu | Chun-Li | Fei Long | Dee Jay | Dhalsim | Blanka | Ken |

### Fei Long

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Ryu | Cammy | Dhalsim | Ken | Chun-Li | Guile | T. Hawk | Blanka |
| 2 | Blanka | Dee Jay | Cammy | Dhalsim | **Fei Long** | Ken | E. Honda | Zangief |
| 3 | T. Hawk | E. Honda | Cammy | Ryu | Guile | Dhalsim | Chun-Li | **Fei Long** |
| 4 | Dee Jay | Zangief | T. Hawk | Cammy | Blanka | Ryu | E. Honda | Dhalsim |
| 5 | Zangief | Ryu | Blanka | E. Honda | **Fei Long** | T. Hawk | Ken | Guile |
| 6 | Guile | Dee Jay | Ken | Cammy | Ryu | Zangief | T. Hawk | Chun-Li |
| 7 | Cammy | Ken | Ryu | Dee Jay | Chun-Li | E. Honda | Zangief | **Fei Long** |
| 8 | Chun-Li | Dhalsim | E. Honda | Blanka | **Fei Long** | Guile | Ryu | T. Hawk |

### Dee Jay

| Order | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Blanka | Cammy | T. Hawk | E. Honda | Zangief | Fei Long | Dhalsim | Ryu |
| 2 | Guile | Ken | **Dee Jay** | T. Hawk | Dhalsim | E. Honda | Cammy | Chun-Li |
| 3 | Cammy | Zangief | Ken | Blanka | Guile | Fei Long | Ryu | **Dee Jay** |
| 4 | Fei Long | T. Hawk | E. Honda | Ryu | Cammy | Chun-Li | Ken | Guile |
| 5 | Zangief | **Dee Jay** | E. Honda | Ryu | Fei Long | Chun-Li | T. Hawk | Guile |
| 6 | Chun-Li | Guile | Cammy | E. Honda | Dhalsim | Ken | Zangief | **Dee Jay** |
| 7 | Fei Long | Ryu | **Dee Jay** | Dhalsim | Chun-Li | T. Hawk | Blanka | Guile |
| 8 | T. Hawk | Dhalsim | Zangief | Blanka | Cammy | E. Honda | Fei Long | Ken |
