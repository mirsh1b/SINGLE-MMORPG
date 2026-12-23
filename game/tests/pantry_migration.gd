extends SceneTree
# Feed a real previous-generation on-disk bundle when --save-root is given.
var failures:=0
func ck(ok:bool,what:String):
	if not ok:push_error(what);failures+=1
func _initialize():call_deferred("_run")
func _run():
	var sc=load("res://scenes/main.tscn").instantiate();root.add_child(sc);current_scene=sc;await process_frame
	var idx:=-1
	for i in 5:
		if sc.sim.character_slots()[i].occupied:idx=i;break
	if idx<0:push_error("No saved character");quit(1);return
	sc.expedition._enter(idx);ck(sc.active,"Legacy active named character failed to load")
	if not sc.active:quit(1);return
	var bag:Dictionary=sc.sim.inventory_state();var food_ids:={}
	var qty:=0
	for itm in bag.bag:
		if itm is Dictionary and itm.name=="Еда":qty+=itm.qty;food_ids[itm.instanceId]=true
	ck(qty==2 and bag.gold==6,"Migration lost two actual portions/final balance")
	var old:Dictionary=sc.sim.snapshot()
	ck(old.version>=4,"Unmigrated outer snapshot")
	sc.expedition.return_to_gate();sc.expedition._enter(idx);bag=sc.sim.inventory_state();qty=0
	for itm in bag.bag:
		if itm is Dictionary and itm.name=="Еда":
			qty+=itm.qty;ck(food_ids.has(itm.instanceId),"Migration allocated new food IDs twice")
	ck(qty==2 and bag.gold==6,"Re-enter duplicated items or reset money")
	print("Legacy pantry: same two real portions and six gold after migration and re-entry; failures=",failures)
	quit(1 if failures else 0)
