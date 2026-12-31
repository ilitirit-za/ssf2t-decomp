# A plan for the next implementation

Written 11 December 2026, after the runs recorded in `AI-RESEARCH.md`. The aim is a Ryu that plays the mirror
match tactically rather than one that wins a little more often for reasons nobody can name.

The discipline of this plan: **every phase must be able to fail**. Each one names what changes, the number that
says whether it worked, and the threshold it must clear. A phase that does not clear its gate is reverted and
diagnosed, not kept because the win rate drifted upward.

Nothing here is to be judged by watching it play. Watching tells you what to measure next; it never settles
whether a change helped.

## 1. The measurement harness comes first

No phase begins until these exist, because every later claim rests on them. Each statistic turns one of the
tactical concepts into a number that an evaluation run can produce.

| statistic | definition | why it is the right number |
|---|---|---|
| shadow win | rounds won of 400 against `default`'s Ryu mirror model, 25 processes | the standing benchmark, unchanged |
| wasted special | specials begun at a gap over 120 pixels, as a share of all specials | the dragon punch from across the screen |
| anti-air | opponent jumps where they are hit before landing, over all opponent jumps | offense against the air, and the payoff of baiting a jump |
| whiff punish | opponent attacks that touch nothing and are followed by our hit within 30 frames, over all such attacks | the whole of defensive footsies |
| throw landed | throws that connect, over throws attempted | currently near zero and attempted at 142 pixels |
| block pressure | consecutive guarded hits per pressure sequence | blockstrings |
| corner control | mean of (their corner distance minus ours) over the round, in pixels | space as a resource |
| clock discipline | win rate in rounds entered with a life lead and under 20 seconds left | the timer as a resource |
| projection bits | log-likelihood of the opponent's real action under our projection of them, less the marginal | whether prediction predicts |

Error bars matter more than the numbers. Four hundred rounds carries about five points of error at the middle
of the range, so a gate set at "better" is meaningless. Head-to-head gates in this plan use 600 rounds, about
four points, and are stated as a threshold a change must clear rather than a direction it must move.

**Checkpoint 1.** All nine statistics computed for the current best policy, `runs/mirror-2/snapshot-13600.pt`,
and for a random policy. Verifiable: the table reproduces within its stated error on a second run with a
different seed. That table is the baseline every later phase is read against.

### The evaluator runs beside the training, not inside it

Measurement is currently interleaved: every 300 updates the training loop stops, plays three evaluations of 80
rounds on the very same processes, and resumes. That is why the progress traces are too noisy to act on, and why
the last run handed back its collapsed final policy instead of its best. Replace it with a separate evaluator
process holding four or six reserved game processes, watching the snapshot folder, computing the nine statistics
at 400 rounds for each new snapshot, and writing the result beside it. Training keeps the other 34 and never
pauses. The GPU is idle most of the time, so the arithmetic is nearly free.

- **Checkpoint 2.** A run ends by naming its best snapshot by measurement, not its last, and the naming is
  reproducible from the files it left behind.
- **Checkpoint 3.** Training throughput with the evaluator running stays within 15% of the throughput without
  it. If measurement costs more than that, reserve fewer processes and evaluate less often, but never go back to
  pausing.

**Built**, as `~/src/shadow-ml/evaluator.py`. It watches a run's folder, takes each snapshot as it appears,
plays it against a fixed opponent, writes what it found to `scores.json` beside the snapshots and keeps the
best as `best.pt`. Judging one snapshot over 120 rounds on eight processes takes 16 seconds, and over 400 rounds
about 55, against a snapshot every few hundred updates, so it keeps up comfortably on the processes it holds.
Run it beside a training run with `--run NAME`, or over a finished one with `--once`.

## 2. The standing regression suite

Run before any training run, and after any change to the environment. These are already built or nearly so.

