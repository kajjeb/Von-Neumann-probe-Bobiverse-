# Fleet file format (format 1)

What the BobNet gateway uploads for the site. One file per upload: `data/fleet/YYYY/MM/DD/HH.json`
(UTC time), written once and never changed. Missing values are `null`, never 0, so a lost packet
stays visible. When fields are added, `format` goes up; old files keep their number.
The page reads `data/fleet/index.json`, then the file it names as `latest`.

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
| `notes` | Text that explains gaps: restarts, lost WiFi, failed uploads. |

## A probe
| Field | Meaning |
|---|---|
| `id` | Last 4 hex digits of the board's MAC address, e.g. `1b88`. Stays the same across reboots. |
| `name` | Display name. |
| `avatar` | Which holographic body the site shows: `captain`, `scholar`, `worrier` or `showoff`. |
| `parent` | `id` of the probe it was copied from, or `null` for the first of a line. |
| `generation` | 0 for an original, parent's generation + 1 for a copy. |
| `state` | The network's last choice: `explore`, `travel` or `replicate`. |
| `at` | Star it is at (exact name from `data/stars.json`), or `null` while travelling. |
| `from`, `to`, `progress` | While travelling: start star, target star, share of the way done (0 to 1). |
| `fuel` | 0 to 100. |
| `mood` | -100 to 100. The avatar cheers at 50 and up, slumps at -30 and below. |
| `traits` | The personality inputs, 0 to 100: `ambition`, `ego`, `fear`, `curiosity`, `brotherhood`, `anomaly`, `alien`. The two inputs still to be chosen will be added here (format 2). |

## A site
`{"star": "Tau Ceti", "kind": "asteroids"}`. Kinds: `hub` (BobNet relay), `asteroids`, `alien`,
`anomaly`, `wreck`, `system`. Each kind has its own model on the map.

## data/fleet/index.json
`{"format": 1, "latest": "2026/12/09/01.json", "files": [...]}`.
