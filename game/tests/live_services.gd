extends SceneTree
var failures:=0
func ck(ok:bool,msg:String):
	if not ok:push_error(msg);failures+=1
func _initialize():call_deferred("_run")
func travel(sc,p:Vector2):
	ck(sc.sim.travel(p),"Could not plan real service route")
	for i in 2000:
		sc.sim.advance(.5,Vector2.ZERO,false)
		var a:PackedFloat32Array=sc.sim.actors()
		if Vector2(a[2],a[3]).distance_to(p)<.12 and a[5]<.01:break
	sc._refresh()
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	sc.hud._choose(0)
	var start:int=sc.sim.actors()[13]
	travel(sc,Vector2(826.5,751.5))
	for i in 250:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._refresh();sc._action(1)
	ck(sc.services.visible and sc.services.state.open and sc.services.state.station==1001,"Physical vendor not available")
	sc.services.command.emit(0,2);ck(sc.services.state.food==2 and sc.services.state.gold==start-4,"Vendor exchange failed")
	sc.services._dismiss()
	travel(sc,Vector2(860.5,755.5));ck(not sc.sim.service_status().open,"Bank should be closed before opening")
	while sc.sim.ticks()<3650:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._action(1);sc.services.command.emit(1,3)
	ck(sc.services.state.bank==3 and sc.services.state.gold==start-7,"Deposit failed")
	sc.services.command.emit(2,1);ck(sc.services.state.bank==2 and sc.services.state.gold==start-6,"Withdraw failed")
	sc.services.command.emit(2,100);ck(sc.services.state.bank==2 and sc.services.state.gold==start-6,"Invalid withdrawal changed balances")
	sc.services._dismiss()
	var tavern:Dictionary={}
	for r:Dictionary in sc.sim.interiors():
		if r.id==1:tavern=r
	travel(sc,tavern.seats[0])
	sc._action(1);sc.services.command.emit(3,1)
	ck(sc.services.state.resting,"Real seat not occupied");sc.services.command.emit(4,1);ck(not sc.services.state.resting,"Could not leave seat")
	print("LIVE SERVICES: two purchases, NPC schedule, deposit/withdraw/reject, physical sit/stand; failures=",failures)
	quit(1 if failures else 0)
