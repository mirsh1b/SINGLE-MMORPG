# Arena registry – Lipovets native facility 3
24x18 fine cells, NW (879,747), two real southern door cells (890,764) and (891,764).
Original RGB pixel floor 384x288, scale 2 and origin top-left. Blue and red marked waiting wings, neutral official registration corridor, low stone boundaries and brass accents.
Thirty independently reachable waiting positions. Counter footprint (10,5,5,1), clerk (12,4), customer arrival (12,6); world centers (891.5,751.5), (891.5,753.5).
The registration room is not a combat arena, and no duel, match queue or teleport is claimed working. Geometry and furnishings are production data for upcoming interactions; no counterfeit UI.
Verified geometry against authoring.hpp: both doors reach all 30 unique spots and employee/customer; all 10 furnishings non-overlapping, both central lanes remain walkable to customer.
Regenerate floor with shared `python3 tests/facilities/m2_floor_art.py arena game/art/facilities/arena_floor.png`.
Verify: `c++ -std=c++17 -I native/facilities tests/facilities/m2_room_check.cpp native/facilities/arena.cpp -o /tmp/arena-check && /tmp/arena-check`.

Original registrar-specific atlas: `arena_items.png`, 336x128, grid 3x2, 112x64, common pivot (56,58), draw scale 2, native enum order bar (5x1 registration counter), fireplace (2x2 trophy pedestal), table (2x1 writing desk), wardrobe (3x2 document archive), cask (2x1 chest), bench (2x1 waiting bench). Each sprite has an individually alpha-transparent background and remains within the native furniture's width at the shared base anchor. No stretch of a tavern texture. Generator in tests/facilities/arena_items_art.py, import validates 6/6 cell bounds and deterministic SHA.
