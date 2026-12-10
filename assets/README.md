# Assets

3D models made by kajjeb with Meshy (Pro plan) from the prompts in `meshy/`, then shrunk for the web
with glTF-Transform (MIT): `gltf-transform optimize in.glb out.glb --compress meshopt --texture-compress webp --texture-size 1024 --simplify-ratio 0.1 --simplify-error 0.002`
(texture size 512 for the small token and beacon). The Meshy originals (40 to 146 MB each) are not kept here.

The second batch (probes, hub, buoy, scenery) has 0.9 to 3.9 million triangles per model, and Meshy's
many texture seams stop the normal simplify early. So `tools/reduce.mjs` first cuts each to 30,000
triangles with meshoptimizer's "Permissive" mode (MIT), then the same command runs with `--simplify false`:
`node tools/reduce.mjs in.glb tmp.glb 30000` (first `npm i @gltf-transform/cli meshoptimizer` in the repo root; `node_modules/` is not committed). Avatars (10,000 triangles) are not simplified. Each avatar
file is Meshy's merged-animations export, which already holds all its clips, so the single-clip exports
(idle, victory, defeat) are not needed.

| File | What | Size |
| --- | --- | --- |
| models/sign_v1_relay_ring.glb | BobNet sign, antenna half-ring | 0.7 MB |
| models/sign_v2_orbital_banner.glb | BobNet sign held by two probe pods (suggested header) | 0.7 MB |
| models/sign_v3_salvaged_hull.glb | BobNet sign on scratched hull plate | 0.7 MB |
| models/sign_v4_holo_projector.glb | BobNet sign as a hologram over a projector | 0.8 MB |
| models/map_starchart_table.glb | round star-chart table, the map frame | 1.6 MB |
| models/map_star_marker_pin.glb | pin for each star | 0.6 MB |
| models/map_probe_position_token.glb | arrow token showing a probe in flight | 0.6 MB |
| models/map_route_waypoint_beacon.glb | beacon marking a probe's next jump | 1.4 MB |
| models/probe_base.glb | probe, base model | 0.6 MB |
| models/probe_travelling.glb | probe with fins folded, under thrust | 0.5 MB |
| models/probe_exploring.glb | probe with dish up and fins open | 0.6 MB |
| models/probe_replicating.glb | probe building a copy of itself on an asteroid | 0.6 MB |
| models/bobnet_relay_hub.glb | BobNet relay hub (ring station) | 0.6 MB |
| models/bobnet_relay_buoy.glb | small relay buoy | 0.6 MB |
| models/map_star_system.glb | star with two planets, map marker | 0.4 MB |
| models/map_asteroid_cluster.glb | asteroid cluster, resource node | 0.5 MB |
| models/map_space_anomaly.glb | space anomaly | 0.6 MB |
| models/map_alien_encounter.glb | alien vessel | 0.4 MB |
| models/map_derelict_wreck.glb | derelict wreck | 0.6 MB |
| models/avatar_captain.glb | rigged avatar, clips: Idle_9, Victory_Cheer, Dead, Walking, Running | 0.7 MB |
| models/avatar_scholar.glb | rigged avatar, same clips | 0.6 MB |
| models/avatar_worrier.glb | rigged avatar, same clips | 0.7 MB |
| models/avatar_showoff.glb | rigged avatar, same clips | 0.7 MB |

The signs have a blank plate: the site writes "BOBNET" on it, because Meshy garbles lettering.

`previews/` has pictures: early mock-ups (`bobnet-sign-mockups`, `galaxy-map-mockup`) and the Meshy
models in use (`bobnet-signs-meshy`, `starchart-table-preview`, `starchart-table-tokens`, and `meshy-batch-2` for the probes, avatars, hub and scenery).
`../tools/preview/` has the two pages that drew them, with three.js (MIT) from a CDN: serve the repo
root (`python -m http.server`) and open `tools/preview/signs.html` or `tools/preview/starchart-table.html`.

All prompts in `meshy/prompts.md` are now made. Still to do: cut the pin to about 100 KB (it is drawn 26 times).

## Gateway sprite (for the 2.8" screen)
`assets/sprites/gateway_96x112_16.rgb565`: 16 frames of the sprite face turning, 96x112 pixels each, RGB565
(2 bytes per pixel, high byte first), pure black = transparent (344,064 bytes in all). `gateway_sheet.png`
shows the frames in a grid. Made by `node tools/render-gateway-sprite.mjs` from `models/gateway_face_sprite.glb`;
the display code plays the frames in a loop and adds the float by moving the sprite up and down.
