# Bank – Lipovets native facility 2
24x18 fine cells, NW (848,747), two real southern door cells (859,764) and (860,764).
Source floor is original RGB pixel art, exactly 384x288, scale 2 and origin top-left.
Two wings with 15 individually reachable queue medallions each, central twin lanes.
Counter footprint (10,7,5,1), employee (12,6) / banker Actor 3 Rune, customer arrival (12,8), world centers (860.5,753.5) and (860.5,755.5).
Six native furniture enum types, footprints match the agreed individual atlas authored by M4 (not shipped in this package).
No chairs in standing queue spots. No baked-in blocking props. No new economy/UI rules; the native ledger by M1 and shared bridge by U are authoritative.
Verified against the actual authoring.hpp: no collisions between the 10 props; 30/30 unique spots reachable from either doorway and staff can exit; center path has two uninterrupted lanes to the customer.
The test is a geometry proof, not a Godot visual acceptance test or a bank transaction test.
Regenerate the original floor: `python3 tests/facilities/m2_floor_art.py bank game/art/facilities/bank_floor.png`.
Verify native geometry: `c++ -std=c++17 -I native/facilities -DTEST_BANK tests/facilities/m2_room_check.cpp native/facilities/bank.cpp -o /tmp/bank-check && /tmp/bank-check`.
