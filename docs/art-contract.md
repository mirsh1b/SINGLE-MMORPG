# Original district art contract

The authoring sources are `tools/district_art.py` and the existing shared
`tools/pixel_canvas.py` (Pillow needed only by author). Run
`python tools/district_art.py` from the repository. The emitted SVG uses
integer pixel spans, is reproducible and is loaded at native texture size;
`districts.json` is the authoritative manifest. No imported artwork.

* World cells are 32×32. Draw these source regions at 2×, nearest neighbour:
  96×112 source → 192×224 world.
* An object's anchor is source (48,104) inside the rectangle, not its center.
  The corresponding world point A is the midpoint of the **south footprint
  edge** on the grid boundary. The draw rectangle starts at A−(96,208).
  Use the anchor's world y for Y-sorting.
* Footprint (cols,rows) is the solid rectangle beginning at
  A−(16*cols,32*rows), with dimensions (32*cols,32*rows).
  Choose A using the footprint's grid-aligned northwest corner plus
  (16*cols,32*rows). All listed buildings/stands are nonwalkable footprint
  rectangles; the art overhang and soft shadows aren't collision.
  Place interactive markers on the adjacent passable southern cell(s).
* Keep roads/public plazas clear. Use multiple placements for genuine
  districts; never enlarge a backdrop to fake a city's navigable area.
* Region list (x,y,w,h in native texture pixels):
  - castle_blue 0,0,96,112; 6×4
  - castle_rust 96,0,96,112; 6×4
  - guild_hall 192,0,96,112; 4×3
  - inn 288,0,96,112; 4×3
  - market_red 0,112,96,112; 3×2
  - market_blue 96,112,96,112; 3×2
  - fountain 192,112,96,112; 2×2
  - forge 288,112,96,112; 4×3

No new gameplay state or collision changes are made by this artwork package.
The world topology integration is a separate task.
