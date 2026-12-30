# Changelog

Firmware versions, one line each: `version  date  firmware: what changed`. The scheme is in the README under
"Firmware versions".

- 2.6.5  2026-12-29  gateway: journal lines vary with the probe's mood; once a day at 6 PM a "Bobiverse
  updates!!!" edition about the most active probe, shown on the site; key `j` writes one now.
- 2.6.4  2026-12-29  gateway: every probe gets an ID, birth star and number (`SOL-1`), shown on serial, screen
  and site. A new world starts. Radio protocol 2: flash the probe too.
- 2.3.3  2026-12-29  probe: learns its ID from BobNet; the first probe is now "Bob". Its flight starts again;
  the champion is kept.
- 2.6.3  2026-12-29  gateway: step e, celebrates "A Bob is born!" (fanfare, cheers, confetti on screen) for a new
  probe and for a finished copy; keys `b` (try it) and `m` (mute).
- 2.6.2  2026-12-29  gateway: step e, the star map on the 2.8" screen: stars, probes and trails; tap, drag and
  zoom.
- 2.6.1  2026-12-29  gateway: 56 stars. The website log starts again.
- 2.3.2  2026-12-29  probe: 56 real stars instead of 26. The saved flight starts again; the champion is kept.
- 2.3.1  2026-12-29  probe: the next star is picked from the inputs and a survey list built on real star data,
  no longer just the nearest one. The saved champion and flight are kept.
- 2.6.0  2026-12-28  gateway: step f, uploads the fleet file (trail, arrival log, journal) to the `data` branch
  every 10 minutes; key `u` uploads now. TICK set to 5 minutes.
- 2.3.1  2026-12-28  gateway: keys act without Enter, as on the Project 1 gateway (s, t, f, a, n, h); longer
  commands start with ':'. TICK length set in code (kTickSeconds), 30 s while testing.
- 2.3.0  2026-12-28  gateway: first BobNet firmware (step c, board ADAC). Hourly TICK, world seed, passing
  events, probe list; radio with paced sends and the cure ladder.
- 2.3.0  2026-12-28  probe: step c. Finds BobNet, flies one move per TICK steered by its champion brain,
  reports back; training carries on. The saved champion is kept.
- 2.2.1  2026-12-28  probe: serial commands need their own line (letter, then Enter; "erase" replaces r twice),
  so the board no longer obeys its own echoed messages.
- 2.2.0  2026-12-28  probe: step b on one SuperMini. Evolves the 9-6-3 brain on the board, prints speed and memory,
  keeps the champion in flash. Builds on GitHub (RAM 27 KB, flash 320 KB).
