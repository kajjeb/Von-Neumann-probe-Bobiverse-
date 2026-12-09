# Von-Neumann-probe-Bobiverse-

Trying to create an artificial neural network on traveling space probes based on the Bobiverse books.

One ESP32-S3 full board to act as a fleet gateway, BobNet.

Multiple ESP32-S3 Superminis to create Fleets.

All of this is then uploaded to a website to see the actual travel in space.

Can we add exploration missions on planets (gravity wells) later ?

## In this repo
- [doc/plan.md](doc/plan.md): everything decided and still open for Project 2 (network, inputs, radio, hardware, site, ideas).
- [assets/](assets/): Meshy prompts, web-ready 3D models (BobNet signs, star-chart table, pins, probe tokens) and previews.
- [data/stars.json](data/stars.json): 26 real nearby stars (RA, Dec, distance) for the map.
- `index.html`, `style.css`, `js/`: the **BobNet site** (GitHub Pages). A 3D star-chart table with the real stars, the fleet's probes, the BobNet sign, each probe's avatar and the journal. Data format: [doc/data-format.md](doc/data-format.md); a sample fleet is in `data/fleet/`.
- `2D Ship on M5Stack.ino`: the first 2D ship test.

### BobNet site
Open it locally with `python -m http.server` in the repo root, then http://localhost:8000.
The page needs no build step. Only after changing `js/bobnet3d.js`: `npm install` once, then `npm run build`, which rebuilds `js/bobnet3d.bundle.js` (three.js, MIT, bundled with esbuild, MIT). Bump the `?v=` numbers in `index.html` when css or js change.

