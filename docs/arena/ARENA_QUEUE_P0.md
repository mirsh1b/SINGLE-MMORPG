# Arena 1×1, P0 native state machine (not a finished playable arena)
Authority: `mmo::arena::Queue` (queue.hpp, queue.cpp, checkpoint.cpp), independent
of cameras, rendering, UI, world movement and combat implementation. Same 10 Hz
clock and `combat::Ref` / Event as M5. This patch contains no scene teleport,
match UI or simulated win. Source identity equals inventories: NPC IDs 2..2000;
five hero profiles 2^32+slot+1. A physical actor cannot occupy two open entries,
even across different player profiles or life generations.

## Adapter contract
1. At actual Arena Registry in Lipovets, U validates the actor's current living
   combat Ref, permitted world state, registration range and position.
   `enqueue({source,ref,level,{x_centi,y_centi}},tick)`. One ticket per source.
   NPCs submit the same intent from their AI; no fake background competitor.
2. Run `tick(tick,lookup,max_new=16)` after the authoritative battle step and
   death resolution. Lookup returns the current physically eligible overworld
   participant (source/ref/level/position) or nullopt. Invalid/life-replaced/
   logged-out entries are removed. A queue cancels with `cancel(source,tick)`
   or expires after 1800 ticks, with no Elo change.
3. Returned Matches are pending transfers, not battles yet. Both current actual
   actors must be atomically transferred by U into the instance's nonzero
   `FighterView.space`; store the exact previous overworld coordinates from
   lookup and keep other actors unchanged. Cancel/clear combat travel/cast/auto
   state on transfer. `confirm_start(instance,tick)` only after both succeeded;
   failure/5-second timeout creates return orders for both. U checks actual space.
4. Each M5 Battle.step: pass the committed events of that actual tick to
   `resolve(instance,tick,events)` for the relevant active duel. Only exact
   opposing source/target Ref+life Death qualifies; double KO same tick = rated
   draw. Never pass fabricated UI events. A match updates Elo once and only once.
   Neutral abort/cancel/180s no-death timeout returns both, no invented victory,
   no XP, no drops, no monetary reward. Intentional surrender penalties are
   not an approved rule, so no rating change on neutral cancellation; explicit
   surrender policy remains a separate future balance decision.
5. Poll `pending_returns()`. For each order, resolve SourceId to current actor
   identity, transfer back to actual saved position + overworld space 0.
   U verifies clear/nav; fallback to nearest deterministic safe point only if the
   original became blocked. Reset duel-only temporary effects; never teleport a
   different actor. `ack_return(instance,source)` only AFTER real return. When
   both acknowledged, match is erased, but its allocated instance ID is NEVER reused.
   A returned member can queue again while another offline member's return awaits.
6. `rating(source)`, `queued(source)`, `match_for(source)` provide authoritative
   UI state. Initial 1000 Elo, K32, deterministic integer logistic expected score.
   Oldest queue anchor; choose nearest Elo, then age and stable key.
   Rating tolerance starts 100, +25/10s until 300; both participants must tolerate
   gap. No matching filter or tiebreaker from levels or gear score (owner rule 28).
   Actual eligible participants only. No NPC simulated rank if they never queued/played.
7. Save Queue.checkpoint atomically alongside World actors/spaces, combat data and
   profile slots. Queue.restore(bytes,false) (default) safely aborts unfinished
   transfer/active on restart, preserves existing ratings and queues/pending returns.
   Resume true only if matching authoritative arena-space and M5 combat snapshot
   were restored; validate Queue.clock agrees with world clock. Pending return jobs
   survive partial ack/restart, so no stranded actor or duplicate rating.
   Before logout/profile switching, abort unfinished if not resuming and return the
   actual hero before capturing the profile. Do not copy one player's Elo to a
   different profile. No branch or external service needed.

## Proof
Compiled against M5's exact native/combat/types.hpp; two separate strict tests:
- queue_test.cpp: stable IDs, physical identity/slot guard, closest Elo, widening,
  cancel/transfer timeout/duel timeout, exact current return positions, Death-only
  result, same-tick double KO, rejection of stale/wrong life/events, rating once.
- checkpoint_test.cpp: persistent rating/queue/active/partial return, resume exact,
  safe restart abort, monotonic spaces, replay, malformed/alias/overflow rejection.
These are domain tests with explicitly injected battle event fixtures, **not**
a native Battle simulation, actual arena scene, five manual class fights or user
acceptance. U/M5 must complete those native integrations and tests.
Commands from repo root:
```
c++ -std=c++17 -Wall -Wextra -Werror -I native/arena tests/arena/queue_test.cpp native/arena/{queue,checkpoint,scorecard}.cpp -o /tmp/arena-queue-test
/tmp/arena-queue-test
c++ -std=c++17 -Wall -Wextra -Werror -I native/arena tests/arena/checkpoint_test.cpp native/arena/{queue,checkpoint,scorecard}.cpp -o /tmp/arena-save-test
/tmp/arena-save-test
```

## V2 vitality contract (approved 23.12 UTC)
Participant includes **return_hp/return_energy** captured from the authoritative
actor at matching, alongside its exact pre-duel position. Both sides start the
duel at actual max HP/energy as a neutral arena-only state. On return restore
pre-duel HP/energy (clamp against current equipment maximum), including KO and
cancellation. No free PvE healing or penalty, no PvE death rewards/respawn.
Checkpoint v2 persists these values, tests preserve exact original vitality
after partial return/restart. V1 was an isolated domain test schema, never an
actual integrated arena save; reader accepts it for migration and safely aborts
unfinished V1 (no resume without vitality; default conservative 1 HP / 0 energy).

## Live duel scoreboard

The existing 1×1 registration, Elo, neutral returns and independent World clock
are unchanged. Each active match accumulates effective `hit` and `heal` only
from the two actual Battle refs (including life ID); opponent damage and self
healing respectively. Event IDs are deduplicated and persisted. Deaths come
from the same authoritative Result that updates Elo. In 1×1 no assists are
possible. The elapsed time uses the fixed World 10 Hz clock from start to now,
then freezes at completion or cancellation. No estimated damage, healing,
fake opponents or timer-driven wins. Transfer-phase participants are not yet
in a fight. Version 3 saves include complete score states and the most recent
returned report per participant; old v1/v2 data still loads but historical
scoreboards are deliberately absent rather than displaying fabricated zeros.

During a real arena fight hold Tab for the non-pausing scoreboard; click to
select the opponent. Outside arena Tab keeps the normal target-selection role.
The final report appears after return, displays the real outcome and rating
delta, and can be reopened from the registry's "Последний бой" button.
No team mode is exposed yet.

Native regression: `python3 tools/native_tests.py tests/arena/scorecard_test.cpp tests/arena/world_test.cpp tests/arena/route_checkpoint_test.cpp`.
Godot integration: `godot --headless --path game --script res://tests/live_arena.gd`.
