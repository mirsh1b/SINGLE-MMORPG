# West / north • natural world authoring

Native owner: green north of macro row 143 and frost, through RegionWriter. No
town floorplans or building types are changed. Existing water, bridge, site
interaction points and protected fine-grid routing corridors remain intact.

* Green Valley: deterministic spatially correlated oak groves, berry understory,
  natural meadow gaps, rock and fallen-log details; modest reed/cattail groups
  near actual water (not road obstructions).
* White Ridge: white and silver spruce clusters, ice-stained slate outcrops,
  sparse tundra, occasional trail cairns and snow-dusted boulder groups.
* Pinewood (87,111) / Stone Yard (119,63) / Ice Mine (106,45): altered local
  motif probabilities only; not new interaction, inventory, mining or quests.
* Settlement center exclusion 55 fine tiles. Site interaction centers exclusion
  12 fine tiles. Placement itself uses the central-chokepoint policy in the
  shared writer. Source coordinates are stable across load order.

Region atlas: 12 original sprites, 256×192 physical pixels; 64×64 sections,
south-edge pivot (32,58), draw scale 2 nearest. Slot metadata defines collision
footprints. Snow firs and the broadleaf variant use the existing original canopy atlas as a
material master, with deterministic regional colouring. All are original game-authored code and pixels made for
SINGLE MMORPG; no internet/third-party assets, no attribution obligation.
Runtime requires no Python. Regenerate with `python3 tools/regions/west_art.py`
(Pillow authoring dependency only).
