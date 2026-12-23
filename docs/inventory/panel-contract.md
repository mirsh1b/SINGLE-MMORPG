# Inventory / equipment UI adapter (Phase 2)
 
Godot 4.8 non-authoritative view. The complete visual design has thirty
fixed bag cells (6×5), seven real equip addresses (main_hand, off_hand,
head, body, legs, boots, accessory), one character portrait, category filters,
quality/grade borders, tooltip, comparison, actual money and bank balance.
No MVP weight/durability limit is invented; optional values are shown only
if the real snapshot supplies them. The icon atlas contains 24 original
32×32 pixel shapes with no baked rarity. Runtime art is original.

Use on a CanvasLayer with setup(snapshot,false), then apply_snapshot(snapshot)
after successful or failed native action as appropriate. Input I/Escape/close
emits closed; host shows/hides and ensures gameplay keys are not also processed.
The snapshot comes from M1/U C++ bridge:
 
- bag: Array[30] of Dictionary or null; equipped: Dictionary keyed by
  seven equip addresses.
- integer revision, gold, bankBalance; optional character dictionary
  {name,job,level}, optional characterStats dictionary. No fabricated items.
- item: instanceId, definitionId, qty, name, kind, quality 0..3, grade 1..6,
  requiredClass -1/0/1/2, requiredLevel, equipSlot, stats, affixes, icon.
- action_requested(action,payload): move/equip/unequip/split/use, with
  instanceId, fromSlot, toSlot, fromZone, toZone, qty, expectedRevision. Bag
  slot uses integer index; equipped slot string. Zone bag/equipped. U bridge
  adds authoritative sequence if needed. No optimistic item or gold mutation.
- move uses full stack qty; equip/unequip/use one; split dialog between 1 and
  qty-1 to a free bag cell and rejects changed revision. Quick right/double
  click triggers context-specific action; closed/dropped items are not added
  to local state. UI filters only dim unrelated entries; ownership remains.
- Tooltip compares total displayed stats including up to two affixes. Class
  and level requirements highlighted if not met; backend validates.

Validation: real Godot headless and OpenGL graphical tests; 37 cells, display
fixture only, all 5 request categories, real Control drag with injected mouse
press/motion/release, no local mutation, revision propagated, split amount and
visual filter. Native screenshots use setup(...,true) visibly labelled
"ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ". Not a confirmed production save or combat.

Run: godot --headless --path game --script res://tests/inventory_ui_test.gd
(append -- --capture with real video renderer for GUI drag and captures).
