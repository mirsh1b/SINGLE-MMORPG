extends SceneTree
# Run twice with identical --save-root and separate processes: --phase=write, then --phase=read.
func _initialize():call_deferred("_run")
func fail(msg:String):
	push_error(msg);quit(1)
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	if "--phase=write" in OS.get_cmdline_user_args():
		sc.expedition._create(3,"Северный Лис",1);sc.expedition._enter(3)
		if not sc.active or not sc.sim.travel(Vector2(826.5,751.5)):fail("Cannot start or walk");return
		for i in 200:sc.sim.advance(.5,Vector2.ZERO,false)
		sc._refresh();sc._action(1)
		if not sc.services.visible or not sc.services.state.open:fail("Cannot reach staffed tavern");return
		sc.services.command.emit(0,2)
		if sc.services.state.food!=2 or not sc.expedition.save_now():fail("Could not save paid food");return
		print("PROCESS A: saved purchased inventory, named character and world ticks at ",sc.expedition.store.directory)
	else:
		var rows:Array=sc.sim.character_slots()
		if sc.expedition.store.blocked or not rows[3].occupied or rows[3].name!="Северный Лис":fail("Missing slot on a clean boot");return
		sc.expedition._enter(3);var state:Dictionary=sc.sim.service_status()
		if not sc.active or sc.sim.ticks()<990 or state.get("food",0)!=2 or sc.sim.actors()[13]!=6 or sc.sim.actors().size()!=101*18:
			fail("Reset inventory, schedule, funds or population on new process");return
		print("PROCESS B: named slot and shared world reopened; exact food=2, gold=6; population=101")
	quit()
