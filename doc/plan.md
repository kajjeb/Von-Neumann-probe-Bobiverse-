# Project 2 plan: Bobiverse probes and BobNet

Everything known about Project 2 so far, gathered from the NeuroEvo project on 2026-12-08.
The engine (genome, network, evolution loop, flash saves) lives in
[kajjeb/NeuroEvo](https://github.com/kajjeb/NeuroEvo) and is shared with Project 1 (Tic-Tac-Toe).
This repo holds what is special to Project 2: the probes, the BobNet gateway, the simulator and the site.

Inspired by the ideas in the Bobiverse books (self-replicating probes with personalities).
Our own designs, text and art: no ships, characters, descriptions or cover art from the books or any other
franchise. Probe names are the one exception (see "Names" below).

## The idea
- Five ESP32-S3 SuperMinis are nodes, each holding a growing population of probes. One ESP32-S3 N16R8 is
  the fleet gateway, **BobNet**.
- Each probe runs a **9-6-3 network** (9 inputs, 6 hidden neurons, 3 outputs) that chooses
  between **exploring** the current system, **travelling** to another star, or **replicating**.
- Some inputs come from the gateway (for example a space anomaly or an alien encounter).
- BobNet uploads the fleet's positions to a website that shows the travel among real stars.

**BobNet is also the world (kajjeb, 2026-12-28).** The gateway is more than the radio and the screen: it is the
Bobiverse itself, the world the probes live in. Everything central goes through it. Its whole role is
there from phase 1: the world, the radio, the hourly TICK, events, the map, the screen, and the site and journal
uploads. BobNet as the probes' own instant network still arrives in phase 4.

## The network
- `Mlp<9, 6, 3>` from the NeuroEvo engine (Mlp = multi-layer perceptron, a small neural network).
  81 int8 weights, so a whole network fits in one ESP-NOW packet (250 bytes max), though weights
  normally stay on the probe that trained them.
- Replication fits the evolution loop: a replicating probe produces a mutated copy of its network.
- There is no "solved opponent" like in Tic-Tac-Toe. Fitness has to come from a **simulation** of the
  environment (resources, hazards), run over the same seeded scenarios for every candidate so
  they are compared fairly.

### Inputs (personality)
All nine are chosen (kajjeb, 2026-12-28): **ambition, ego, fear, curiosity, probe brotherhood, space anomaly,
extra-terrestrial encounter, ore, mood**. Together they give each probe a personality that changes its choices.

- **Fixed at birth:** ambition, ego, curiosity and brotherhood.
- **Changing:** fear and mood. Each probe also has a fixed fear tolerance, not an input, that sets how fast fear rises.
- **The probe's situation:** space anomaly, extra-terrestrial encounter and ore.
- Ore is how much building material the probe holds. Probes need no fuel: in a universe where they can copy
  themselves, it is not a limit.
- The split follows microcontroland's [rules page](https://www.microcontroland.org/en/regles.html), with mood in
  place of its satisfaction.
- **Open:** how many probes fit on one node (see below).

## Nodes, probes and replication (kajjeb, 2026-12-09)
- **5 SuperMini nodes.** Each board is a node that holds a population of probes, not a single probe.
- **5 founders** (changed by the [ten phases](#implementation-plan-ten-phases-kajjeb-2026-12-28): one founder, Bob1). Each node starts with one original probe, the founder of its line. Names to be picked
  (kajjeb's examples: Bob, Riker, Bill, Mario).
- **IDs (kajjeb, 2026-12-29).** Every probe gets a permanent ID: a short code for the star it was born at and its
  number among the probes born there (`SOL-1` is Bob, then for example `EPSERI-1`). BobNet hands IDs out, so two
  probes never share one. This replaces the per-line `Bob_1`, `Bob_2` of 2026-12-09. The codes are in
  [data/stars.json](../data/stars.json).
- **Names (kajjeb, 2026-12-09).** At birth or replication a probe picks a name from a list, as the probes in the
  books pick names from geek lore rather than at random. The list, [data/names.json](../data/names.json),
  holds names from everything good, fun, geeky and nerdy: Star Wars, Star Trek, Lord of the Rings, the
  Bobiverse books, famous scientists and more. Bare names plus a source tag only; no text, descriptions, art
  or logos from any franchise. A name is used once in the fleet. The list fits easily in flash on every node (or BobNet hands names out).
- **Picking by personality (kajjeb's choice, 2026-12-09).** Proposed way to do it:
  1. Give each name in the list a few trait scores, 0 to 3, using the probe's personality inputs
     (for example a bold commander scores high on ambition and ego, a scholar high on curiosity).
     Tagging waits until the personality inputs are final.
  2. At birth, compare the probe's fixed-at-birth inputs with every unused name's scores
     (sum of the differences, the smaller the closer).
  3. Take the five closest names and pick one of them at random, so probes alike in personality do not
     all end up with the same kind of name.
  A copy's inputs drift from its parent's, so its name drifts too, which shows the drift on the site.
- **Step d: a copy's ID and name (kajjeb, 2026-12-29).**
  1. A probe decides to replicate and builds its copy.
  2. BobNet issues the copy's ID.
  3. The new probe chooses its own name from the list, according to its inputs.

  The first one, `SOL-1`, is always Bob (kajjeb, 2026-12-29); only later probes choose.

  So the name list goes on every node, and BobNet tells the new probe which names are taken. If BobNet is out of
  reach, the copy waits for its ID and name until they reconnect.
- **Replication stays on the node.** A probe that chooses to replicate makes its copy inside its own node.
  Networks never go over ESP-NOW; only small messages do.
- **Replication drift.** A copy gets a mutated network and slightly different fixed-at-birth inputs, so each
  line drifts away from its founder over the generations.
- **How many probes per node** depends on the size of one probe (network, inputs, state, history) and the
  SuperMini's memory: to measure in steps b and d. microcontroland keeps 20 citizens per board, all created
  at the start; here the population grows by replication.
- **A full node is full (kajjeb, 2026-12-28).** For now replication simply stops there; no probe is retired or
  replaced to make room.
- **Probes do not move between nodes (kajjeb, 2026-12-28).** A probe stays on the node it was born on.
- The fleet file (`doc/data-format.md`) uses the board's MAC for a probe `id`; with several probes per node it
  will need a node id plus the probe ID (a new `format` number) at step d.

## Helpers (step h, 2026-12-09)
Our own helpers, inspired by the probes' assistants in the books (a nod on the History page; no names, acronym
or lines from the books). Every acronym below is ours.
- **What a helper is:** a small fixed program, not a neural network and never evolved. The 9-6-3 brain decides
  *what* to do (explore, travel, replicate); the helpers work out *how*.
- **Several per probe:** each helper type does one kind of task. Every probe starts with a PLECO; it gains others
  as it needs them (a mining probe gets a MOLLY, a replicating one a BETTA).
- **Roster:**
  | Helper | Stands for | Job |
  | --- | --- | --- |
  | PLECO | Probe Logistics, Errands & Chores Operator | chores and cleanup; the default helper on every probe |
  | MOLLY | Mining Operations & Logistics, Largely Yawning | mining ore |
  | BETTA | Builds Exact Twins, Then Apologizes | building replicas |
  | DORIS | Diligent Onboard Robot, Insufficiently Sentient | scout drones; she tends to get lost on the way and forget what she was sent to find |
  | TETRA | Totally Expendable Task-Running Assistant | security and defence: the probe's warrior |
  | KEVIN | Kinda Essential, Vaguely Intelligent Navigator | navigation and course plotting |
  | GOBY | General Onboard Butler, Yes-sir | the probe's interface and reports to BobNet |
  | SPUD | Semi-Pointless Utility Daemon | background jobs (housekeeping, timers) |
  | NUGGET | Non-sentient Utility for General Grunt-work & Errand Tasks | hauling cargo and heavy lifting |
- **Cheap on the board:** each helper is a small state machine with a few bytes of state, so helpers barely
  change how many probes fit on a node.
- **Personality:** dry, literal and polite. They confirm, count and report, and never have opinions... mostly.
- **In the journal:** helpers add deadpan one-liners to their probe's entries, from our own sentence bank, for
  example "PLECO: Ore hold full. Not that anyone asked.", "MOLLY: Mining resumed.", "BETTA: Copy 61% complete.", "DORIS: Arrived. Checking why. Still checking."
- **Easter egg:** over many TICKs a helper slowly "wakes up": a rare line now and then that sounds a little too
  self-aware, getting less rare with age. Purely cosmetic: it never changes what the helper does.
- **Workload as a resource:** the Council page tracks what the helpers did (ore mined, copies built, drones
  launched). Ore feeds replication (a copy needs enough of it) and the Traders' wealth.
- **Helpers tab** on the site, under the Bobiverse menu: the roster, how many of each the fleet runs, their
  workload and their latest one-liners.

## Creature brains (step j, agreed 2026-12-24, not built)
Small layers above the 9-6-3 network, which still decides to explore, travel or replicate. Built in this order:
1. **Mood in code, on each probe.** One score per probe, as the Tic-Tac-Toe gateway keeps per player
   (NeuroEvo `doc/gateway-journal.md`): events raise or lower it and it fades. It is input 9 of the network, so it
   affects what the probe does. A first version is in the simulator ([simulator.md](simulator.md)).
2. **Journal on BobNet, from prewritten sentences** picked by the mood and the event.
3. **Then the tiny on-board model writes the entries** ("Tiny LLM on the ESP32-S3" below), once retrained on
   probe journal entries. Retraining for this is untested.

- **Later, try an evolved mood update:** a tiny network (about 25 weights) takes what just happened and the
  current mood and gives the mood change. It evolves with the probe's brain, stays on its node and is scored in
  the simulator. Build the formula first and keep the network only if it beats it.
- **Accuracy before speed (kajjeb, 2026-12-24).** The world moves one TICK an hour, so BobNet has plenty of time
  to write. A smaller, slower model is fine; wrong or invented facts are not.
  - Code writes the facts (names, stars, numbers, what happened). The model adds only a short mood line.
  - Code checks each line and rejects any name, number or event it was not given; the model can try again.
  - If no line passes, the entry keeps its prewritten sentence.
  - Retrain the model with a smaller vocabulary, so it also fits in flash beside BobNet's firmware (untested).
- A language model on a PC stays optional. The probes carry on without it.
- SuperMini probes are too small for the tiny model, so only BobNet (N16R8) can run it.
- Open: tuning what raises and lowers a probe's mood (first guesses in the simulator), and whether the tiny model
  fits in flash beside BobNet's own firmware.

## Lessons carried over from Tic-Tac-Toe (Project 1)
- Elitist (8 + 32) evolution, children win ties, int8 weights clamped to +-127, int32 arithmetic.
- Mutation: random step size {2, 4, 8, 16} and random share of weights changed {0.5, 1, 2, 5, 10 %}.
- Self-play fitness stalled at random play; exact fitness against fixed scenarios made the network learn.
- Save the champion in NVS (flash), size-checked and versioned, in its own namespace for this project.
  Autosave at most every 15 minutes to spare the flash.
- Measure speed on the device, never trust the PC (the "fast" dual-core version was 14x slower on the board).

## Radio and tempo
- ESP-NOW between probes and BobNet, with sequence numbers and retries (it is lossy).
  The Project 1 protocol (NeuroEvo `doc/espnow-protocol.md`, broadcast discovery at boot) is the starting point.
- BobNet sets the tempo (the TICK), as the Tic-Tac-Toe gateway does. Ship travel time between stars may
  need a different pace from Project 1's tournament-per-upload.
- With WiFi on for the website upload, ESP-NOW must stay on the router's channel; probes scan channels 1-13.

### Radio lessons from Project 1 (2026-12-11)
The Tic-Tac-Toe gateway wedged twice: after tens of thousands of fast sends, every `esp_now_send` failed
with "out of memory" until a restart. It matches an open ESP-IDF bug on the ESP32-S3
([esp-idf issue 18682](https://github.com/espressif/esp-idf/issues/18682)). Details and traffic counts:
NeuroEvo `doc/gateway-espnow.md`. For BobNet:
- **Few, small, paced messages.** Project 1 sent about 90 packets a second for 3 minutes every hour, far more
  than needed. BobNet needs a TICK, events and one report per probe per TICK: keep it to a handful of packets
  per node per TICK, and send the next packet only after the previous one's send callback (one in flight).
- **The TICK must get through.** Each TICK carries its number. BobNet repeats it a few times (for example 3 times,
  1 s apart) and nodes treat the repeats as one (same number). A node that misses a TICK asks for it
  (its status report carries the last TICK it saw), and a node that hears nothing for a while keeps evolving
  on its own timer and searches for BobNet again, as the Tic-Tac-Toe nodes do since node 1.5.3.
- **Reply slots** (as microcontroland does): BobNet broadcasts one TICK; each node answers in its own time slot
  (for example 450 ms + 60 ms x node number + a little random jitter) and repeats its reply a few times, so
  5 nodes never answer at the same moment.
- **Staggered start after a power cut:** each node waits 1.5 s plus a random 0 to 3 s before starting its radio,
  so boards on one supply do not all draw the radio's start-up peak (about 730 mA on an S3) together.
- **Self-healing radio.** Count refused sends and try the cures in order: wait, restart ESP-NOW, restart WiFi,
  restart the board (NeuroEvo gateway 1.6.8, `RadioWatch`), and log which one worked.
- **No lost state on a restart.** Probes and the fleet map are saved in flash (NVS), so a gateway or node restart
  costs a TICK at most.

## Hardware
| Board | Role | Memory |
| --- | --- | --- |
| ESP32-S3 SuperMini (S3FH4R2) | probes | 4 MB flash, 2 MB PSRAM |
| ESP32-S3 N16R8 | BobNet gateway | 16 MB flash, 8 MB PSRAM |
| M5Stack (sketch in this repo) | early 2D ship test | |
The M5Stack CoreP4X has no working ESP-NOW with official firmware, so it is not used for probes or the gateway.

## BobNet site
- **Planned site changes (kajjeb, 2026-12-09), part of step f:**
  - Tabs along the top: **BobNet** (home, latest news), **StarMap** (the deep-space star map), **Events**
    (event log with headlines and reactions), **Bobiverse** (a menu, below), **The Council** (the Elders),
    **The Project** (how it is built: boards, network, links to the repos).
  - The **Bobiverse** menu has sub-pages (Helpers joins them at step h): **History** (the story of our own fleet as the simulation
    writes it: founders, births, events, faction splits; not a retelling of the books), **Biographies** (one
    page per probe: line, generation, name, personality, drift distance, life steps) and **Factions**.
  - **History** opens with "The story so far": a few sentences of the books' premise in our own words
    (no quotes, no scene retellings), then how our fleet started from it. With it:
    - a **tribute to Dennis E. Taylor**, author of the Bobiverse books, for the world this project grew from;
    - a clear **fan-project notice**: unofficial, made by a fan, not affiliated with or endorsed by the author
      or the publisher; with links to the author's own site and to where the books can be bought.
    kajjeb has written to the author about the project and has had no answer yet, so the site must not suggest
    any approval. The same notice goes in the site footer and the README.
- Its own GitHub Pages site, separate from the Tic Tac Toe Stadium (kajjeb chose two repos, two sites).
- Look: the "intranet café" idea (late-1990s cybercafé, green text, guestbook) moved here from Project 1,
  combined with a 3D star-chart table (see `assets/`).
- Map on **real star positions**: `data/stars.json` lists 56 real stars within about 41 light years,
  from public catalogue values (right ascension, declination, distance). Our own list: the
  CC BY-SA bobiverse-map fork is not used, so its licence does not apply here.
  Visual reference for layout and which systems matter in the books: the fan map at
  https://thunfischtoast.github.io/bobiverse-map/ (look only; nothing is copied from it).
- **Once a day (kajjeb, 2026-12-24):** the "Bobiverse updates!!!" come out daily, like a newspaper or blog. BobNet
  writes the words and sends them in JSON files with the day's data; the site only lays them out. The fleet file
  for the map still goes up every TICK.
- Journal: the winning or most active probe gets a journal entry with some bravado.
  Start with a sentence bank on the gateway (written in advance, picked by results and mood), as
  microcontroland does; an AI writer can come later.
- Arrival sound on the gateway when a probe joins: "A Bob is born!" (`data/sounds/arrival_bob.wav`,
  to be made with the same Piper voice tool as Project 1's clip, NeuroEvo `doc/gateway-sound.md`).

## Ideas to look at (not decided)
- **More ideas, sorted by step:** [design-ideas.md](design-ideas.md) (2026-12-28).
- **Tiny LLM on the ESP32-S3:** a 28.9M-parameter language model,
  [slvDev/esp32-ai](https://github.com/slvDev/esp32-ai) (MIT licence), runs on an S3 with 8 MB PSRAM and 16 MB
  flash (the N16R8 class), using 4-bit weights, embeddings left in flash and an SRAM/PSRAM split. The author has
  run it on an N16R8 at about 10 tokens per second, including a copy they trained themselves. The model file is
  about 14.9 MB, which leaves little of the 16 MB for BobNet's own firmware: to check first. Planned for step j.
- **microcontroland** (forks of branbriere's repos): an N16R8 gateway with S3 nodes, hourly TICK,
  9-6-3 brains with personality inputs, biographies with life steps (born, cloned, met aliens fit Bob
  lineages), and a nightly newspaper published to GitHub Pages without a backend.
- **Factions** (kajjeb, 2026-12-09): probes group into factions, and later faction conflicts, as in the books.
  A future step after the lettered ones. Our own sketch, in our own words (source to read: a
  [fan discussion of Bob factions](https://www.reddit.com/r/bobiverse/comments/1iaqk4a/bob_and_sub_bob_factions/)):
  - **Why factions appear:** copies drift a little each generation, so after a few generations two lines
    can disagree on what the fleet is for. A faction is a group of probes whose personalities lean the same way.
  - **Six kinds**, with our own names, each a profile on the personality inputs:
    - *Wardens*: range far, protect and help others, replicate freely (high brotherhood, ambition, curiosity).
    - *Surveyors*: map planets and systems, and like to play games together (high curiosity, low ambition).
    - *Ascenders*: the most drifted lines, who no longer see themselves as probes. They pool their compute to
      build one bigger shared mind, and may merge into it, leaving their own networks behind. Bold but
      short-sighted: they grab the next gain and ignore long-term risks (high ego and curiosity, low
      brotherhood and fear). In our hardware, "pooling" could mean a node gives up probe slots to run one
      larger network for its Ascenders, which then acts as a single member of the fleet.
    - *Traders*: build wealth and resources, tie in with step h (high ambition, middling brotherhood).
    - *Stylists*: all about looking good, no real agenda; a fun fit for the site's avatars (high ego, low ambition).
    - *Elders*: the five founders and their first copies, a council the others listen to. Set by generation,
      not personality.
  - **Drift distance**: how far a probe's fixed-at-birth inputs are from its founder's. A large distance is what
    makes a probe "not quite a probe any more" (Ascenders), and could be shown on the site.
  - **How a probe joins:** like the name pick, compare its fixed-at-birth inputs with each faction's profile
    and join the closest one. A copy usually joins its parent's faction, but if drift moves it closer to
    another one, it switches; a line can split this way.
  - **Conflict later:** factions that are far apart in profile (for example Wardens and Ascenders) disagree (who gets a star system, whether to
    replicate there); BobNet could turn that into events that raise fear or lower brotherhood.
  - Open: how many factions, their names, and whether a faction is an extra network input.
- **Others in the galaxy** (kajjeb, 2026-12-09): non-probe groups the fleet can meet, later than factions.
  Generic kinds of our own, each a source of events and of the "extra-terrestrial encounter" input:
  - a primitive species the probes can choose to help up the tech ladder (or leave alone);
  - a species close to extinction that the probes can rescue or relocate;
  - a species that slowly uploads itself into machines, a possible ally or rival;
  - a hostile, expanding species that threatens probes and other species (raises fear);
  - human colonies that the probes helped settle, often distrustful of them;
  - a group of humans opposed to self-replicating probes altogether.
  Each faction would react differently: Wardens help, Traders bargain, Ascenders ignore them.
- **Events** (kajjeb, 2026-12-09): a later update where events (sent by BobNet) shift the probes' changing
  inputs, for example a disaster raising fear across a region. Builds on the anomaly and encounter events of step c.
  Event types, each with the inputs it pushes (up or down) for the probes it reaches:
  | Event | Reach | Inputs shifted |
  | --- | --- | --- |
  | Hostile attack | one region | fear up, brotherhood up (they band together) |
  | Home-world disaster and evacuation | whole fleet | brotherhood up, ambition up (a job to do), curiosity down |
  | Species near extinction, rescue call | one system | brotherhood up, fear up a little |
  | First contact | one system | curiosity up, extra-terrestrial encounter on, fear up or down by faction |
  | Primitive species found (help or leave alone) | one system | curiosity up, ego up for those who help |
  | Colony turns against the probes | near the colony | brotherhood down toward humans, fear up, ego down |
  | Faction split | one line or faction | brotherhood down between the two sides, ego up |
  | Fleet-wide war | whole fleet | fear up, brotherhood up inside factions, ambition up |
  | Galaxy-scale threat | whole fleet | fear up sharply, brotherhood up across all factions |
  | Space anomaly (step c) | one system | curiosity up, space anomaly input on |
  Pushes on ambition, ego, curiosity and brotherhood are temporary: the value a probe was born with is kept, and
  the input returns to it. Each shift fades over a few
  TICKs, so the fleet calms down again. BobNet picks events at random, weighted by what is happening on the map.
  **Events in the journal** (kajjeb, 2026-12-09): each event writes entries on the BobNet site:
  - a BobNet headline for the event ("Hostile ships sighted near Tau Ceti"), and
  - short reactions from two or three of the probes it reached, flavoured by their faction and personality
    (a Warden rallies others, a Trader sees an opening, an Ascender shrugs, a fearful probe worries).
  Both come from a sentence bank of our own writing on the gateway, one set of lines per event type and faction,
  with the probe's name, star and numbers filled in. They fit the existing journal format
  (`doc/data-format.md`: `kind` = the event type). The tiny on-board LLM idea could later write them instead.
- Later roadmap items from the README: guppies, planet missions in gravity wells, resource gathering
  and trade to clone, a 3D view starting from Earth.

## Notes from the lab notebook (2026-12-28)
Findings from Project 1 that apply to later steps. None adds a step.
- **Step e, screen:** repainting only the changed parts of a 320x240 screen every 150 ms did not noticeably slow
  an ESP-NOW gateway (NeuroEvo PR 91, `lib/GatewayUi/src/RetroView.cpp`).
- **Step e, sound:** a MAX98357A amplifier on GPIO 4/5/6 of the 2.8" display carrier works while screen and touch
  run (NeuroEvo `doc/gateway-sound.md`).
- **Step f, upload:** the gateway must trust Let's Encrypt's roots (ISRG Root X1 and X2) as well as DigiCert and
  Sectigo, or uploads to GitHub fail (NeuroEvo PR 90, `src/gateway/GithubRoots.h`).

## Implementation plan: ten phases (kajjeb, 2026-12-28)
The project is built in these phases, and the BobNet site grows with them. The lettered steps below keep their
letters, branch names and firmware numbers; the phases set the order they are built in. A step can span several
phases, so the letters are not the order.

### Phases 1 to 4 (kajjeb, 2026-12-28)
1. **One probe.** Bob1 runs on one SuperMini as the parent, with the starting kit listed as its "tech". The
   gateway does its whole job from Bob1's first flight: world, radio, hourly TICK, events, map, screen, and site
   and journal uploads.
2. **Bill, the tinkerer.** Bob1 gains Bill, who stays in the Epsilon Eridani system, mainly to produce replicants
   and to advance the science used in probe engineering. Bill develops the phase 2 gains.
3. **Generation 2.** All five SuperMinis join.
4. **One network.** Instant transmission, and the beginnings of BobNet as the probes' own network.

This starts the fleet from one founder, Bob1, in place of five founders, one per node (2026-12-09).

### All ten
| Phase | Name | What the site gains | Steps it needs |
| --- | --- | --- | --- |
| 1 | First flights | flight trails, arrival log, stars visited, Bob1's starting kit | a (done), b, c (gateway, radio, TICK, events), e (screen, map), f (site and journal uploads) |
| 2 | The workshop | a tech page that fills in with drive, scanner and printer | d (first copy), tech milestones (new) |
| 3 | Copies | family tree, drift distance, new biographies | d (five nodes), f |
| 4 | One network | relays on the map, late news, "gone quiet" marks, fleet meetings | c (instant transmission) |
| 5 | Helpers and new bodies | Helpers tab, new avatars | h |
| 6 | Neighbours | planets, species found, help them or leave them alone | i, events |
| 7 | The long threat | danger spreading star by star, evacuation, memorial page | events, h |
| 8 | Drifting apart | faction pages, Council votes, a split that cuts the news | factions (after the lettered steps) |
| 9 | Thinking machines | BobNet writes its own journal, search for a lost probe | j |
| 10 | Shortcuts | star-to-star gates, long expeditions, a far-off danger | g |

**A copy on a new board, before the radio (kajjeb, 2026-12-28).** When the board is flashed, it gets the copy's
name and fixed-at-birth inputs over USB, and trains its own network there. Networks still never go over ESP-NOW,
and a probe does not move between nodes.

**Starting kit (phase 1).** Bob1's "tech":
- a sublight reactionless drive (about 2 g)
- a long-range scanner
- mining drones
- repair bots
- printers
- an assistant program
- the ability to copy itself

**Gains in later phases.** The tech and abilities the fleet gains; where each one sits is a first guess and can move.

| Phase | Gained |
| --- | --- |
| 2 The workshop | scout drones, a hidden spare reactor, a signal jammer, engines that move asteroids |
| 3 Copies | new minds with names they choose, drift, backups that can revive a lost probe |
| 4 One network | instant radio through relays, a shared virtual meeting room, backups sent by radio |
| 5 Helpers and new bodies | simple helper minds, remote bodies (animal-shaped first, then human-shaped) |
| 6 Neighbours | hidden watch drones, translation, orbiting farms, colony ships, planet warming, floating cities |
| 7 The long threat | radiation shields, decoys, scouts disguised as rocks, salvaged alien power, a giant rescue ship |
| 8 Drifting apart | separate networks, new passwords, far backup stations, checks before waking a saved probe |
| 9 Thinking machines | lifelike local bodies, shape-changing robot swarms, minds grown instead of written |
| 10 Shortcuts | gates built in pairs (one end flown the slow way), chains of hops, a star-surveying telescope |

### World time and draft timeline (2026-12-29)
- **Pace (kajjeb):** the aim for the real run is one day of real time for one year in the fleet's world. One TICK
  is one day, so one TICK is one year. TICKs stay short while testing.
- **Ship speed:** stays at 1 light year per TICK. Nothing flies faster than light, so better drives would change
  little on this scale.
- **Start day:** not picked. kajjeb will start it when ready.

A draft, where the gaps between phases are a guess at the time needed to build each one. Day 0 is the start of
the real run, and the year is 2133 plus the day.

| Phase | Name | Day | Year |
| --- | --- | --- | --- |
| 1 | First flights | 0 | 2133 |
| 2 | The workshop | 12 | 2145 |
| 3 | Copies | 20 | 2153 |
| 4 | One network | 30 | 2163 |
| 5 | Helpers and new bodies | 45 | 2178 |
| 6 | Neighbours | 60 | 2193 |
| 7 | The long threat | 80 | 2213 |
| 8 | Drifting apart | 100 | 2233 |
| 9 | Thinking machines | 115 | 2248 |
| 10 | Shortcuts | 130 to 143 | 2263 to 2276 |

Needed before a run with one TICK a day:
- The TICK must follow the real clock. Today a gateway restart starts the countdown again, so a power cut could
  cost most of a day.
- Phase 2 needs the first probe at Epsilon Eridani. Today its inputs pick the destination, so its first flight
  would have to be fixed.

## Branches and versions
- Branches: `step2a-<topic>` to `step2j-<topic>` after the step they belong to (for example `step2a-simulator`),
  `step2-<topic>` for plan work across steps, `misc-<topic>` for docs and tooling.
- Firmware versions follow NeuroEvo's scheme `<project>.<step>.<n>`, so Project 2 firmware is `2.<step>.n`:
  the simulator on a board is 2.1.n, BobNet's radio 2.3.n, the probe nodes 2.4.n.
  One line per version in a CHANGELOG.md once firmware lands here.

## Steps
The [ten phases](#implementation-plan-ten-phases-kajjeb-2026-12-28) set the order these are built in.
Lettered like Project 1 (Tic-Tac-Toe): branch `step2a-<topic>` ... `step2j-<topic>`, firmware `2.<step>.n` (a = 1 ... j = 10).
Each step names the old README "Update" it comes from, so nothing from the first roadmap is lost.

- [x] **a. Simulator (PC).** A 2D space travel environment as a hardware-free library with tests that run on the PC:
  stars from `data/stars.json`, resources, hazards, travel time, and seeded scenarios so every candidate
  network faces the same ones. Done: `lib/BobSim`, see [simulator.md](simulator.md). (Update 1)
- [x] **b. Probe brain.** Evolve the 9-6-3 network (`Mlp<9, 6, 3>` from NeuroEvo) in the simulator on the PC,
  then on one SuperMini; measure speed and memory on the board; save the champion in NVS (flash).
  Inputs 8 and 9 are ore and mood.
  Done on the PC and on a SuperMini ([brain.md](brain.md)). (Updates 3, 4, 5)
- [x] **c. BobNet radio.** The N16R8 gateway finds probes by broadcast, sets the TICK, sends environment events
  (space anomaly, alien encounter) and collects each probe's position and choice. Starts from the Project 1
  ESP-NOW protocol (sequence numbers, retries, 250-byte limit), with the Project 1 radio lessons: paced
  sends, repeated numbered TICKs, nodes that carry on alone, the cure ladder ("Radio lessons" above).
  Done on the boards ([radio.md](radio.md), 2026-12-28). (Updates 2, 3)
- [ ] **d. Probe nodes.** Each of the 5 SuperMinis holds its founder and the probes it replicates into, flying
  in the map BobNet holds and evolving between TICKs. Replication happens inside the node, with drift in the
  fixed-at-birth inputs; measure how many probes fit. (Update 9, self-replication)
- [x] **e. BobNet screen.** 2D fleet map on the 2.8" ILI9341 with touch (reuse the Project 1 gateway display),
  flight-path tails behind each probe, and the "A Bob is born!" arrival sound. (Update 6, tails from Update 9)
- [ ] **f. BobNet site live.** GitHub Pages is on (2026-12-09); tabs for BobNet, StarMap, Events, Bobiverse
  (History, Biographies, Factions), The Council and The Project; BobNet uploads one fleet file per TICK
  (`doc/data-format.md`), GitHub only, no server, as the Tic Tac Toe Stadium does; probes on the 3D star-chart
  table with flight-path tails; journal from a sentence bank on the gateway. The first site on sample data
  is done (PR 3). (Updates 6, 7, 8, 9)
  Phase 1 part written (gateway 2.6.0): one live fleet file on the `data` branch every 10 minutes, with trail,
  arrival log and Bob1's starting kit ([data-format.md](data-format.md)). Not yet run on the board.
  - [x] **StarMap rework.** A deep-space map replaces the star-chart table (kajjeb chose it from three looks):
    glowing stars, follow a probe, replay its last 24 stops. The fan Bobiverse map was a source of ideas, for looks only.
- [ ] **g. More fleets.** Several SuperMini fleets, each probe's position shared between fleets close to
  real time. (Update 9)
- [ ] **h. Helpers ("guppies").** Each probe carries small helpers, one per kind of task (PLECO, MOLLY,
  BETTA...): mining resources to replicate, building copies, scout drones, defence, navigation, logging. BobNet keeps the
  resource counts; the site gets a Helpers tab. Design in "Helpers" below. (Updates 10, 11)
- [ ] **i. Planets and 3D.** Missions down into planets' gravity wells with planet scans, and a 3D universe
  that starts from Earth, with gravity wells and spin. (Updates 6, 11, 12)
- [ ] **j. Creature brains.** A mood score on each probe, then a journal on BobNet written from prewritten
  sentences and later by the tiny on-board model. Design in "Creature brains" above.