Project 2 of [NeuroEvo](https://github.com/kajjeb/NeuroEvo), which holds the shared engine and Project 1.

## Status (2026-12-09)
Project 2 starts for real after Project 1 (Tic-Tac-Toe) is done. What is ready so far:
- [x] Plan with everything decided and still open: [doc/plan.md](doc/plan.md) (PR 1).
- [x] Meshy prompts and 23 web-ready 3D models: BobNet signs and relays, star-chart table, map pins and scenery, probes in four states, four probe avatars (PRs 1 and 2).
- [x] 26 real nearby stars for the map, from a public catalogue (PR 1).
- [x] First BobNet site: 3D star-chart table, fleet, avatars and journal, running on sample data (PR 3).
- [ ] Turn on GitHub Pages: Settings, Pages, "Deploy from a branch", branch `main`, folder `/ (root)`. The site then appears at https://kajjeb.github.io/Von-Neumann-probe-Bobiverse-/.
- [ ] Steps a to i below, starting with the simulator (a) and the 9-6-3 probe network (b).
- [ ] Open: the two missing network inputs, which personality inputs are fixed at birth and which change over time, and how a copy reaches a new board (see [doc/plan.md](doc/plan.md)).

## Steps
Lettered like Project 1 (Tic-Tac-Toe): branch `step2a-<topic>` ... `step2i-<topic>`, firmware `2.<step>.n` (a = 1 ... i = 9).
Each step names the old README "Update" it comes from, so nothing from the first roadmap is lost.

- [ ] **a. Simulator (PC).** A 2D space travel environment as a hardware-free library with tests that run on the PC:
  stars from `data/stars.json`, fuel, resources, hazards, travel time, and seeded scenarios so every candidate
  network faces the same ones. The `2D Ship on M5Stack.ino` sketch is the starting point. (Update 1)
- [ ] **b. Probe brain.** Evolve the 9-6-3 network (`Mlp<9, 6, 3>` from NeuroEvo) in the simulator on the PC,
  then on one SuperMini; measure speed and memory on the board; save the champion in NVS (flash).
  Needs the two missing inputs: until Karl picks them, they stay at 0. (Updates 3, 4, 5)
- [ ] **c. BobNet radio.** The N16R8 gateway finds probes by broadcast, sets the TICK, sends environment events
  (space anomaly, alien encounter) and collects each probe's position and choice. Starts from the Project 1
  ESP-NOW protocol (sequence numbers, retries, 250-byte limit). (Updates 2, 3)
- [ ] **d. Probe nodes.** Each SuperMini runs its own network, flies in the map BobNet holds, and keeps
  evolving between TICKs. Replication makes a mutated copy of the network: first as a new probe inside
  the simulation, later on a new board. (Update 9, self-replication)
- [ ] **e. BobNet screen.** 2D fleet map on the 2.8" ILI9341 with touch (reuse the Project 1 gateway display),
  flight-path tails behind each probe, and the "A Bob is born!" arrival sound. (Update 6, tails from Update 9)
- [ ] **f. BobNet site live.** Turn on GitHub Pages; BobNet uploads one fleet file per TICK
  (`doc/data-format.md`), GitHub only, no server, as the Tic Tac Toe Stadium does; probes on the 3D star-chart
  table with flight-path tails; journal from a sentence bank on the gateway. The first site on sample data
  is done (PR 3). (Updates 6, 7, 8, 9)
- [ ] **g. More fleets.** Several SuperMini fleets, each probe's position shared between fleets close to
  real time. (Update 9)
- [ ] **h. Helpers ("guppies").** Sub-agents that help a probe: mining resources to replicate, trade between
  probes, control of smaller drone ships. BobNet keeps the resource counts. (Updates 10, 11)
- [ ] **i. Planets and 3D.** Missions down into planets' gravity wells with planet scans, and a 3D universe
  that starts from Earth, with gravity wells and spin. (Updates 6, 11, 12)

Ideas that are not steps yet: a tiny on-board language model that writes the journal (see [doc/plan.md](doc/plan.md)).

### IDEAS

https://www.google.com/search?q=+esp32-s3+space+travel+on+a+2d+plane&sca_esv=d28dadea53b59b7e&rlz=1C1ONGR_frCA1199CA1199&biw=2560&bih=1271&sxsrf=AKL5yDjafvuQlDtREKlVj_qMu860uk468Q%3A1795980330010&ei=KnwMa6ILyuXQ8Q-n5vTxBQ&uact=5&oq=+esp32-s3+space+travel+on+a+2d+plane&gs_lp=Egxnd3Mtd2l6LXNlcnAiJCBlc3AzMi1zMyBzcGFjZSB0cmF2ZWwgb24gYSAyZCBwbGFuZTIFEAAY7wUyBRAAGO8FMggQABiABBiiBDIFEAAY7wUyBRAAGO8FSI9VUABYwUhwAHgBkAEAmAF_oAGvC6oBBDEyLjS4AQPIAQD4AQGYAhCgAtELwgIEECEYCpgDAOIDBRIBMSBAkgcEMTIuNKAH1DCyBwQxMi40uAfRC8IHBDEuMTXIBxSACAE&sclient=gws-wiz-serp&mstk=AUtExfCMCB1WEqHVZFQUUg0ydVLZY6CNNWvL03uCLc_JrnDYAhul-ao6S8WZSDh5IlKopl853DaXYGuDaZrIB6Q-soSUzpPGDN6SjvxU7hD0DZxvrAfPmX7m6JU1DDJ6OTtzr-OSUSrSG794J2WRTH-yl79nVXp29-qZ__rdEVlJrUeFXJAIOmhqSZ5yzLfInwX5aECpJGQ9_1c0fPKqbMadmyB1C5msXYBINBAuC893aNdnhZol685HlPHi5RzxMkLn4PXy-WeUwmm624OabbT-FW8gBQR-JIsEI7CxmYNsFLkjTJNaSlnzbGGxg78Lp2ikHtXt1BkcPaZdJuzYhmJiHt_8FoGpAoRDj028te_zFPZKcpC95UA6I0QHrXf9WSzc16CqGs1DHCzCM0D5LneNjf18ZjyLk0Sl6dBmn_89TTwAg11sgk2jrzyyYR5WIVtiNOsqyt-Fk-LeWUyV2LpBFVluxnSqdzQXEXEh12o1GN8TgM2iLk-gR4T3OJHjvOMdrGS6-ddtezRm6TbMdlhpL4OzImh2oDBYINtydVgmtARK1nZJq1kQadpu9XCAYDkZpdG6D0CVnAl3K3p5yPH0ZMhvCHC-&csuir=1&aioh=3&mtid=zHwMa4LyIo3aptQPiaOi0Ac&udm=50#aof=1

