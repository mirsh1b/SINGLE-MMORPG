# West surface pass • high contrast noise and macro seams

Original seamless 1024×512 RGB bitmap, two 512×512 periodic source slots.
One source rect per fine terrain tile: `Rect2(slot*512+(x%32)*16,(y%32)*16,16,16)`.
Nearest at 2×. Slot 0 covers both grass and forest ground so the visually hard
8×8 macro forest squares disappear (terrain semantics and navigation stay
unchanged). Slot 1 covers snow. In `ground_chunk.gd` check this branch after
water/bridge but before COURT/district ground:
```gdscript
elif b == 0 and y < 143*8 and t in [0,1,9,10]:
    draw_texture_rect_region(WEST_GROUND,r,Rect2((x%32)*16,(y%32)*16,16,16))
elif b == 1 and t in [4,9,10]:
    draw_texture_rect_region(WEST_GROUND,r,Rect2(512+(x%32)*16,(y%32)*16,16,16))
```
For original north pine/boulder slots currently displaying green trees and tan
rocks use the existing regional WEST atlas: t9 → slot 0 or 1 at scale 2;
t10 → slot 2 scale ~1.15 (single-cell legacy collision, not a new footprint).
Anchor 32,58. Do not add or delete physical objects for this visual fix.

Authoring only: `python3 tools/regions/west_ground_art.py` (Pillow + NumPy).
No downloaded assets or runtime dependency.
