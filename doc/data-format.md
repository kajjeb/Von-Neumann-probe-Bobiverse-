# Fleet file format (format 2)

What the BobNet gateway uploads for the site: one file, `data/fleet/live.json` on the repository's **`data`
branch**, written over at each upload (every 10 minutes; `kUploadSeconds` in `src/gateway/main.cpp`). Missing
values are `null`, never 0. The page reads it from raw.githubusercontent.com (cached for about 5 minutes), so
uploads do not add commits to `main` or rebuild the site. Without it, the page shows the hand-made sample in
`data/fleet/` (format 1, named by `data/fleet/index.json`). The code that builds the file is
`lib/BobLink/src/FleetFile.h`.

Format 2 adds to format 1: `intervalS` (seconds per TICK), and on each probe `hull`, `ore`, `copies`,
`visited` (number of different stars) and `trail` (star names in the order reached, up to 24).

## Top level
| Field | Meaning |
|---|---|
| `format` | Version of this format. Now 1. |
| `sample` | `true` only in hand-made test files. The page then says it shows a sample. |
| `firmware` | Gateway firmware version (`FW_VERSION`, e.g. `2.3.0` for BobNet radio, step c). |
| `tick` | The gateway's tick counter (BobNet sets the tempo). |
| `time` | UTC time of the upload, ISO 8601. `null` if the gateway had no clock yet. |
| `probes` | Every probe the gateway knows (below). |
| `sites` | Things placed at stars (below). |
| `journal` | Newest first: `{"time", "probe", "kind", "en"}`. Facts stay in `probes`; the words are here. |
| `editions` | The daily "Bobiverse updates!!!", newest first, up to 14: `{"date", "probe", "tone", "headline", "log", "others", "world"}`. `tone` is `steady`, `cocky` or `gloomy`; `others` (a line on each other probe) and `world` are `null` when there is nothing to say. |
| `notes` | Text that explains gaps: restarts, lost WiFi, failed uploads. |

## A probe
| Field | Meaning |
|---|---|
| `id` | The probe's ID, e.g. `SOL-1`: birth star code and number. Stays the same for the whole world. |
| `name` | Display name. |
| `avatar` | Which holographic body the site shows: `captain`, `scholar`, `worrier` or `showoff`. |
| `parent` | `id` of the probe it was copied from, or `null` for the first of a line. |
| `generation` | 0 for an original, parent's generation + 1 for a copy. |
| `state` | The network's last choice: `explore`, `travel` or `replicate`. |
| `at` | Star it is at (exact name from `data/stars.json`), or `null` while travelling. |
| `from`, `to`, `progress` | While travelling: start star, target star, share of the way done (0 to 1). |
| `mood` | -100 to 100. The avatar cheers at 50 and up, slumps at -30 and below. |
| `traits` | The personality inputs, 0 to 100: `ambition`, `ego`, `fear`, `curiosity`, `brotherhood`, `anomaly`, `alien`. The two inputs still to be chosen will be added here (format 2). |

## A site
`{"star": "Tau Ceti", "kind": "asteroids"}`. Kinds: `hub` (BobNet relay), `asteroids`, `alien`,
`anomaly`, `wreck`, `system`. Each kind has its own model on the map.

## The daily edition
From 6 PM Eastern time (`kEditionHour`, `kTimeZone` in `src/gateway/main.cpp`), once a day, about the probe with
the most copies, new stars and hits since the last edition. The sentences are in `lib/BobLink/src/Words.h`; names
and numbers come from the probes' reports. A preview made with key `j` is replaced by that evening's edition.

## data/fleet/index.json (the sample only)
`{"format": 1, "latest": "2026/12/09/01.json", "files": [...]}`.

## What the gateway does not know yet
Every probe is shown as generation 0 with no parent and the `captain` avatar: copies are step d. The journal
keeps the newest 40 entries (born, travel, arrival, replicate, anomaly, alien, lost). An arrival the gateway did not
hear in time may be missing from the journal.
