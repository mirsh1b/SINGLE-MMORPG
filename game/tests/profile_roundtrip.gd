extends SceneTree
var fails:=0
func check(ok:bool,msg:String)->void:
	if not ok:push_error(msg);fails+=1
func _initialize():call_deferred("_run")
func travel(sc,p:Vector2):
	check(sc.sim.travel(p),"Could not plan real route")
	for n in 1800:
		sc.sim.advance(.5,Vector2.ZERO,false)
		var a:PackedFloat32Array=sc.sim.actors()
		if Vector2(a[2],a[3]).distance_to(p)<.12 and a[5]<.01:break
	sc._refresh()
func load_game(folder:String):
	var sc=load("res://scenes/main.tscn").instantiate()
	sc.save_folder_override=folder;root.add_child(sc);current_scene=sc;await process_frame
	return sc
func _run():
	var folder:=OS.get_temp_dir().path_join("single-profiles-"+str(OS.get_process_id())+"-"+str(Time.get_ticks_usec()))
	var sc=await load_game(folder)
	check(sc.expedition.gate.visible and not sc.active,"Boot opens actual world gate")
	check(not sc.sim.create_slot(0,"../",2),"Invalid display name accepted")
	for n in 5:sc.expedition._create(n,["Искра","Север","Гроза","Ёлка","Пятый"][n],[2,1,0,2,1][n])
	check(not sc.sim.create_slot(5,"Лишний",1),"Sixth slot accepted")
	check(sc.sim.character_slots().size()==5,"Wrong slot count")
	sc.expedition._enter(0);check(sc.active and sc.sim.player_name()=="Искра" and sc.sim.actors()[7]==70,"Selected mage stats")
	travel(sc,Vector2(826.5,751.5))
	for n in 60:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._refresh();sc._action(1)
	sc.services.command.emit(0,2);check(sc.services.state.food==2,"Purchase absent before save");sc.services._dismiss()
	travel(sc,Vector2(860.5,755.5))
	while sc.sim.ticks()<3700:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._refresh();sc._action(1);sc.services.command.emit(1,3)
	check(sc.services.state.bank==3,"Deposit absent");sc.services._dismiss()
	var tick:int=sc.sim.ticks()
	sc.expedition.return_to_gate()
	if not check_gate(sc):return
	sc.expedition._enter(1);check(sc.sim.player_name()=="Север" and sc.sim.actors()[7]==90 and sc.sim.actors()[13]==10,"Slot leaked first character's gold/stats")
	travel(sc,Vector2(860.5,755.5));check(sc.sim.service_status().bank==0 and sc.sim.service_status().food==0,"Private wallet leaked to slot 2")
	sc.expedition.return_to_gate();sc.expedition._enter(0)
	check(sc.sim.service_status().bank==3 and sc.sim.service_status().food==2 and sc.sim.actors()[13]==3,"Character switch failed to restore real balances")
	check(sc.expedition.save_now(),"Atomic write failed")
	var prior:Dictionary=sc.sim.snapshot()
	var bad:=prior.duplicate(true);bad.version=77
	sc.expedition.return_to_gate();sc.queue_free();await process_frame
	var re=await load_game(folder)
	check(not re.expedition.store.blocked,"Fresh process-style boot rejected saves")
	check(not re.sim.restore_snapshot(bad),"Unknown schema accepted")
	re.expedition._enter(0)
	check(re.active and re.sim.ticks()>=tick and re.sim.actors().size()==101*18,"Shared time/population reset")
	var state:Dictionary=re.sim.service_status()
	check(not state.is_empty() and state.get("bank",0)==3 and state.get("food",0)==2 and re.sim.actors()[13]==3,"Saved bank, purchases or gold lost after reload")
	check(re.sim.creatures_near(Vector2(772,724),8).size()==3,"Creatures did not persist")
	print("PROFILE LIVE ROUNDTRIP: five slots, isolated balances, shared physical world, fresh restore, no duplicate residents, failures=",fails)
	quit(1 if fails else 0)
func check_gate(sc)->bool:
	if sc.active or not sc.expedition.gate.visible:check(false,"Could not leave first slot");quit(1);return false
	return true
