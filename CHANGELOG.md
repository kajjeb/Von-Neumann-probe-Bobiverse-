# Changelog

Firmware versions, one line each: `version  date  firmware: what changed`. The scheme is in the README under
"Firmware versions".

- 2.2.1  2026-12-28  probe: serial commands need their own line (letter, then Enter; "erase" replaces r twice),
  so the board no longer obeys its own echoed messages.
- 2.2.0  2026-12-28  probe: step b on one SuperMini. Evolves the 9-6-3 brain on the board, prints speed and memory,
  keeps the champion in flash. Builds on GitHub (RAM 27 KB, flash 320 KB).
