# Design ideas for the probe fleet

A list of ideas to pick from when a step starts, collected on 2026-12-28. **Nothing here is decided or built**, and
the numbers are first guesses. Written to fit the plan as it is now ([plan.md](plan.md), [simulator.md](simulator.md)):
nine inputs, no fuel, fear and mood as the only changing personality inputs.

General ideas only, in our own words. The rules in plan.md stay: no characters, places, descriptions or lines from any book.

## Try these first
| Idea | Step | Why |
|---|---|---|
| Look at how a winner plays, not only at its score | b | A network does exactly what the score asks, and that can be silly |
| Family tree and drift distance | d | Shows evolution at a glance; needs only a parent ID and a generation number |
| "Gone quiet" and "back in contact" | c | A real radio dropout becomes part of the story |
| Ore caches left for the next visitor | d | The first way probes can help each other |
| Loneliness in the mood | j | Gives a reason to meet, and a few lines of code |

## Step b: training
- **Watch the winner.** Sol is the only star without hazards, so a score that rewards staying alive teaches a probe
  to stay at home. A score for copies alone may teach it never to explore far. After each training run, list what the champion did
  (share of explore, travel and replicate; stars; copies) next to the four fixed policies.
- **Keep the world hard enough.** If life is too easy, nothing selects for good choices. If nearly every candidate
  survives, raise the hazards or lower the ore.
- **Test on unseen seeds**, so a champion that only learned its training worlds shows up.
- **Tools or copies?** Later, a probe could spend ore on a better drill (more ore per TICK) or on a copy. Building
  tools first pays off late, copying first pays off early: a real choice for the network to learn.
- **Unpredictable on purpose.** Now and then pick the second-best action. It costs a little and stops a whole line
  from making the same mistake together.

## Step c: BobNet and the radio
- **Gone quiet.** A node that misses several TICKs gets a "gone quiet" mark on the map, then a headline. When it
  returns, BobNet writes one "back in contact" entry with what it missed. The data is already there: each
  node reports the last TICK it saw.
- **Late news.** News from a far star appears on the site some TICKs later, one per light year for example. Only the
  story is delayed, not the radio.
- **Relay stations.** A probe can spend ore to leave a relay at a star. News from stars near a relay arrives
  at once. The network grows outward as a visible web on the StarMap.
- **Welcome routine.** A new node gets a fixed greeting: number, name of its line, last TICK, headline of the day.
- **One key per node.** A single shared radio key is one weak spot for the whole fleet. ESP-NOW can encrypt
  per peer but not broadcasts, so check how that fits with the broadcast TICK.
- **Check a saved probe before waking it:** format version, size, checksum, node and probe ID. If one is
  wrong, do not load it.

## Step d: population, copies and drift
- **Family tree.** Each probe keeps its parent's ID and its generation. The site can draw the tree and
  colour it by drift distance.
- **How fast lines drift.** With small random steps, distance grows quickly at first and then more slowly. If late
  generations should feel like strangers, let the step size grow a little with the generation.
- **Watch the variety.** Log how different the probes on a node are. If they all become alike, the next bad event
  can end the line; raise the mutation or bring in a copy of an older champion.
- **Ore caches.** A probe leaving a star can leave ore behind for whoever comes next. Brotherhood is
  the natural trait to decide how much.
- **When a node is full.** Something must give. Options: no more copies; the oldest probe retires to the Elders;
  or a probe with a long low mood retires by itself. Retired probes keep their Biography page.
- **Moved or copied.** A probe that moves to another node keeps its ID, name and traits and does not drift; a
  copy drifts. This needs its network (81 bytes) sent by radio, while the plan says networks stay on their node, so
  it is kajjeb's decision.
- **Restored from flash** is a life step in the Biography, with a small dip in mood.
- **Seeds along the way.** A travelling probe can drop a cheap sleeping station at a star it passes. If something happens
  there later, a copy can start in it at once.

