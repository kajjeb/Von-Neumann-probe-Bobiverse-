# Von-Neumann-probe-Bobiverse-

Self-replicating space probes, each with its own small neural network, on ESP32-S3 boards. Inspired by the
ideas in the Bobiverse books; our own designs, text and art. The one exception is probe names: like the probes
in the books, ours pick names from geek lore ([data/names.json](data/names.json)), bare names only, with no
text, descriptions, art or logos from any franchise.

Project 2 of [NeuroEvo](https://github.com/kajjeb/NeuroEvo), which holds the shared engine and Project 1 (Tic-Tac-Toe).

## Parts
- **Probes**: each probe runs a 9-6-3 network (9 inputs, 6 hidden neurons, 3 outputs) that chooses between
  **exploring** the current system, **travelling** to another star, or **replicating**.
- **Nodes**: 5 ESP32-S3 SuperMinis. Each starts with one founder probe and grows a population as its probes
  replicate. Copies stay on their node, with a mutated network and a slight drift in their fixed-at-birth
  inputs, so each line drifts from its founder. IDs run per line (`Bob_1`, `Bob_2`, ...), and at birth or
  replication each probe picks a name that suits its personality from the geek-lore list in
  [data/names.json](data/names.json). Details in [doc/plan.md](doc/plan.md).
- **BobNet**: an ESP32-S3 N16R8 as the fleet gateway. It sets the tempo (the TICK), feeds some inputs (a space
  anomaly, an alien encounter) and collects the probes' positions over ESP-NOW.
- **BobNet site**: a GitHub Pages site (https://kajjeb.github.io/Von-Neumann-probe-Bobiverse-/) with tabs:
  BobNet (latest news), StarMap (3D deep-space map of real nearby stars with a flight replay, each probe's avatar), Events, a Bobiverse
  menu (History, Biographies, Factions), The Council and The Project.

## Getting the code
```bash
git clone https://github.com/kajjeb/Von-Neumann-probe-Bobiverse-.git
```
The engine (genome, network, evolution loop, flash saves) is in [kajjeb/NeuroEvo](https://github.com/kajjeb/NeuroEvo);
clone it next to this one once the firmware steps start. Everything decided and still open is in [doc/plan.md](doc/plan.md).
Short names and terms are explained in NeuroEvo's [doc/glossary.md](https://github.com/kajjeb/NeuroEvo/blob/main/doc/glossary.md).

## Folder layout
```
Von-Neumann-probe-Bobiverse-/   repository root
  README.md
  doc/plan.md                   the full Project 2 plan: network, inputs, radio, hardware, site, ideas
  doc/design-ideas.md           ideas to pick from, sorted by step (nothing decided)
  doc/data-format.md            the fleet file BobNet uploads for the site
  doc/simulator.md              how the simulator works and its numbers
  doc/brain.md                  the probe brain: score, training, results
  doc/radio.md                  BobNet radio: the two messages, TICK, search, events
  platformio.ini                PlatformIO setup: simulator tests and demo (PC only so far)
  lib/BobSim/                   the simulator, no Arduino code
  lib/BobBrain/                 the probe's 9-6-3 network and its score
  src/sim_demo/                 PC program comparing simple policies
  src/train/                    PC program that evolves a brain
  lib/BobLink/                  radio messages, BobNet's and the probe's side, the live flight, the website file
  lib/BobMap/                   the star map on BobNet's screen, no Arduino code
  src/probe/                    SuperMini firmware: evolves a brain, flies in BobNet's world
  src/gateway/                  N16R8 firmware: BobNet, the world's clock, events, radio, screen and uploads
  COMMANDS.md, CHANGELOG.md     terminal commands, firmware versions
  tools/flash.sh, monitor.sh    one command per board (tools/boards.sh lists the boards)
  test/                         simulator, brain, radio and map tests
  index.html, style.css         the BobNet site
  js/bobnet.js                  site logic: loads data/fleet/, switches tabs, runs the StarMap tab
  js/pages.js                   the text pages (home, Events, History, Biographies, Factions, Council)
  js/starmap.js                 the StarMap: stars, probes, trails and replay on a 2D canvas
  js/bobnet3d.js                header sign, avatars and gateway face (three.js); bundled into js/bobnet3d.bundle.js
  data/stars.json               56 real stars (position, data, potential) from public sources
  data/names.json               names probes pick from at birth (bare names + source tag)
  data/fleet/                   sample fleet file (the live one is on the `data` branch)
  assets/meshy/                 Meshy prompts (sections A-F, copy-paste text)
  assets/models/                23 web-ready 3D models (GLB)
  assets/previews/              preview images
  tools/make-stars.mjs          rebuilds lib/BobSim/src/Stars.h from data/stars.json
  tools/reduce.mjs              shrinks Meshy models for the web (see assets/README.md)
  tools/preview/                three.js preview pages for the signs and the star-chart table
  2D Ship on M5Stack.ino        the first 2D ship test
```

## Status
Project 2 started on 2026-12-28, after Project 1 (Tic-Tac-Toe) was done.

### Ready so far (done)
- [x] Plan with everything decided and still open: [doc/plan.md](doc/plan.md) (PR 1).
- [x] Meshy prompts and 23 web-ready 3D models: BobNet signs and relays, star-chart table, map pins and scenery, probes in four states, four probe avatars (PRs 1 and 2).
- [x] 26 real nearby stars for the map, from a public catalogue (PR 1); 56 since 2026-12-29.
- [x] First BobNet site: 3D star-chart table, fleet, avatars and journal, running on sample data (PR 3).
- [x] GitHub Pages on (2026-12-09): https://kajjeb.github.io/Von-Neumann-probe-Bobiverse-/
- [x] Plan: lettered steps a-i (PR 5); nodes, founders and replication on the node (kajjeb, 2026-12-09); one founder, Bob1, since 2026-12-28.

### Project 2 steps
Lettered like Project 1. Each step names the "Update" of the first README roadmap it comes from, so nothing is lost.
- [x] **a. Simulator (PC).** A 2D space travel environment as a hardware-free library with tests that run on the PC:
  stars from `data/stars.json`, resources, hazards, travel time, and seeded scenarios so every candidate
  network faces the same ones. Done: `lib/BobSim`, see [doc/simulator.md](doc/simulator.md). (Update 1)
- [x] **b. Probe brain.** Evolve the 9-6-3 network (`Mlp<9, 6, 3>` from NeuroEvo) in the simulator on the PC,
  then on one SuperMini; measure speed and memory on the board; save the champion in NVS (flash).
  Inputs 8 and 9 are ore and mood. Done. (Updates 3, 4, 5)
- [x] **c. BobNet radio.** The N16R8 gateway finds probes by broadcast, sets the TICK, sends environment events
  (space anomaly, alien encounter) and collects each probe's position and choice. Starts from the Project 1
  ESP-NOW protocol (sequence numbers, retries, 250-byte limit). Done: [doc/radio.md](doc/radio.md). (Updates 2, 3)
- [ ] **d. Probe nodes.** Each of the 5 SuperMinis holds its founder and the probes it replicates into, flying
  in the map BobNet holds and evolving between TICKs. Replication happens inside the node, with drift in the
  fixed-at-birth inputs; measure how many probes fit. (Update 9, self-replication)
- [ ] **e. BobNet screen.** 2D fleet map on the 2.8" ILI9341 with touch (reuse the Project 1 gateway display),
  flight-path tails behind each probe, and the "A Bob is born!" arrival sound. (Update 6, tails from Update 9)
  Map written (gateway 2.6.2, `lib/BobMap`), not yet tried on the board; the sound is still to do.
- [ ] **f. BobNet site live.** GitHub Pages is on (2026-12-09); tabs for BobNet, StarMap, Events, Bobiverse
  (History, Biographies, Factions), The Council and The Project; BobNet uploads one fleet file per TICK
  (`doc/data-format.md`), GitHub only, no server, as the Tic Tac Toe Stadium does; probes on the 3D star-chart
  table with flight-path tails; journal from a sentence bank on the gateway. The first site on sample data
  is done (PR 3). (Updates 6, 7, 8, 9)
  - [x] **StarMap rework.** A deep-space map replaces the star-chart table (kajjeb chose it from three looks):
    glowing stars, follow a probe, replay its last 24 stops. The fan Bobiverse map was a source of ideas, for looks only.
- [ ] **g. More fleets.** Several SuperMini fleets, each probe's position shared between fleets close to
  real time. (Update 9)
- [ ] **h. Helpers ("guppies").** Each probe carries small helpers, one per kind of task (PLECO, MOLLY,
  BETTA...): mining resources to replicate, building copies, scout drones, defence, navigation, logging. BobNet keeps the
  resource counts; the site gets a Helpers tab. Design in [doc/plan.md](doc/plan.md), "Helpers". (Updates 10, 11)
- [ ] **i. Planets and 3D.** Missions down into planets' gravity wells with planet scans, and a 3D universe
  that starts from Earth, with gravity wells and spin. (Updates 6, 11, 12)
- [ ] **j. Creature brains.** A mood score on each probe feeds its network; BobNet writes the journal
  from prewritten sentences first, then with a tiny model on the board. Design in [doc/plan.md](doc/plan.md),
  "Creature brains".

## Ideas and references
- **Tiny LLM on the ESP32-S3**: BobNet could write the journal entries itself (step j; details in [doc/plan.md](doc/plan.md)).
- **microcontroland**: N16R8 gateway with S3 nodes, hourly TICK, 9-6-3 brains with personality inputs, a nightly newspaper on GitHub Pages. Notes in NeuroEvo's [doc/microcontroland-notes.md](https://github.com/kajjeb/NeuroEvo/blob/main/doc/microcontroland-notes.md).
- kajjeb's search: [ESP32-S3 space travel on a 2D plane](https://www.google.com/search?q=+esp32-s3+space+travel+on+a+2d+plane&sca_esv=d28dadea53b59b7e&rlz=1C1ONGR_frCA1199CA1199&biw=2560&bih=1271&sxsrf=AKL5yDjafvuQlDtREKlVj_qMu860uk468Q%3A1795980330010&ei=KnwMa6ILyuXQ8Q-n5vTxBQ&uact=5&oq=+esp32-s3+space+travel+on+a+2d+plane&gs_lp=Egxnd3Mtd2l6LXNlcnAiJCBlc3AzMi1zMyBzcGFjZSB0cmF2ZWwgb24gYSAyZCBwbGFuZTIFEAAY7wUyBRAAGO8FMggQABiABBiiBDIFEAAY7wUyBRAAGO8FSI9VUABYwUhwAHgBkAEAmAF_oAGvC6oBBDEyLjS4AQPIAQD4AQGYAhCgAtELwgIEECEYCpgDAOIDBRIBMSBAkgcEMTIuNKAH1DCyBwQxMi40uAfRC8IHBDEuMTXIBxSACAE&sclient=gws-wiz-serp&mstk=AUtExfCMCB1WEqHVZFQUUg0ydVLZY6CNNWvL03uCLc_JrnDYAhul-ao6S8WZSDh5IlKopl853DaXYGuDaZrIB6Q-soSUzpPGDN6SjvxU7hD0DZxvrAfPmX7m6JU1DDJ6OTtzr-OSUSrSG794J2WRTH-yl79nVXp29-qZ__rdEVlJrUeFXJAIOmhqSZ5yzLfInwX5aECpJGQ9_1c0fPKqbMadmyB1C5msXYBINBAuC893aNdnhZol685HlPHi5RzxMkLn4PXy-WeUwmm624OabbT-FW8gBQR-JIsEI7CxmYNsFLkjTJNaSlnzbGGxg78Lp2ikHtXt1BkcPaZdJuzYhmJiHt_8FoGpAoRDj028te_zFPZKcpC95UA6I0QHrXf9WSzc16CqGs1DHCzCM0D5LneNjf18ZjyLk0Sl6dBmn_89TTwAg11sgk2jrzyyYR5WIVtiNOsqyt-Fk-LeWUyV2LpBFVluxnSqdzQXEXEh12o1GN8TgM2iLk-gR4T3OJHjvOMdrGS6-ddtezRm6TbMdlhpL4OzImh2oDBYINtydVgmtARK1nZJq1kQadpu9XCAYDkZpdG6D0CVnAl3K3p5yPH0ZMhvCHC-&csuir=1&aioh=3&mtid=zHwMa4LyIo3aptQPiaOi0Ac&udm=50#aof=1).
- **Bobiverse map** (fan-made): [thunfischtoast.github.io/bobiverse-map](https://thunfischtoast.github.io/bobiverse-map/), an interactive 3D map of the stars and systems in the books. Used as a visual reference for the StarMap only: link, no data copied (its data is CC BY-SA, see [doc/plan.md](doc/plan.md)).
- **Factions**: probes group into factions, and later faction conflicts, as in the books. A future step after the lettered ones.
- **Events**: a later update where BobNet sends events that shift the probes' changing inputs (details in [doc/plan.md](doc/plan.md)).
- These are ideas only. Each is decided when its step starts.

## Firmware versions
Same scheme as NeuroEvo: `<project>.<step>.<n>`, so Project 2 firmware is `2.<step>.n` (a = 1 ... j = 10):
the simulator on a board is 2.1.n, BobNet's radio 2.3.n, the probe nodes 2.4.n. `n` goes up by one per merged
change and starts again at 0 on a new step. One line per version in a `CHANGELOG.md` once firmware lands here.

Branch names: `step2a-<topic>` to `step2j-<topic>` after their step, `step2-<topic>` for plan work across steps,
`misc-<topic>` for docs and tooling.

## Build and test
The BobNet site needs no build step to view:
```
python -m http.server        # in the repo root, then open http://localhost:8000
```
Only after changing `js/bobnet3d.js`:
```
npm install                  # once
npm run build                # rebuilds js/bobnet3d.bundle.js (three.js and esbuild, both MIT)
```
Bump the `?v=` numbers in `index.html` when css or js change.

The simulator and brain (need PlatformIO, and [NeuroEvo](https://github.com/kajjeb/NeuroEvo) cloned next to this
repository as `NeuroEvo/`):
```
pio test -e native            # tests
pio run -e sim_demo -t exec   # compare simple policies over 1000 scenarios
pio run -e train -t exec      # evolve a probe brain and measure it (a few minutes)
node tools/make-stars.mjs     # only after changing data/stars.json
```

## Next steps
The project is built in ten phases ([doc/plan.md](doc/plan.md#implementation-plan-ten-phases-kajjeb-2026-12-28)); now in phase 1, one probe.

Updated 2026-12-28.

### Now
- [x] Step b, the probe brain: done on the PC and on SuperMini 6374 ([doc/brain.md](doc/brain.md), commands in [COMMANDS.md](COMMANDS.md)).

### Open questions (not decided)
- How many probes fit on one node (to measure in steps b and d).
- The StarMap layout (rework in step f; kajjeb to look at options, the fan map can give ideas).

## Licence
MIT, see [LICENSE](LICENSE).

**Fan project.** Unofficial and made by a fan, inspired by the Bobiverse books by Dennis E. Taylor. Not
affiliated with or endorsed by the author or his publishers. The Bobiverse and its story belong to its author.
