# Authoritative combat overlay (Phase 2)
 
A Control child of hud.ui. No game state, targeting or attack outcomes are
implemented here. U's input owns Tab/F/1–4, Q/E remain. Clicks emit
auto_requested() and skill_requested(skill_id). update display with
present(snapshot) from the real world:
 
- player {job,level,hp,max_hp,mp,max_mp}, current target dictionary
  {name,level,hp,max_hp,kind,id,life} or {}.
- auto bool, cast {name,left_ticks} or {}, skills array of
  {id,name,detail,unlock_level,remaining_ticks,cost,enabled}, message string.
- 10 native ticks/sec; costs are integers from native authority. Four
  IDs for each class: 101–104, 201–204, 301–304. Four stable abilities per class, with actual unlock state.
  Missing rows stay disabled; no fabricated cooldowns/costs.
- set_controls_blocked(true) hides the ability bar and cast while chat/map/
  inventory is open. The foe panel stays separately visible; host may hide
  the whole overlay during a full-screen menu. There are no keyboard-focus
  traps on the ability buttons.
- 12 original 32×32 icon sprites, art only. Tooltip uses supplied catalogue
  name/description/cost, level lock, remaining cooldown. No invented health,
  hit, heal, spell success or resource debit.

Actual GUI test in Godot 4.8 uses deliberately marked fixture snapshots of
all three classes. Checks stable class IDs, target HP, disabled/ready/level
lock and cooldown, auto request without local state mutation, control block,
empty target/skill rows. This is not a recorded battle. Production main and
native snapshot integration owned and validated by U.

Run: godot --headless --path game --script res://tests/combat_overlay_test.gd
GUI capture flag -- --capture with an actual graphically rendered window.