## Step e: the screen
- **Three states per probe:** in contact, travelling, gone quiet.
- **Threat front.** If a danger spreads from star to star, shade the stars it has reached and those it reaches next.

## Step f: the site
- **Records board:** farthest from Sol, most stars, longest line, oldest probe, biggest drift.
- **Memorial page** for lost probes: name, line, stars visited, last report.
- **Marks on the hull:** small badges on an avatar for firsts (first at a star, first copy, first contact).
- **Meeting report:** every so often BobNet calls a fleet meeting and prints who came, who did not and
  one line from each faction.

## Step g: more fleets
- **Links between fleets.** Two far-apart stars can be joined by a shortcut, but only after a probe has flown the whole way
  once with one end of it. Later trips take one TICK. Good for joining two sets of boards.
- **First come, first served.** A fleet can claim a star. Two claims on one star make an event.

## Step h: helpers
- **Goal and limits, no steps.** The probe tells a helper what and how much; the helper reports when done or stuck.
- **Speak up only when needed.** A helper reports when a value crosses a limit, not every TICK. This also saves radio messages.
- **Too literal.** Now and then a helper meets its order in an unhelpful way, and says so in the journal. Text only.
- **It noticed, but nobody asked.** A helper mentions an odd thing one TICK late. Fits DORIS and GOBY.
- **A quiet reserve.** MOLLY keeps a little ore aside and only admits it when the hold is empty.

## Step i: planets
- **Arrive carefully.** Scouting from far out is slow and safe; going straight in is quick and risky.
- **Old wrecks.** Salvage can give a lot of ore, or a hit.
- **Records in the ground.** Several scans of one planet can reveal a cycle, for example a collapse every
  few hundred TICKs, and warn the fleet before the next one.

## Step j: mood
- **Loneliness.** Mood sinks slowly when a probe has met nobody for a long time. Meeting another probe at a star lifts it.
- **Loss.** Losing a parent or a copy lowers the mood of its close family. Brotherhood sets how much.
- **Boredom.** The tenth quiet star lifts the mood less than the first.
- **Travel time passes quickly.** Mood does not sink from loneliness while flying: the probe slows its own clock.
- **Travelling pairs.** Two probes with opposite traits that fly together cheer each other up, and give the journal a dialogue.

## Factions
- **Shared interest.** Probes may also leave a faction when nothing interesting has happened in it for a while.
- **Helpers and leavers.** The oldest question for the fleet: help others, or leave them alone? Helping lifts the mood now but can
  make a species depend on the probes, with a cost some TICKs later.
- **A split with a price.** A faction that breaks away stops passing on news, so stars behind it go quiet on the map.
- **Mending it.** Trade, teaching or a shared joke ends a quarrel sooner than winning it.

## More event types
Same form as the Events table in plan.md, but only with fear and mood, the inputs that change.

| Event | Reach | What it pushes |
| --- | --- | --- |
| A star with all its ore already gone | one system | fear up; a hint that somebody was there first |
| A danger that moves star by star | spreading | fear up in the next stars, a TICK count until it arrives |
| Sudden silence from a region | one region | fear up a little; some probes go and look |
| False alarm | one system | fear up, then mood up |
| An empty world where the machines still work | one system | mood up for the curious; a mystery told in parts |
| A sleeping foreign probe | one system | a choice: wake it, leave it or salvage it |
| A species that must move before a disaster | one system | mood up if the probes help in time, down if not |
| A probe that behaves oddly | one line | fear up in its line; the others check it before trusting its reports |
| An old message from a lost probe | whole fleet | mood up, and a place to go to |

**First contact in four parts**, one per visit or TICK: pictures, numbers, logic, a question. Each part can fail, and
curiosity helps.

## Open questions
- The Events table in plan.md also pushes ambition, ego, curiosity and brotherhood, which have been fixed at birth
  since 2026-12-28. Should events move only fear and mood, or also nudge the others for a few TICKs?
- What happens when a node is full?
- May a probe move to another node, with its network sent by radio?
