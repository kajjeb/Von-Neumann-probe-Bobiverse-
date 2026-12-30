# The simulator (step a)

`lib/BobSim` plays one probe living among the 56 real stars of `data/stars.json`. It has no Arduino code, so it
runs in PC tests now and on a SuperMini at step b. It uses whole numbers only, so PC and board give the same results.

## How a run works
- Time moves in TICKs. When the probe is free, its policy sees the 9 inputs and picks one of 3 actions.
- **Explore:** mine up to 10 ore from the star (ore stands for all building material).
- **Travel:** code picks the target from the probe's inputs (see "Where a probe goes"). 1 TICK per light year.
  Probes need no fuel (kajjeb, 2026-12-28).
- **Replicate:** costs 60 ore and takes 6 TICKs. The copy is only counted; populations come at step d.
- Choosing to replicate without enough ore becomes an explore.
- **Hazards:** each star but Sol has a 0 to 5 percent chance per TICK of a hit (10 to 30 off a hull of 100). At 0 the
  probe is lost. Flying is safe.
- **Ore:** a star holds 0 to 100, half from its real-life potential and half luck.
- **Seeds:** a seed fixes each star's ore, hazard, anomaly and encounter, the probe's five personality values and the
  luck at each star and TICK. Every policy tried on the same seed meets the same world and the same dice.

All these numbers are first guesses, in `Rules` at the top of `lib/BobSim/src/BobSim.h`. There is no score yet:
a run returns TICKs alive, stars visited, copies, ore and distance, and step b turns those into fitness.

The steering and thrust of `2D Ship on M5Stack.ino` are not carried over: the network does not steer, and a flat
map would change the distances between stars. Flights follow the straight line between two stars in 3D.

## Where a probe goes
The brain only says "travel". Code then gives every star a score and the probe flies to the best one (kajjeb chose
this over a second network, 2026-12-29). Only stars not visited yet count, unless the probe is frightened or low, or
BobNet reports something at an old one.

| What | Effect |
|---|---|
| every light year of flight | against the star |
| a star not visited yet | for it, more with curiosity |
| on the **survey list** | a head start, so the closest promising star usually wins |
| expected ore | for it, more with ambition and with an empty hold |
| ego / brotherhood | far from Sol / close to Sol |
| fear | towards stars known to be safe, away from encounters |
| mood | high: farther; low: back to familiar places |
| an anomaly or encounter BobNet reports | draws the curious; an encounter repels the fearful |

A star's **potential** (0 to 100) is in `data/stars.json`, which also says how it is scored: sun-like and orange
stars, belts of dust and rubble, planets and metals count for it. A potential of 65 or more puts it on the survey
list: today Epsilon Eridani, 61 Virginis, Tau Ceti and 82 Eridani. Alpha Centauri scores 60: it loses points as a close double
star. The weights are first guesses, at the top of `lib/BobSim/src/BobSim.h`.

## Inputs
| # | Input | In the simulator |
|---|---|---|
| 1, 2, 4, 5 | ambition, ego, curiosity, brotherhood | 0 to 127, fixed at birth (drawn from the seed) |
| 3 | fear | 0 to 127, starts at 0: hits and encounters raise it, then it fades |
| 6-7 | space anomaly, extra-terrestrial encounter | 127 when the current star has one, else 0 |
| 8 | ore in the hold | 0 empty to 127 full |
| 9 | mood | -127 to 127, starts at 0: new stars, ore and copies raise it, hits lower it, then it fades |

**Mood and fear (first guesses, kajjeb to tune):** both lose 1/16 of their value each TICK. Mood (-100 to 100):
new star +20, copy finished +40, ore mined +2, hit -30. Fear (0 to 127): hit +40, arriving at an encounter +20,
times a fixed fear tolerance of the probe (about 0.5 to 1.5), which is not an input.

## Try it
```
pio test -e native            # tests
pio run -e sim_demo -t exec   # four fixed policies over 1000 seeds
```
Results on 2026-12-28 (averages per run of 240 TICKs):

| Policy | Alive | Stars | Copies | Ore mined | ly flown |
|---|---|---|---|---|---|
| always explore | 100% | 1.0 | 0.0 | 49.8 | 0.0 |
| always travel | 100% | 22.0 | 0.0 | 0.0 | 218.0 |
| take turns | 99% | 19.0 | 4.0 | 295.2 | 172.5 |
| steady (mostly explore) | 85% | 12.6 | 7.4 | 506.0 | 97.2 |
