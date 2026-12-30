# The probe brain (step b)

`lib/BobBrain` joins the NeuroEvo engine to the simulator: an `Mlp<9, 6, 3>` network (81 weights) sees the 9 inputs
and its highest output picks explore, travel or replicate. It is evolved on the PC here. `src/probe` evolves it on a
SuperMini too (step b), measures speed and memory, and keeps the champion in flash.

## Score
Each brain lives 64 seeded scenarios and earns points. By default **each probe is scored by its own personality**:

| What | Points |
|---|---|
| a copy finished | 2 to 20, more with ambition |
| a new star visited | 1 to 6, more with curiosity |
| every 10 TICKs alive | 1 |

Since the brain sees ambition and curiosity, it can learn to act on them. With one score for all probes it has
no reason to, and in tests ambitious and unambitious probes then behaved the same. Ego and brotherhood earn
nothing yet, as nothing in the simulator involves other probes.

## Training
Elitist evolution (8 parents, 32 copies). After 100 generations without progress the copies are changed with bigger
steps until something improves. Without that, runs often settled early on a brain that hardly ever copied itself.
The program tries three random starts of 1500 generations and keeps the best.

```
pio run -e train -t exec
```
The program also takes `generations tries score`, where score is `personality`, `balanced` (copy 10, star 3),
`copies` (20, 1) or `explore` (3, 5).

## Result (2026-12-28, 1000 scenarios not used in training)

| Policy | Alive | Stars | Copies | Points | Copies, low / high ambition | Chose explore / travel / replicate |
|---|---|---|---|---|---|---|
| evolved brain | 94% | 15.3 | 3.6 | 110.7 | 2.8 / 4.5 | 1% / 16% / 81% |
| hand rule | 69% | 6.9 | 3.9 | 80.7 | 3.9 / 4.0 | 93% / 3% / 2% |
| always travel | 100% | 22.0 | 0.0 | 86.1 | 0.0 / 0.0 | 0% / 100% / 0% |

The hand rule is: copy when there is ore enough, move on when the mood is flat, else explore.

**What the winner really does:** it almost always chooses "replicate". A copy it cannot pay for becomes an explore,
so this means "copy as soon as you can, otherwise explore". Making that choice waste the TICK was tried: the brain
then copied far less (1.1 copies, 92 points) and ambition made almost no difference, so the rule stays.

It does not simply stay at Sol, the one star without hazards: it visits 15 stars on average.

## With the destination scored from the inputs (2026-12-29)
Travel now picks its target from the inputs, and ore follows real star data ([simulator.md](simulator.md)). The world
changed, so these numbers do not compare with the table above. Retrained the same way, 1000 unseen scenarios:

| Policy | Alive | Stars | Copies | Points | Copies, low / high ambition | Chose explore / travel / replicate |
|---|---|---|---|---|---|---|
| evolved brain | 93% | 15.3 | 3.3 | 107.1 | 2.3 / 4.3 | 25% / 20% / 53% |
| hand rule | 74% | 6.5 | 3.9 | 79.0 | 3.8 / 3.9 | 93% / 3% / 2% |
| always travel | 100% | 20.9 | 0.0 | 82.7 | 0.0 / 0.0 | 0% / 100% / 0% |

With 56 stars instead of 26 (same day), retrained the same way:

| Policy | Alive | Stars | Copies | Points | Copies, low / high ambition | Chose explore / travel / replicate |
|---|---|---|---|---|---|---|
| evolved brain | 95% | 16.5 | 2.7 | 106.1 | 2.1 / 3.4 | 11% / 18% / 69% |
| hand rule | 71% | 6.9 | 3.9 | 79.9 | 3.9 / 3.9 | 93% / 4% / 2% |
| always travel | 100% | 24.2 | 0.0 | 92.6 | 0.0 / 0.0 | 0% / 100% / 0% |

## On the SuperMini (board 6374, firmware 2.2.0, 2026-12-28)
Speed and memory, first readings from the first two generations:

| What | Value |
|---|---|
| one generation (32 copies, 64 scenarios each, one core) | about 4.6 s |
| measuring the champion on 200 unseen scenarios | 630 ms |
| heap free / lowest / largest block | 351420 / 346176 / 294900 bytes |
| stack free (least seen, main loop) | 5272 bytes |

At that speed, 1500 generations (one try on the PC) take a bit under 2 hours.

How it learned (firmware 2.2.1 for the last two rows, champion measured on 200 unseen scenarios):

| About | Alive | Stars | Copies | Points |
|---|---|---|---|---|
| first minutes | 100% | 21.8 | 0.0 | 84.1 |
| a little later | 99% | 21.5 | 0.1 | 84.4 |
| 22:24, shortly before generation 340 | 93% | 15.9 | 2.9 | 102.2 |

At generation 340 it scored 113.6 on its own 64 training scenarios (4645 ms per generation). On unseen scenarios it
is already close to the PC's trained brain (110.7 points, 3.6 copies, measured on 1000 scenarios), so it goes from
always travelling to copying itself within about half an hour.
