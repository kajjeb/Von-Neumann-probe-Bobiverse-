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
- [ ] Environment simulator, then the 9-6-3 probe network on the NeuroEvo engine.
- [ ] Open: the two missing network inputs, and which personality inputs are fixed at birth and which change over time.

### The TicTacToe Timeline might actually be better.


## Rough timeline of what's planned:

### Initial project

Building a 2D space travel simulation on an ESP32-S3

### Update 2

add esp-now multi-ship messaging

### Update 3

Adding AI Navigation & Multi-Node Links

### Update 4

build an automated training method (such as a simple genetic algorithm) running across the ESP32 units to optimize these weights over time

### Update 5

set up on-chip flash memory saving (Preferences API) so the ESP32 doesn't forget its optimized weights when powered down

### Update 6

add a way to see the ships position on a website once per hour on a separate node called BobNet, the gateway. 

The gateway could also hold a persistent real world universe map, or solar system, to create real life travel, with gravity wells and spin.

### Update 7

build a mock Node.js / Python Flask server snippet that captures this incoming data packet and renders it using an HTML5 interactive canvas page

### Update 9

modify the HTML5 canvas to draw tail-particle lines behind each ship to chart their historical flight paths

### Update 8

Transfer the html page to github pages

### Update 9

Add mulitple Supermini Fleets, self replication,all communicating thru SCUT, for real time positions.https://bobiverse.fandom.com/wiki/SCUT

I would add an ANN to determine 3 outcomes: exploration of system, travel or replicate. 9-6-3 model. Some changes (input) come from the gateway.

### Update 10

Add Guppies! Sub-agents to help with task. https://bobiverse.fandom.com/wiki/GUPPI
Possible tasks : Mining ressources to self-replicate or trading economie. Drone control of smaller fleet ships.

### Update 11

exploration missions on planets (gravity wells) using SUDDAR https://bobiverse.fandom.com/wiki/SUDDAR

add resources gathering to gateway. trade to clone.

### Update 12

set the environment from earth. Add 3D.

### IDEAS

https://www.google.com/search?q=+esp32-s3+space+travel+on+a+2d+plane&sca_esv=d28dadea53b59b7e&rlz=1C1ONGR_frCA1199CA1199&biw=2560&bih=1271&sxsrf=AKL5yDjafvuQlDtREKlVj_qMu860uk468Q%3A1795980330010&ei=KnwMa6ILyuXQ8Q-n5vTxBQ&uact=5&oq=+esp32-s3+space+travel+on+a+2d+plane&gs_lp=Egxnd3Mtd2l6LXNlcnAiJCBlc3AzMi1zMyBzcGFjZSB0cmF2ZWwgb24gYSAyZCBwbGFuZTIFEAAY7wUyBRAAGO8FMggQABiABBiiBDIFEAAY7wUyBRAAGO8FSI9VUABYwUhwAHgBkAEAmAF_oAGvC6oBBDEyLjS4AQPIAQD4AQGYAhCgAtELwgIEECEYCpgDAOIDBRIBMSBAkgcEMTIuNKAH1DCyBwQxMi40uAfRC8IHBDEuMTXIBxSACAE&sclient=gws-wiz-serp&mstk=AUtExfCMCB1WEqHVZFQUUg0ydVLZY6CNNWvL03uCLc_JrnDYAhul-ao6S8WZSDh5IlKopl853DaXYGuDaZrIB6Q-soSUzpPGDN6SjvxU7hD0DZxvrAfPmX7m6JU1DDJ6OTtzr-OSUSrSG794J2WRTH-yl79nVXp29-qZ__rdEVlJrUeFXJAIOmhqSZ5yzLfInwX5aECpJGQ9_1c0fPKqbMadmyB1C5msXYBINBAuC893aNdnhZol685HlPHi5RzxMkLn4PXy-WeUwmm624OabbT-FW8gBQR-JIsEI7CxmYNsFLkjTJNaSlnzbGGxg78Lp2ikHtXt1BkcPaZdJuzYhmJiHt_8FoGpAoRDj028te_zFPZKcpC95UA6I0QHrXf9WSzc16CqGs1DHCzCM0D5LneNjf18ZjyLk0Sl6dBmn_89TTwAg11sgk2jrzyyYR5WIVtiNOsqyt-Fk-LeWUyV2LpBFVluxnSqdzQXEXEh12o1GN8TgM2iLk-gR4T3OJHjvOMdrGS6-ddtezRm6TbMdlhpL4OzImh2oDBYINtydVgmtARK1nZJq1kQadpu9XCAYDkZpdG6D0CVnAl3K3p5yPH0ZMhvCHC-&csuir=1&aioh=3&mtid=zHwMa4LyIo3aptQPiaOi0Ac&udm=50#aof=1

