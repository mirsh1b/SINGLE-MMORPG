# Spatial combat — native geometry slice

Status: independent deterministic native selection tested. Do not claim a live
ability or Godot preview until the shared Battle/WorldBridge integration and
normal game entry have passed. No costs, rewards, abilities, PvP consent or
timers are owned by this module.

## Geometry

- Native positions use centi-tiles and fixed Battle ticks. A circle locks the
  selected target's position (or caster for range=0); cone and flat-ended
  corridor lock origin + direction. One hundred fine tiles is the bounded
  maximum forward extent/radius; tighter existing ability ranges still apply.
- Cone slope is tan(half angle) in basis points. Corridor radius is half-width.
  Boundaries are inclusive. Exact integer dot/cross tests avoid floating point
  ambiguity and nonportable 128-bit arithmetic.
- On impact, the real source must still be alive, in the same space and
  incarnation. Directional casts require the stationary original origin.
  Targeted circles can complete only while their locked aim remains in cast
  range and visible. A target that moved out is not followed; a new eligible
  arrival may be hit.
- Select only living targets in the same instance and allowed by existing
  Rules. Circle victims need LOS both from caster and from the locked center;
  real walls cannot be bypassed via a circle. Party-area mode restricts support
  to the caster and actual declared party. Sort distance to shape pivot then
  Ref, deduplicate, apply max_targets. Geometry never changes HP, MP or death.
- Pass existing spatial-query candidates from footprint(); never scan every
  resident per cast. No dependency on camera, actors' Node2Ds or rendering.

## Integration checklist (lead owns shared resolver)

1. Include spatial_record.hpp in types.hpp; append spatial_shape (default
   Shape::none), spatial_slope_bp to AbilityDef and FixedAim fixed_aim to
   Pending. Existing aggregate initializers and legacy behavior stay intact.
2. Build spatial::Pattern from opted-in ability's target, range, radius,
   slope and max_targets. In valid_ability reject geometry on unsupported
   modes or invalid pattern. Do not replace targeted/autoattack behavior.
3. At Battle::process_request after existing state/permission/range checks
   but BEFORE spending resource, lock the selected actual target via
   spatial::lock. If accepted, freeze its geometry on Pending. For an
   area cast use source Ref as pending lifetime anchor after recording
   real selected target in cast_start: target may die or depart during
   windup without erasing a physically locked area. Cancel, moving-cast,
   stun, interruption, source death and space transfer remain Battle rules.
4. At resolve_impacts use spatial::expand(fixed_aim,d.target,source,finish)
   and footprint(). Copy source FighterView ONLY as a position/space query
   center for Frame::nearby. Pass candidates to spatial::resolve; emit each
   accepted target through the unchanged make()/batched impact path. Empty
   successful selection is a legitimate missed area. Failed revalidation
   cancels; no second cost or cooldown. Pending consumed by normal Battle.
5. Version Battle checkpoint and serialize optional FixedAim (shape,
   range/radius/slope/cap, space, origin/aim, start tick). Check inactive data
   is empty; reject invalid geometry, mismatched source space, invalid timing
   and ability/shape mismatch before replacing Battle atomically. Do not
   regenerate an old cast's missing target position from load-time state.
6. Start with one real existing ability, e.g. frost troll 1050's existing
   targeted circle (600 range/150 radius/6 targets), preserving stats and
   skill ID. Other shapes can opt in separately, with actual authored attacks
   and balancing. AI should dodge the frozen geometry, not current target.
7. For Godot, expose active fixed_aim geometry based on authoritative native
   state (space, source key, start/finish tick, centi-tiles, shape/extent).
   Draw the actual shape; don't update its aim with target sprite position.
   Actual center stays fixed after reload; cancelled or consumed casts vanish.
   Do not use the visual result to calculate native damage.
8. Add native Battle integration tests and a live Godot normal-entry check:
   target moves out before impact (no hit), stays (exact one hit), newcomer in
   shape hit if permitted, real obstruction/space transfer safe, midwindup
   restore exact origin/aim/finish and same tick outcome, cancellation removes
   overlay. Existing targeted combat and NPC cycles must remain unchanged.
   Add spatial.cpp to explicit test script build lists (SConstruct already
   globs native/combat/*.cpp).

## Independent verification

Linux g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror:

- native/combat/spatial.cpp + native/arena/geometry.cpp +
  tests/combat/spatial_test.cpp: exact shapes, moving targets, same-space,
  stale identity, permission, actual arena pillars, 20,000 geometry oracle
  checks, 1,999 candidates in 100 deterministic permutation replays.
- native/combat/spatial.cpp + native/core/{terrain,detail,macro_nav,navigation,
  interior,city_navigation,interior_navigation,bridgehead,starter_villages,
  sight}.cpp + native/facilities/*.cpp + native/regions/*.cpp +
  tests/combat/spatial_overworld_test.cpp: 28 real open-door hits, 276
  real solid-wall rejections in both directions. Permissive fixture isolates
  LOS; live WorldRules remains responsible for protected-city consent.
- spatial_test with address/undefined behavior sanitizers passed with
  ASAN_OPTIONS=detect_leaks=0 (environment ptrace blocks LeakSanitizer).

Not tested: graphical entry, actual Battle integration, Windows. No release.

## Integration candidate (isolated branch, not main)

Native Battle now opts existing frost troll skill 1050 into fixed circle, with
unchanged ability stats. Pending stores frozen coordinates; V2 checkpoint
validates active geometry, rejects inconsistent shape/tick/space, and can read
V1 saves except an in-flight newly opted-in cast whose original aim is unknown.
Native tests on this candidate:
- actual skill 1050 damage/stay/dodge/new arrival, old aim retirement, no
  cross-space/denied/blocked damage, one impact, V2 roundtrip/corruption;
- directional cones/corridors in shared Battle fixtures;
- same frozen shape drives ordinary NPC dodge movement-goal selection;
- existing resolver test: 500 PvE + 500 arena scenarios, exact reverse runs,
  52,647 primary ticks;
- existing AI test: 1,000 x 2 repeat, identical digest, 878 wins, 118 physical
  escapes, 4 mob returns, zero timeout. The old script did not link the fixed
  resident catalogue; the direct strict command included residents.cpp.

This is not yet a graphical normal-entry or Windows acceptance result.
