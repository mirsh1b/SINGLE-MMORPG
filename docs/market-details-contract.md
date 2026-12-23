# Market details • landmark-scale and placement

Original production sprite atlas (240×264 px, nine optically reduced designs,
112 palette slots including alpha, no labels baked in). Draw nearest-neighbour
at 1×. Treat the anchor as a point on the south edge of a prop's footing.
Each sprite owns its entire 80×88 source cell, including breathing space; use
its individual anchor for Y sorting, especially the off-centre flagpoles.
Only the real footing blocks movement; not the tree canopy or hanging fabric.

Use a small cluster around a point of interest, not a row of all nine objects.
Near the grocer: produce under awning, handcart just off its approach and one
barrel by the wall. West gate: blue pennant and a paired lamp. Garden corner:
flowering tree beside a bench directed toward the fountain. East gate: red
pennant. The bulletin board faces the natural approach from the inn. Keep
paths from spawn to city gate at least 3–4 cells wide. Props never overwrite
an inter-city route, a shop entrance, or a retained reservation.

The baked pixel atlas is the editable art source. Runtime needs no image tools.
