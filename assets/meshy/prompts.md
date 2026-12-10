# Meshy prompts for Project 2 (probes and BobNet)

Original designs only: inspired by the idea of self-replicating probes, not by any
book's characters, ship designs or covers. No franchise, character or brand names
in any prompt. Avoid shapes that read as a known franchise (no black spider-leg
probe droids, no saucer sections with nacelles, no white egg-shaped robots).

## How to run them in Meshy
- Text-to-3D, pick a stylised (not realistic) art style if offered, ~10k polys
  (they get cut down to a few hundred KB anyway).
- Meshy's auto-rigging and its animations (Idle, Victory, Dead...) only work on
  humanoid bodies with arms and legs. The probes, BobNet hub and scenery are
  machines, so generate them static: the site animates them in three.js (spin,
  thruster glow, bobbing). Only the "probe avatars" (section C) get rigged.
- Generate 4 variants per prompt and keep the one with the cleanest silhouette.

Common ending for machine prompts (A, B, D):
> stylised low-poly sci-fi game asset, chunky readable shapes, clean hand-painted texture, matte white and graphite panels with teal glowing accents, single object, centred, no base, no text, no logos

Common ending for avatar prompts (C):
> chibi proportions, big head, small body, stylised 3D game character, clean hand-painted texture, standing A-pose, full body, single character, no base, no text

## A. Probes (one shared body, colour accents per personality)
1. **Probe, base model**: compact deep-space probe shaped like a stubby hexagonal
   barrel, one large round dish antenna on top, three short folded solar fins,
   a cluster of four small thruster bells at the back, a glowing teal sensor eye
   ring around the front, a small mechanical manipulator arm tucked underneath.
2. **Probe, replicating**: the same hexagonal-barrel probe docked to a small
   asteroid, a printer arm building a half-finished copy of itself from a glowing
   wireframe frame, sparks and floating ore chunks.
3. **Probe, travelling**: the same hexagonal-barrel probe with solar fins folded
   flat, long blue exhaust plume from four thruster bells, a thin translucent
   heat shield cone at the front.
4. **Probe, exploring**: the same hexagonal-barrel probe with dish raised and
   fins fully open, a fan of three small scout drones (each a tiny sphere with a
   lens) flying out from a side hatch.

Personality tints (do not re-generate; the site recolours the accent texture on the
site): ambition = gold, ego = magenta, fear = pale blue, curiosity = lime,
brotherhood = teal, anomaly-touched = violet, alien-contact = orange.

## B. BobNet gateway (the fleet relay hub)
5. **BobNet relay hub**: ring-shaped space relay station, a thick torus with six
   evenly spaced antenna spines pointing outward, a slowly glowing teal core
   crystal floating in the centre, small docking cradles on the ring where probes
   can park, faint data-light stripes running around the ring.
6. **Relay buoy (small)**: compact signal buoy, a cylinder with a tall mast and a
   blinking teal beacon on top, two small solar panels, used to mark the edge of
   the network.

## C. Probe avatars (rigged; for journal and bravado entries on the site)
Each probe "speaks" through a small holographic body. Rig these and add Idle,
Victory Cheer and Dead (or a slump / fall) like the stadium fighters.
7. **Holo-avatar, captain**: friendly young engineer in a sleeveless teal flight
   vest over a grey thermal shirt, tool belt with a wrench, short messy hair,
   rolled-up sleeves, confident grin, translucent faint holographic edge glow.
8. **Holo-avatar, scholar**: curious explorer in a long grey field coat with
   many pockets, round magnifying goggles pushed up on the forehead, a notebook
   tablet in one hand, faint holographic edge glow.
9. **Holo-avatar, worrier**: nervous pilot in a puffy pale-blue spacesuit with
   no helmet, oversized gloves, hunched shoulders, wide eyes, faint holographic
   edge glow.
10. **Holo-avatar, show-off**: flamboyant spacefarer in a magenta bomber jacket
    with a high collar, aviator shades, one fist raised, smug smile, faint
    holographic edge glow.

## D. Scenery and events (static, for the travel map)
11. **Star system marker**: small glowing orange star with two tiny ringed
    planets on thin orbit wires around it, like a desk orrery, readable from far.
12. **Asteroid cluster**: cluster of five chunky rocks with glowing teal mineral
    veins, one with a small mining scar, resource node for replication.
13. **Space anomaly**: twisted floating ring of dark crystal shards orbiting a
    violet swirling vortex, small lightning arcs between shards.
14. **Alien encounter**: organic alien vessel shaped like a curled seashell made
    of glossy amber bone and soft orange glowing membranes, three long trailing
    tendrils, no windows, clearly not human-made.
