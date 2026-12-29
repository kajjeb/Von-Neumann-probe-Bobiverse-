# Commands

## Once: get the code
Clone this repository next to NeuroEvo, which holds the engine. On the Steam Deck:
```
cd ~/dev
git clone https://github.com/kajjeb/Von-Neumann-probe-Bobiverse-.git
git -C NeuroEvo pull
```

## Flash the probe firmware (SuperMini 6374)
```
cd ~/dev/Von-Neumann-probe-Bobiverse-
git pull
P=/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_8C:45:98:0D:63:74-if00
~/.platformio/penv/bin/pio run -e probe -t upload --upload-port $P
```
Press the board's RESET button, then:
```
~/.platformio/penv/bin/pio device monitor -e probe --port $P
```
"Permission denied": `sudo chmod a+rw /dev/ttyACM*`.

## What you should see
- `[boot] probe 2.2.0` and the sizes of a brain, a probe's world and the evolution.
- `[load]`: whether a champion was saved before.
- `[train]` and `[mem]` every 30 s and every 100 generations: generation, points per run, ms per generation,
  free memory.

Keys: `s` status, `m` measure the champion on 200 unseen scenarios, `k` save now, `r` twice erase the saved
champion and restart. It saves a better champion at most every 15 minutes.

For step b, send back the first lines after boot and a few `[train]` and `[mem]` lines.
