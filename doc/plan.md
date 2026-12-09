# Project 2 plan: Bobiverse probes and BobNet

Everything known about Project 2 so far, gathered from the NeuroEvo project on 2026-12-08.
The engine (genome, network, evolution loop, flash saves) lives in
[kajjeb/NeuroEvo](https://github.com/kajjeb/NeuroEvo) and is shared with Project 1 (Tic-Tac-Toe).
This repo holds what is special to Project 2: the probes, the BobNet gateway, the simulator and the site.

Inspired by the ideas in the Bobiverse books (self-replicating probes with personalities).
Our own designs only: no names, ships, characters or cover art from the books.

## The idea
- Several ESP32-S3 SuperMinis are probes. One ESP32-S3 N16R8 is the fleet gateway, **BobNet**.
- Each probe runs a **9-6-3 network** (9 inputs, 6 hidden neurons, 3 outputs) that chooses
  between **exploring** the current system, **travelling** to another star, or **replicating**.
- Some inputs come from the gateway (for example a space anomaly or an alien encounter).
- BobNet uploads the fleet's positions to a website that shows the travel among real stars.

## The network
- `Mlp<9, 6, 3>` from the NeuroEvo engine (Mlp = multi-layer perceptron, a small neural network).
  81 int8 weights, so a whole network fits in one ESP-NOW packet (250 bytes max), though weights
  normally stay on the probe that trained them.
- Replication fits the evolution loop: a replicating probe produces a mutated copy of its network.
- There is no "solved opponent" like in Tic-Tac-Toe. Fitness has to come from a **simulation** of the
  environment (fuel, resources, hazards), run over the same seeded scenarios for every candidate so
  they are compared fairly.

### Inputs (personality)
Seven of the nine are named: **ambition, ego, fear, curiosity, probe brotherhood, space anomaly,
extra-terrestrial encounter**. Together they give each probe a personality that changes its choices.

**Open, not decided (Karl's call):**
- The two missing inputs. Candidates seen in microcontroland's citizens (also 9-6-3 int8 brains):
  charisma, threat, anger, satisfaction.
- Which inputs are fixed at birth and which change over time. One possible split (from
  microcontroland): fixed traits such as ego and ambition, changing state such as fear.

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

## Hardware
| Board | Role | Memory |
| --- | --- | --- |
| ESP32-S3 SuperMini (S3FH4R2) | probes | 4 MB flash, 2 MB PSRAM |
| ESP32-S3 N16R8 | BobNet gateway | 16 MB flash, 8 MB PSRAM |
| M5Stack (sketch in this repo) | early 2D ship test | |
The M5Stack CoreP4X has no working ESP-NOW with official firmware, so it is not used for probes or the gateway.

## BobNet site
- Its own GitHub Pages site, separate from the Tic Tac Toe Stadium (Karl chose two repos, two sites).
- Look: the "intranet café" idea (late-1990s cybercafé, green text, guestbook) moved here from Project 1,
  combined with a 3D star-chart table (see `assets/`).
- Map on **real star positions**: `data/stars.json` lists 26 real stars within about 34 light years,
  from public catalogue values (right ascension, declination, distance). Our own list: the
  CC BY-SA bobiverse-map fork is not used, so its licence does not apply here.
- Journal: after each run the winning or most active probe gets a journal entry with some bravado.
  Start with a sentence bank on the gateway (written in advance, picked by results and mood), as
  microcontroland does; an AI writer can come later.
- Arrival sound on the gateway when a probe joins: "A Bob is born!" (`data/sounds/arrival_bob.wav`,
  to be made with the same Piper voice tool as Project 1's clip, NeuroEvo `doc/gateway-sound.md`).

## Ideas to look at (not decided)
- **Tiny LLM on the ESP32-S3:** a 28.9M-parameter language model runs at about 9.5 tokens/s on an S3
  with 8 MB PSRAM (the N16R8 class), using 4-bit weights, embeddings left in flash and an SRAM/PSRAM
  split. Probes (or BobNet) could write their own journal entries.
  [Write-up](https://www.hackster.io/marinmandarinegirl/i-trained-my-own-30m-parameter-ai-to-run-on-an-esp32-898629).
  Custom inference code with an unchecked licence: a learning reference, not a dependency.
- **microcontroland** (forks of branbriere's repos): an N16R8 gateway with S3 nodes, hourly TICK,
  9-6-3 brains with personality inputs, biographies with life steps (born, cloned, met aliens fit Bob
  lineages), and a nightly newspaper published to GitHub Pages without a backend.
- Later roadmap items from the README: guppies, planet missions in gravity wells, resource gathering
  and trade to clone, a 3D view starting from Earth.

## Branches and versions
- Branches: `step2-<topic>` (for example `step2-simulator`), `misc-<topic>` for docs and tooling.
- Firmware versions follow NeuroEvo's scheme `<project>.<step>.<n>`, so Project 2 firmware is `2.0.n`.
  One line per version in a CHANGELOG.md once firmware lands here.

## Suggested order
1. Environment simulator (PC first, with seeded scenarios), and settle the two missing inputs.
2. Evolve the 9-6-3 network on the PC, then on a SuperMini; measure speed and memory on the board.
3. Probes and BobNet over ESP-NOW (reuse the Project 1 protocol).
4. BobNet uploads positions; the site draws them on the star-chart table.
5. Journals, sounds, guppies, planets.
