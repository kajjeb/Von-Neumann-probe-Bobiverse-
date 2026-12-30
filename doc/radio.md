# BobNet radio (step c)

BobNet (the N16R8 gateway, `src/gateway`) and the probes (`src/probe`) talk over ESP-NOW, Espressif's direct
board-to-board radio. The logic is in `lib/BobLink` and is tested on the PC (`test/test_link`).

## Two messages
| Message | From, to | Carries |
|---|---|---|
| Tick | BobNet to all (broadcast), or to one probe as its answer | TICK number, world seed, seconds per TICK, the current event and its star; in an answer, the probe's ID |
| Report | probe to BobNet | name, TICK lived, position, last choice, hull, ore, mood, fear, copies, birth traits, generation, firmware |

Networks (weights) are never sent. BobNet's firmware and Project 1's ignore each other's packets.

## A TICK
1. BobNet moves the clock on (once an hour) and broadcasts the Tick 3 times, 1 s apart.
2. Each probe lives that TICK once, however many copies it heard: its champion brain picks explore, travel or
   replicate.
3. It waits for its own slot (450 ms + 60 ms per place in BobNet's list, plus a little random), then reports.
4. BobNet answers each Report. Without an answer the probe sends again, up to 5 times.

## IDs
BobNet gives each new board an ID the first time it hears it: the star's short code and a number (`SOL-1`). It
saves the list with the world, so a restart keeps the IDs, and `:newworld` starts the numbers again. The ID goes
back to the probe in every answer. Protocol version 2: BobNet and probes must both be on it.

## Finding BobNet, and losing it
- A probe tries WiFi channels 1 to 13 in turn, rests 10 s, and tries again. BobNet is on channel 1.
- With no Tick for two intervals plus 30 s, or no answer to a report, it searches again.
- While out of range it keeps training but does not fly. When it hears BobNet again it lives the missed TICKs
  (at most 240). Events from those TICKs are lost.
- BobNet's world (seed, TICK number, interval, event) and each probe's flight are saved in flash.

## The world, for now
- The world seed builds the same stars, ore and hazards on every board (`lib/BobSim`).
- Events: each quiet TICK has a 20 % chance of starting an anomaly or an alien encounter at a star, for 6 TICKs.
  A probe senses it when it is at that star.
- **Each probe tracks its own star ore.** BobNet will have to hold it when several probes share stars (step d).
- **Repair bots** (from Bob1's starting kit) mend 1 hull a TICK in the live flight, so it does not end just
  because hits add up. Training is unchanged.
- **Copies are only counted.** Real copies are step d.

## On the boards (2026-12-28)
BobNet (ADAC, firmware 2.3.1) and Bob1 (SuperMini 6374, 2.3.0), one TICK every 30 s:
- Bob1 found BobNet on channel 1 and reported after every TICK; no send was refused.
- He flew from Sol to Alpha Centauri in 5 TICKs, then on to Barnard's Star.
- An alien encounter at Barnard's Star raised his fear to 14 when he arrived.
- Not tested yet: losing BobNet and catching up, and more than one probe.
