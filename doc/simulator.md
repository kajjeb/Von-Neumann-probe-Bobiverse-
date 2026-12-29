# The simulator (step a)

`lib/BobSim` plays one probe living among the 26 real stars of `data/stars.json`. It has no Arduino code, so it
runs in PC tests now and on a SuperMini at step b. It uses whole numbers only, so PC and board give the same results.

## How a run works
- Time moves in TICKs. When the probe is free, its policy sees the 9 inputs and picks one of 3 actions.
- **Explore:** mine up to 10 ore from the star, gain 15 fuel.
- **Travel:** code picks the target: the first hop on the shortest way to the nearest star not visited yet.
  1 TICK per light year, 4 fuel per light year, so a full tank (100) flies 25 ly. Every star can be reached that way.
- **Replicate:** costs 60 ore and takes 6 TICKs. The copy is only counted; populations come at step d.
- A choice that is not possible (no fuel or ore) becomes an explore, so it also refuels.
- **Hazards:** each star but Sol has a 0 to 5 percent chance per TICK of a hit (10 to 30 off a hull of 100). At 0 the
  probe is lost. Flying is safe.
- **Seeds:** a seed fixes each star's ore, hazard, anomaly and encounter, the probe's five personality values and the
  luck at each star and TICK. Every policy tried on the same seed meets the same world and the same dice.

All these numbers are first guesses, in `Rules` at the top of `lib/BobSim/src/BobSim.h`. There is no score yet:
a run returns TICKs alive, stars visited, copies, ore and distance, and step b turns those into fitness.

The steering and thrust of `2D Ship on M5Stack.ino` are not carried over: the network does not steer, and a flat
map would change the distances between stars. Flights follow the straight line between two stars in 3D.

## Inputs
| # | Input | In the simulator |
|---|---|---|
| 1-5 | ambition, ego, fear, curiosity, brotherhood | 0 to 127, drawn from the seed, constant for the run (placeholder) |
| 6-7 | space anomaly, extra-terrestrial encounter | 127 when the current star has one, else 0 |
| 8-9 | not chosen yet | always 0 |

**Worth knowing before choosing inputs 8 and 9:** none of the seven named inputs tells a probe how much fuel or ore
it has, or whether it has seen this star. With two spare inputs at 0, a network cannot tell that it has enough ore
to replicate.

## Try it
```
pio test -e native            # tests
pio run -e sim_demo -t exec   # four fixed policies over 1000 seeds
```
Results on 2026-12-28 (averages per run of 240 TICKs):

| Policy | Alive | Stars | Copies | Ore mined | ly flown |
|---|---|---|---|---|---|
| always explore | 100% | 1.0 | 0.0 | 49.8 | 0.0 |
| always travel | 99% | 19.0 | 0.0 | 100.0 | 172.8 |
| take turns | 97% | 17.9 | 5.2 | 359.8 | 153.2 |
| steady (mostly explore) | 85% | 12.6 | 7.4 | 506.0 | 97.2 |