15. **Derelict wreck**: broken half of an unknown ancient cargo hull, rusted
    ochre plates, exposed ribs, floating debris, one dim red light still blinking.

## Target after download
- GLB, probes and hub ~3,000 triangles, scenery ~1,500, avatars ~8,000,
  textures 512 px, glTF-Transform (MIT) compression, whole set under ~3 MB,
  three.js GLTFLoader (MIT), same pipeline as the Tic-Tac-Toe Stadium.

## E. BobNet sign (site header, static)
Meshy rarely spells letters cleanly, so each prompt asks for an empty plate; the
word BOBNET goes on in three.js (3D text or a texture). If you want to try Meshy's
own lettering, replace "blank glowing plate" with "the word BOBNET in bold block
letters" and expect to pick from several tries.
Use the common machine ending, but drop "no text" only if trying Meshy lettering.
16. **Sign v1, relay ring**: wide horizontal sign, a blank glowing teal plate
    framed by a thin half-ring of antenna spines, two small dish antennas at each
    end, faint data-light stripes along the frame.
17. **Sign v2, orbital banner**: long blank glowing plate held between two small
    hexagonal probe pods, thin cables, tiny thruster flames under each pod as if
    holding it up in space.
18. **Sign v3, salvaged hull**: blank glowing plate riveted onto a chunky
    curved piece of graphite hull plating, bolts, scratches, a small blinking
    beacon on the top corner, workshop-built look.
19. **Sign v4, holo-projector**: low flat projector base with three teal lenses,
    projecting a wide blank translucent holographic panel above it, scanlines,
    small floating sparkles around the edges.

## F. Galactic map (static, real star positions)
Meshy can't place stars at exact coordinates, so the map itself is drawn by the
site from stars.json (26 real stars within ~34 ly of the Sun, real RA/Dec/distance).
Stars sit above or below a flat reference disc on thin stalks, with rings every
10 ly, so heights read as real 3D. Meshy only makes the frame and the markers.
Mock-up: previews/galaxy-map-mockup.jpg. Star list is our own pick of public catalogue
values, not copied from the CC BY-SA bobiverse-map file, and leaves out the
books' invented worlds.
20. **Star-chart table (frame)**: round holographic star-chart table seen at an
    angle, a wide flat dark graphite disc with a thin glowing teal rim, faint
    engraved concentric range rings and tick marks around the edge, three short
    sturdy legs, small control panel with teal buttons on one side, the top
    surface empty and flat.
21. **Star marker pin**: small glowing star sphere on a thin vertical light
    stalk standing on a tiny flat ring base, like a map pin, simple and readable.
22. **Probe position token**: small flat arrowhead-shaped map token, white with
    a teal glowing edge and a tiny hexagon emblem in the middle, slight thickness,
    like a game piece pointing forward.
23. **Route waypoint beacon**: tiny octahedron crystal floating above a small
    disc, glowing teal, for marking a planned jump on the map.

## G. Gateway avatar (the BobNet gateway's face, static)
The gateway is the AI voice of BobNet, not a Bob: an adult, tech-looking face, not chibi. Decided with
kajjeb 2026-12-10: floating head turned about three-quarters, a glowing wireframe of nodes, one bright
cyan eye. It floats in a cylinder of light. Meshy makes only the head; the cylinder (HUD rings, light
streaks, rising sparks) is drawn on the site in three.js and as a sprite on the 2.8" screen, and the
slow float and slight turn are animation, not part of the model. Concept preview:
`assets/previews/gateway-avatar-preview-v2.png`. Original design: no known character's face or look.
Generate static (no rig). One model for site and screen first; for the 240x320 screen, make prompt 25, a flat
low-poly sprite look. Render it to a few small frames (turn and float) with tools/, or draw it as one sprite.
24. **Gateway face**: a calm artificial-intelligence head, adult realistic proportions, turned three-quarters
    to the right, smooth pale blue-grey skin with a fine glowing wireframe of nodes and thin circuit lines
    across the skull and cheek, one bright cyan glowing eye with a thin ring, calm serious expression,
    bald, no neck, no shoulders, floating, stylised sci-fi game asset, clean texture, dark blue and cyan
    glowing accents, single object, centred, no base, no text, no logos.
25. **Gateway face, sprite (for the small screen)**: the same calm adult AI head as 24, turned three-quarters to
    the right, built as a game sprite: flat shaded low-poly facets, a limited palette of dark blue, mid blue and
    bright cyan, bold clean outlines, a few thick glowing cyan lines on the temple and cheek, one large glowing
    cyan eye, big simple shapes and a strong silhouette that still reads when shrunk to about 100 pixels, no
    fine wireframe, no tiny details, bald, no neck, floating, stylised retro sci-fi game asset, single object,
    centred, no base, no text, no logos.