- **Determinism.** The same actions from the same state twice give the same lives and positions. Must be exact.
- **Motions.** Every action in `ACTIONS` comes out from a clean state. Must be 100%, not 90%.
- **Guard table.** Each stance against a fixed battery of attacks, as `--guard` does now for fireballs. Down and
  away must stay near a pure block; any stance that silently stops blocking is caught here. Tolerance: 10 life
  of the recorded figure.
- **Action identity.** The names and order of `ACTIONS` hashed and compared against the hash a kept policy was
  trained with. A policy must refuse to load against a different hash. This exists because inserting an action
  mid-list once cost a policy seventy points of win rate before anyone noticed.

## 3. The phases

Each phase carries over the previous one's gates: a change that fixes its own statistic while breaking another
has not passed.

### Phase A. Fill the observation

Add, for both sides: the move phase (free, startup, active, recovery, hitstun, guardstun, air, held, which
`training_aids.cpp` and `shadow.cpp` both already compute and neither exposes), distance from each back to its
corner, dizzy, the clock, and rounds won. Append them; never reorder.

The new input columns are initialised to zero, so the policy begins behaviourally identical to the one it
carried over from. That is the first thing to verify, and it makes this change non-destructive by construction.

- **Gate A1.** At initialisation, the extended policy scores 48 to 52% head to head against its parent over 600
  rounds. Anything else means the extension corrupted it.
- **Gate A2.** After four hours of training, 55% or better head to head against its parent, and whiff punish up
  by half its baseline value in relative terms.
- **Falsifiable claim.** Whiff punishing is hard today because recovery is not visible. If A2 fails while the
  policy still wins, that claim was wrong and the next phase should be reconsidered.

### Phase B. A bank of start states

Every episode currently begins at round one from neutral with no meter. Build a labelled bank of saved states
and sample from it: opponent mid-jump, backs to the corner both ways, a poke just starting at maximum range, low
life with meter, a knockdown, a fireball already in flight. The environment snapshots a round in 3.3 MB and
reloads instantly, so this costs disk and nothing else.

- **Gate B1.** Every state in the bank is reproducible: loading it twice and playing fixed actions gives
  identical frames. A bank that drifts is worse than no bank.
- **Gate B2.** Anti-air up by half in relative terms, measured on jump-in starts, with shadow win not down by
  more than its error bar.
- **Gate B3.** The policy's variance across start states narrows. A policy good only from neutral is a policy
  that has learned an opening, not a game.

### Phase C. Opponents that demand a tactic

A tactic is produced by an opponent that punishes its absence. Add scripted specialists, each a handful of
lines: a jumper, a turtle, a fireball spammer, a tick thrower, and a whiff punisher that does nothing but hit
recovery. Add league exploiters, trained only to beat the current main line and never played as it.

- **Gate C1.** Wasted special at or under 10%, from about a third today. The whiff punisher is the opponent that
  can do this and self-play is the reason nothing else has.
- **Gate C2.** No specialist beats the main policy by more than 60 to 40. A single losing matchup is a hole, and
  the point of the league is to have none.
- **Gate C3.** Shadow win at or above the phase B figure. Specialists must not cost general strength.

### Phase D. Stance and button as separate choices

Factor the action: seven stances, forward, neutral, back, down, down-back, and the three jumps, by eight attack
choices, none and the six normals and the specials. Two heads, fifteen outputs, 56 combinations. This is the
stance model made literal, and it is the only way the defensive poke thrown while retreating becomes
expressible at all. Today a standing poke can only be thrown from neutral.

- **Gate D1.** 55% or better head to head against the phase C policy over 600 rounds.
- **Gate D2.** Pokes thrown while holding back rise above 5% of all pokes, from zero, since zero is currently
  forced by the action space rather than chosen.
- **Risk.** This breaks every kept policy. It is sequenced after the cheap gains for that reason, and the parent
  policy is kept for comparison rather than carried over.

### Phase E. Prediction by projecting yourself onto them

Run a lagged frozen copy of the policy on the opponent's egocentric view and feed its distribution over their
actions into our own decision. In a mirror match the policy is already a model of the opponent, so no memory is
needed for a one-step prediction. In self-play it costs nothing, because both sides are evaluated every step
already; against another opponent it costs one extra forward pass.

