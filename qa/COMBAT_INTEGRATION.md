# Combat integration QA

Base initially measured: `5c693625c2471b9360de1bd386c03defce29c9f7` (M046), Godot 4.8 official, GCC 14.2.0 on Linux x86_64. This is native/automated verification, not physical Windows FPS or manual player playthrough evidence.

## New gates (no production source changes)

- `tests/combat/shared_authority_qa_test.cpp`: real class catalogue. Mirror player/NPC commands with identical stats; reverse entity order; first payload wins on same-serial retries before and after checkpoint; compare event traces and vitals, denial/no resource/no LOS/wrong space/out of range/class unlock/equipment policy, and late LOS cancellation. Run executable with `--require-fourth` for full four-class/five-skill integration.
- `tests/combat/production_replay_qa_test.cpp`: 1999 residents + one controlled character + 633 creatures. 1000 real ticks; unique typed death events; real activity independent of display; numeric/physical invariants; checkpoint during real pending casts; corrupt restore rejected; 30 exact continued ticks across all stores and events. Reports fixed-tick latency separately from the design target. `--loot-only` runs physical targeting, actual XP credit, corpse pickup/range and no duplicate item on retry after current save without the large stress.
- `tests/combat/gear_skill_balance_qa_test.cpp`: equal-level actual legal ledger equipment/Actor stats/Battle, same deterministic offensive policy across class matchup matrix. A separate weaker ranger vs better-equipped mage uses cast timing and interrupt, not hidden stat bonuses. Defined controlled fixture, not a population-wide PvP balance estimate.
- `game/tests/combat_legacy_qa.gd`: optional synthetic cross-build compatibility check (not a release gate under current owner direction). Capture from the baseline before changes; never overwrite or use a real user's save. Fixture kept in `build/`, not checked in.

Commands (from checkout):

```sh
python3 tools/native_tests.py -j 2 tests/combat/shared_authority_qa_test.cpp tests/combat/gear_skill_balance_qa_test.cpp tests/combat/production_replay_qa_test.cpp
build/native-tests/tests_combat_shared_authority_qa_test.test --require-fourth
JOBS=2 sh tools/native_sdk.sh
godot --headless --path game --editor --import --quit
mkdir -p build/qa-entry-new # use an EMPTY unique folder; never an actual player profile
godot --headless --path game -- --verify-install --save-root "$PWD/build/qa-entry-new"
```

## Baseline measurements and pre-existing failures

On 5c693625, independent class catalogue, resolver (500 PvE +500 arena-space fixtures), 1000 paired AI fights, AI checkpoints, adaptive respawn policy + actual World respawn, 500 paired real PvE fights, 15 automated native class cases, 500 paired real arena matches, loot/bank/market, and 8/100 legacy layout migration passed. Native paired World PvE had zero physical loot claims; the new physical claim gate closes that coverage hole with real seed 56 and exactly one claim/receipt after restore.

New baseline gates: 60 mirrored scenarios (3 classes), 9/9 better-geared victories across the 3x3 equal-policy L25 fixture, and weak ranger GS44 vs upgraded mage GS89 won 5/5 tested levels with one timed interrupt per matchup after losing each same-policy matchup. The production replay gate passed 1000 ticks +30 exact resumed ticks, 50 pending casts at the save, 8202 positive hits /10591 casts /858 creature deaths /976 NPC attackers across the run including resume. Two measurements on the shared Linux host: p95 33.42ms (existing stress) and 25.54ms (new QA gate); both miss the provisional 4ms design target. These aren't isolated hardware measurements or render FPS. Normal headless main-entry `--verify-install` produced `passed:true`, 1999 NPCs, 633 creatures, 21 landmarks, tick 30. No Windows run performed by this QA branch.

Do not label the full legacy suite green: before edits `core_test.cpp:56` targeted a level-10 forest at level 1 and expected deprecated goods; actual level-1 quarry plus canonical materials/XP passed in a diagnostic-only copy. `world_encounter_test.cpp:60` omitted Arena/Market restore; full current restore order passed 150 continued ticks. `shared_checkpoint_test.cpp:100` omitted items/arena/market and diverged at tick 2801, NPC4 merchant `actions` 4 vs 5. Full stores fixed that diagnostic for 2000 continued ticks; the old shift assertion later expects station 0 although both uninterrupted/restored report station 1003 and shared state is identical. These diagnostics are not production fixes or hidden skips. Re-evaluate on current main before classifying new failures.

## Candidate integration

1. Fetch actual main, record base SHA and all feature SHAs; never reset or force-push main. Create dedicated integration branch. Respect each module owner's conflict boundaries; reconcile changes instead of choosing ours/theirs wholesale.
2. New class: confirm old skill IDs unchanged, job 3 valid through native categories/ledger/equipment/bridge, five real skills/labels including defensive fifths and correct level gates; rerun shared authority with `--require-fourth`. Compare actual equipment both classes and timing fixtures; report concrete outcomes, not inferred balancing percentages.
3. Spatial cast: cast begin/impact same native aim, shape/origin/space/tick; each actual target once, new target in area may be eligible, exit shape or cover/other space denies hit. Replay midwindup retains aim/tick, no duplicate impact; require live use of authored shape, not independent geometry-only tests.
4. Tactical NPC: movement and decisions remain visible/offscreen equal; new attributes affect choices only, never raw damage/XP/rating. Ensure external M047 movement changes preserved and deterministic checkpoints maintained.
5. Boss: actual phase threshold, ability IDs, aim/radius matches authoritative cast on camera entry and mid-cast load, unique death/loot; no stale telegraph or arbitrary timestamps.
6. Arena: actual reception/1v1 queue, Elo only, same rules, cross-space deny, actual damage/heal/death/time scoreboard, Tab appropriateness, exact reward/return/reload. No team queue claims until implemented.
7. Full native and current Godot main entry, live controls (click/Tab, bars, FX), QA gates and production-count tick measurements. Record exact candidate commit, failed commands and scope not tested. If no real Windows export run, report that plainly; headless only is not manual Gate B.
