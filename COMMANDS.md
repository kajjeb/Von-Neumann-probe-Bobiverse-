# Terminal commands

PlatformIO commands to test, build, flash and watch Project 2. Run them in the repository root. The layout matches
Project 1's [COMMANDS.md](https://github.com/kajjeb/NeuroEvo/blob/main/COMMANDS.md).

## Once: get the code
This repository needs NeuroEvo (the engine) cloned next to it. On the Steam Deck:
```
cd ~/dev
git clone https://github.com/kajjeb/Von-Neumann-probe-Bobiverse-.git
git -C NeuroEvo pull
```
Later, before building: `git pull` in both folders.

## Common commands
```
pio run -e ENV                      # build only
pio run -e ENV -t upload            # build and flash
pio run -e ENV -t upload -t monitor # build, flash, then open the serial log
pio device monitor -e ENV           # serial log only (115200 baud); Ctrl+C to quit
pio run -e ENV -t clean             # delete that env's build files
pio run -e ENV -t erase             # wipe the whole flash, NVS included (the saved champion is lost)
pio device list                     # show the serial ports
```
If `pio` is not found, use `~/.platformio/penv/bin/pio`.

### Choosing the port
With more than one board plugged in, always name it (`--upload-port PORT` to flash, `--port PORT` to monitor).
- **Steam Deck:** `/dev/ttyACM0` is the Deck's own controller, so never flash it. Use the board's fixed name from
  `ls /dev/serial/by-id/`.
- **Windows PC:** a COM port, from `pio device list` or Device Manager.

### Commands per board (Steam Deck / Linux)
**One command per board: `tools/flash.sh <ID>`.** The ID is the last 4 hex digits of the board's MAC. The script
builds, uploads, asks you to press RESET, then monitors and logs to `~/dev/Bobiverse-logs/<ID>/`.
```
tools/flash.sh ADAC      # BobNet, the N16R8 gateway (env gateway), port marked USB
tools/flash.sh 6374      # SuperMini, first probe node, Bob (env probe)
tools/monitor.sh ADAC    # only the monitor, no flashing
```
Options: `--env ENV`, `--no-monitor`, `--dry-run`. New boards go in `tools/boards.sh`.

**Raw commands (what the script runs):**
```
P=/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_8C:45:98:0D:63:74-if00
pio run -e probe -t upload --upload-port $P
pio device monitor -e probe --port $P

G=/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_DC:0A:69:4D:AD:AC-if00
pio run -e gateway -t upload --upload-port $G
pio device monitor -e gateway --port $G
```
If a command says "permission denied": `sudo chmod a+rw /dev/ttyACM*`. If an upload cannot connect, hold **BOOT**
while plugging the board in, upload again, then press RESET.

## PC (simulator and brain)
```
pio test -e native            # all PC tests
pio run -e sim_demo -t exec   # compare simple policies over 1000 scenarios
pio run -e train -t exec      # evolve a probe brain and measure it (a few minutes)
```

## BobNet, the N16R8 gateway (step c)
The `gateway` firmware (folder `src/gateway/`) keeps the world's clock and talks to the probes over ESP-NOW
([doc/radio.md](doc/radio.md)), and shows the star map on the 2.8" screen (step e).

**Screen:** tap a star or a probe to see what it is and centre on it, tap empty space to go back to Sol, drag to
turn, **-** and **+** zoom. All star names show once zoomed in. ADAC keeps the touch calibration from Project 1; on a
board without one, tap the centre of each cross. Hold a finger on the screen at power-up to calibrate again.
Upside down: change `kRotation` in `src/gateway/Screen.h` from 1 to 3. The screen holds still for a few seconds
during each upload.

**Sound:** a MAX98357A amplifier on GPIO 4 (BCLK), 5 (LRC), 6 (DIN), powered from 5V, wired as for Project 1
(NeuroEvo `doc/gateway-sound.md`). When a new probe starts its life, or a probe finishes a copy, BobNet plays a fanfare,
"A Bob is born!" and cheers, and the screen throws confetti and fireworks for five seconds. Test it with `b`; `:newworld` makes every probe be born again. The clip is
`data/sounds/arrival_bob.wav` (16-bit WAV, mono): replace it and flash to change it. It is made by
`tools/make-born-sound.py` from a Piper `en_US-ljspeech-high` voice (public domain).

Keys on the serial monitor, **no Enter**, as on the Project 1 gateway: `s` status, `t` next TICK now, `f` switches
between 30 s and one-hour TICKs, `a` alien encounter and `n` space anomaly where the first probe is, `u` upload to the website now, `b` celebrates a birth (sound and screen), `j` writes today's journal so far and uploads it, `m` sound on or off, `h` help.

Lines starting with `:`, then Enter: `:every N` (seconds between TICKs), `:alien [star]`, `:anomaly [star]`,
`:newworld` (every probe starts a new life).

**TICK length:** `kTickSeconds` near the top of `src/gateway/main.cpp`, 300 (five minutes) for now (3600 = one hour). Change
it and flash again. `f` and `:every` change it only until the gateway restarts.

Expect `[boot] bobnet 2.6.4, flash 16 MB, PSRAM 8 MB`, then `[probe] joined:` with `Bob SOL-1` once Bob finds it, and
`[tick]` lines.

**For step c:** flash both boards, keep both monitors open, Bob should report a move
after each TICK (`t` for one at once).

### Website upload (step f), set up once
1. Make the branch the gateway writes to:
   ```
   cd ~/dev/Von-Neumann-probe-Bobiverse-
   git fetch && git push origin origin/main:refs/heads/data
   ```
2. On GitHub: Settings > Developer settings > Fine-grained tokens. Only repository
   `Von-Neumann-probe-Bobiverse-`, permission **Contents: Read and write**, nothing else.
3. Create `src/gateway/Secrets.h` (git ignores it, so it is never published):
   ```
   #define GW_WIFI_SSID "your network name"
   #define GW_WIFI_PASS "your password"
   #define GW_GITHUB_TOKEN "github_pat_..."
   ```
   The network must be 2.4 GHz with WPA2, as for Project 1.
4. `tools/flash.sh ADAC`. The first upload runs about a minute after boot, then every 10 minutes
   (`kUploadSeconds` in `src/gateway/main.cpp`). Press `u` to upload now.

Expect `[upload] PUT: HTTP 200` or `201`, then `done; radio back on channel 1`. `HTTP 401` = wrong token,
`404` = the token cannot reach the repository or the `data` branch is missing. The probes cannot hear BobNet
while it uploads; they catch up at the next TICK.

## ESP32-S3 SuperMini probe (steps b and c)
The `probe` firmware (folder `src/probe/`) evolves one probe brain on the board, and flies it in BobNet's world
while it keeps learning.

Commands on the serial monitor, **each followed by Enter** (the monitor does not show what you type): `s` status,
`m` measure the champion on 200 unseen scenarios, `k` save now, `name X` (up to 8 letters, default `Bob`; the number is in the ID, which BobNet gives),
`erase` (erase the saved champion and restart; the flight is kept), `h` help. A better champion is saved at most every 15 minutes.

Expect `[boot] probe 2.3.3` with the sizes of a brain, a probe's world and the evolution, `[load]` (whether a champion
was saved), then `[flight]`, `[radio]`, `[train]` and `[mem]` every 30 s and every 100 generations. Flashing this
version keeps the champion saved by step b.

## Before a pull request
```
pio test -e native
pio run -e probe -e gateway
```
GitHub runs both on every pull request (`.github/workflows/build.yml`).
