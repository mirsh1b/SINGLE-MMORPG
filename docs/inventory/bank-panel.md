# Bank storage UI adapter
 
Godot Control, separate from money service and ordinary 30-cell inventory.
setup(snapshot,false), apply_snapshot(snapshot), show_error(message), closed,
action_requested(action,payload). Snapshot same inventory as M1 plus actual
bank[60], bankAllowed (also accepts bank_allowed), revision/gold/bankBalance.
Bank 2×30 pages. All 60 bank cells retain absolute 0–59 indices; no implicit
reordering or hidden equip/trade. Uses original item icons/detail; no actual
money or item mutation by UI. Access false allows viewing a supplied
snapshot, disables transfer buttons and drag.
 
Action bank_deposit / bank_withdraw with instanceId, fromSlot/toSlot int,
fromZone/toZone bag or bank, qty and expectedRevision. Quick transfer selects
first actual empty address; drag to the other grid permits native merge.
Quantity selector permits partial transfer; drag sends full stack. Native
rule validates banker station/open/proximity/combat, merges compatible
stacks, rejects full destination and preserves unique IDs. UI does not
simulate these outcomes. Real Godot headless and graphical drag checks,
including second-page absolute index and disabled access. Proof screenshot
uses explicitly labelled fixture, not actual transfer.
