# Original vegetation and district ground extension

Run `python tools/vegetation_art.py` and `python tools/district_ground_art.py`.
Both use the project's preexisting authoring helper `pixel_canvas.py`; only
the two named generated SVG + JSON pairs should be bundled in the game.

## Vegetation

Native 48×64 source sprites at scale 2 draw 96×128 in the world. The anchor
(24,56) is exactly the south-footprint midpoint, offset (-48,-112) at scale 2.
Trees have a 1×1 cell blocked trunk footprint: if the solid cell's northwestern
corner is (i*32,j*32), anchor is ((i+.5)*32,(j+1)*32). Y-sort at the anchor.
The canopy deliberately extends above/sideways and does not create collision.
Shrubs and flowers have zero solid footprint: align to the same decorative
cell/anchor, don't create an obstacle wherever a flower is drawn.

Rows 0–1, columns 0–5, each source 48×64; exact order in `vegetation.json`:
tall pine, blue pine, young pine, oak, birch, maple, blossom, shrub, flowering
shrub, dry shrub, flowers. The unused last cell is transparent.

Prefer dense but varied woodland (e.g. varied distances, the conifer and young
pine silhouettes and nearby undergrowth) with a genuine connected network
of clear 2–3+ cell paths; don't fill every free cell uniformly. Place sparse
flower patches alongside roads rather than on every sidewalk. Dense forest
objects are presentation only, all blocked trunk cells must agree with the
native topology. The bright canopies must not overwrite character nameplates.

## Ground

Atlas 112×128; source 16×16, game 32×32. Seven columns, eight seeded variants
per column (all texture regions explicit in `district_ground.json`):
stone street, worn stone plaza, gravel, clear water, oak bridge, meadow,
forest floor. Choose a deterministic variant (0–7) from the world cell,
but never choose a ground material based on random variant. Use stone on
actual plaza/city tiles; water and bridge remain their separate collision types.
Stone courses and oaken plank seams continue from tile to tile.
All variants use near-identical base shades to avoid checkerboard artifacts.

This does not replace the original terrain atlas or alter the native map.