Two details decide whether it works. The projection must use a lagged copy, refreshed every few hundred updates
like a target network, or the policy's input depends on its own output and training chases a moving fixed
point. And the projection must be shown to predict rather than assumed to.

- **Gate E1.** Projection bits above 0.3 against the marginal, measured against both a self-play opponent and
  the Shadow. Against the Shadow it will be lower, and that is the honest reading: a projection says what the
  position demands, not what that particular opponent does.
- **Gate E2.** 55% or better head to head against the phase D policy.
- **Gate E3.** Whiff punish and anti-air both up. If prediction helps anywhere it is in reacting to a move
  before it is recognisable.
- **Where misdirection comes from.** Once the policy can predict a response, baiting is available to it without
  anything further being added: an action whose projected answer is exploitable is a bait, and the value
  function can learn to prefer those. Measure it as the share of our whiff punishes that follow one of our own
  whiffs within 40 frames.

### Phase F. Search as a teacher, not as a player

The environment has exact save and reload at 3.3 MB and 0.3 milliseconds. That makes shallow search possible,
which almost no fighting-game learner can do. A one-ply search over 30 actions costs about 40 milliseconds a
decision, far too slow to play with and perfectly affordable offline. Use it to generate better targets and
distil them into the fast policy, as expert iteration does.

- **Gate F1.** The searched policy beats the unsearched one by 60 to 40 or better, which establishes there is
  anything to distil.
- **Gate F2.** The distilled fast policy clears 55% head to head against its undistilled parent. If search is
  strong but will not distil, say so and stop; a teacher that cannot teach is a dead end worth recording.

### Phase G. Dials

One policy conditioned on a style vector, sampled per episode during training, covering aggression, jump rate,
reversal tendency and patience. The reward is untouched; the vector only enters the observation, and the
opponent's vector is hidden. This yields shareable profiles in the spirit of the Shadow's, and free league
diversity along the way.

- **Gate G1.** Each dial moves its statistic monotonically. The aggression dial must change forward-walk share
  in order across at least five settings, or it is not a dial, it is noise.
- **Gate G2.** No dial setting loses more than 60 to 40 to the undialled policy. A dial that must be set to one
  value to be any good is a bug.

## 4. Shaping, if it is used at all

Only potential-based shaping, of the form gamma times the potential of the next state less the potential of this
one. Ng, Harada and Russell showed that form leaves the optimal policy unchanged, which makes it the one safe
place to express the resource model: life lead, meter, corner position, stage control. Any other shaping, a
bonus for landing a poke being the obvious temptation, will be optimised instead of the game.

Three things not to do, each learned the expensive way or visible from here:

- Do not penalise whiffed attacks to cure the dragon punch. Footsies consist of pokes that whiff on purpose.
- Do not put the benchmark Shadow in the training league. If it ever happens, it must be stated at the top of
  the run's notes, and a held-out profile used for measurement.
- Do not anneal the exploration bonus to nothing. The previous run collapsed into both sides blocking and lost
  31 points of win rate doing it.

## 5. Order and cost

| phase | what it needs | what it should buy |
|---|---|---|
| harness | a day | every later claim becomes checkable |
| A, observation | a day, four hours of training | whiff punishing, clock and corner play become possible at all |
| B, start states | a day, four hours | coverage beyond the opening, anti-air |
| C, opponents | two days, eight hours | the wasted dragon punch, no losing matchup |
| D, stance and button | two days, eight hours | the defensive poke, blockstrings, walk-up throws |
| E, projection | two days, eight hours | prediction, and misdirection as a consequence |
| F, search | three days, long offline runs | a ceiling nobody has measured yet |
| G, dials | two days, eight hours | shareable styles per character and matchup |

A through C are independent of each other in implementation and can be built in any order; their gates are
sequential because each is measured against the last. D onward depends on what comes before it.
