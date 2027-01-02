# Von-Neumann-probe-Bobiverse-

Project 2 of [NeuroEvo](https://github.com/kajjeb/NeuroEvo): self-replicating space probes, each with a 9-6-3
network, on ESP32-S3 SuperMinis, an N16R8 gateway (BobNet) that keeps the world, and the BobNet website
(static files, GitHub Pages).

`README.md` has the layout and status, `doc/plan.md` what is decided and what is still open.

## Build, test, flash

PlatformIO, from the repository root, with NeuroEvo cloned next to it as `../NeuroEvo`.
[COMMANDS.md](COMMANDS.md) has boards, ports and serial keys.

```
pio test -e native            # all PC tests
pio run -e probe -e gateway   # build both firmwares
tools/flash.sh <ID>           # build, flash and monitor one board (Linux; IDs in tools/boards.sh)
pio run -e sim_demo -t exec   # compare simple policies in the simulator
pio run -e train -t exec      # evolve a probe brain on the PC
```

Run the first two before a pull request; GitHub runs both too (`.github/workflows/build.yml`). Flashing needs
the board plugged in, so the owner does it.

Website: no build step to view it (`python -m http.server`). After changing `js/bobnet3d.js`, run `npm install`
once and `npm run build`, and commit the bundle.

## Rules to check in a review

**Public repository**
- Refer to the owner as "kajjeb" or "the author", never by real name: in files, commit messages and pull requests.
- No secrets. WiFi details and the GitHub token stay in `src/gateway/Secrets.h` (git-ignored).
- MIT licence. An unofficial fan project: our own designs, text and art. Probe names in `data/names.json` are bare
  names only, with no franchise text, art or logos. No data copied from the CC BY-SA fan map.

**Code**
- Simulator, brain, radio and map logic in `lib/` stays free of Arduino code, so the PC tests cover it
  (`RadioCare.h` is the ESP32-only exception).
- No hand-written assembly. Standard code and official libraries, so it runs on any board.
- Keep files small and readable. Comments say why, not what.
- A short name or abbreviation gets a plain-language comment where it is declared, and a new term goes in
  `doc/glossary.md`.
- `lib/BobSim/src/Stars.h` is generated: edit `data/stars.json`, then run `node tools/make-stars.mjs`.
- A change to css or js bumps the `?v=` numbers in `index.html`.

**Radio and saved data**
- Networks (weights) are never sent over ESP-NOW, only small messages (250 bytes at most).
- Keep traffic low; probes carry on by themselves if BobNet goes quiet.
- A change to a message's layout or meaning bumps `kVersion` in `lib/BobLink/src/BobMessages.h`, and both
  boards must be flashed.
- `kDataVersion` changes only when the meaning or format of saved data changes.

**Versions and branches**
- A firmware change raises `FW_VERSION` in its `main.cpp` (`2.<step>.<n>`) and adds a line to `CHANGELOG.md`,
  in the same pull request.
- Branches: `step2a-<topic>` to `step2j-<topic>`, `step2-<topic>` for work across steps, or `misc-<topic>`.
