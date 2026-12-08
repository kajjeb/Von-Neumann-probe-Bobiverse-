# Assets

3D models made by Karl with Meshy (Pro plan) from the prompts in `meshy/`, then shrunk for the web
with glTF-Transform (MIT): `gltf-transform optimize in.glb out.glb --compress meshopt --texture-compress webp --texture-size 1024 --simplify-ratio 0.1 --simplify-error 0.002`
(texture size 512 for the small token and beacon). The Meshy originals (40 to 95 MB each) are not kept here.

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

The signs have a blank plate: the site writes "BOBNET" on it, because Meshy garbles lettering.

`previews/` has pictures: early mock-ups (`bobnet-sign-mockups`, `galaxy-map-mockup`) and the Meshy
models in use (`bobnet-signs-meshy`, `starchart-table-preview`, `starchart-table-tokens`).
`../tools/preview/` has the two pages that drew them, with three.js (MIT) from a CDN: serve the repo
root (`python -m http.server`) and open `tools/preview/signs.html` or `tools/preview/starchart-table.html`.

Not made yet (prompts in `meshy/prompts.md`): the probes (A), the BobNet relay hub and buoy (B),
the rigged probe avatars (C) and the scenery (D). Still to do: cut the pin to about 100 KB (it is drawn 26 times).
