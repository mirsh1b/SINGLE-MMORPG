# Bank furnishings • always-open interior

Original 336×128 atlas, 6 sprites, 112×64 source cells, index order exactly
matching existing native enum bar,fireplace,table,wardrobe,cask,bench.
South-foot pivot (56,58), draw scale 2, nearest filter. Physical collision
and positions solely M2 native room ownership.

| Enum | Actual art | Physical cells |
|---|---|---|
| bar | 5-cell low cashier counter with gold ledger trays and side grilles | 5×1 |
| fireplace | large steel deposit safe | 2×2 |
| table | clerk desk, ledger and ink | 2×1 |
| wardrobe | vault face, locks, wheel | 3×2 |
| cask | reinforced wood deposit chest with lock | 2×1 |
| bench | polished walnut bench, burgundy pad | 2×1 |

The counter middle remains low and visible for interaction; side grille holes
are transparent. No roof or facade obscures the room. No gameplay or bank
balances introduced by art. Original pixel renderer and palette; no third
party assets or dependencies at runtime.
