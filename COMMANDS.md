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
tools/flash.sh 6374      # SuperMini, first probe node (env probe)
tools/monitor.sh 6374    # only the monitor, no flashing
```
Options: `--env ENV`, `--no-monitor`, `--dry-run`. New boards go in `tools/boards.sh`.

**Raw commands (what the script runs):**
```
P=/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_8C:45:98:0D:63:74-if00
pio run -e probe -t upload --upload-port $P
pio device monitor -e probe --port $P
```
If a command says "permission denied": `sudo chmod a+rw /dev/ttyACM*`. If an upload cannot connect, hold **BOOT**
while plugging the board in, upload again, then press RESET.

## PC (simulator and brain)
```
pio test -e native            # all PC tests
pio run -e sim_demo -t exec   # compare simple policies over 1000 scenarios
pio run -e train -t exec      # evolve a probe brain and measure it (a few minutes)
```

## ESP32-S3 SuperMini probe (step b)
The `probe` firmware (folder `src/probe/`) evolves one probe brain on the board.

Commands on the serial monitor, **each followed by Enter** (the monitor does not show what you type): `s` status,
`m` measure the champion on 200 unseen scenarios, `k` save now, `erase` (erase the saved champion and restart),
`h` help. A better champion is saved at most every 15 minutes.

Expect `[boot] probe 2.2.1` with the sizes of a brain, a probe's world and the evolution, `[load]` (whether a champion
was saved), then `[train]` and `[mem]` every 30 s and every 100 generations.

**For step b, send back** the first lines after boot and a few `[train]` and `[mem]` lines.

## Before a pull request
```
pio test -e native
pio run -e probe
```
GitHub runs both on every pull request (`.github/workflows/build.yml`).
