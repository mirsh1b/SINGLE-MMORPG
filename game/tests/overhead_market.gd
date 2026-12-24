extends SceneTree
# A normal profile and route through the actual entrance, including the stop
# and the staffed counter. Never teleport a character or assume the shop is open.
func _initialize()->void:
	call_deferred("_run")

func walk(sc,goal:Vector2)->bool:
	if not sc.sim.travel(goal):return false
	for i in 180:
		sc.sim.advance(.5,Vector2.ZERO,false)
		var data:PackedFloat32Array=sc.sim.actors()
		if Vector2(data[2],data[3]).distance_to(goal)<.25:
			sc._refresh()
			return true
	return false

func _run()->void:
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc)
	current_scene=sc
	await process_frame
	sc.set_process(false)
	sc.expedition._create(0,"Яромир",0)
	sc.expedition._enter(0)
	sc.social.update(0)
	var room:Dictionary={}
	for r in sc.rooms:
		if r.type==1:room=r
	if room.is_empty() or not walk(sc,room.stop):
		push_error("Market approach failed")
		quit(1)
		return
	for i in 100:
		sc.view.avatars[1]._process(.03)
		sc._process(.03)
	await process_frame
	var cut=sc.view.room_visuals.get(room.id)
	if not cut or not cut.inside or not cut.floor_art.visible or sc.room_id!=room.id:
		push_error("Physical market missing")
		quit(1)
		return
	var counters:={}
	for prop in cut.furnishings:
		if prop.texture==cut.COUNTERS:counters[prop.region_rect.position.y]=true
	var visible_area:=Rect2(Vector2.ZERO,root.get_visible_rect().size)
	sc.camera.force_update_scroll()
	if counters.size()!=7 or not visible_area.encloses(root.get_canvas_transform()*cut.bounds):
		push_error("Market stalls or camera framing")
		quit(1)
		return
	if "--capture" in OS.get_cmdline_user_args():
		await create_timer(3.3).timeout
		await RenderingServer.frame_post_draw
		root.get_texture().get_image().save_png("res://../build/market-entry.png")
	if not walk(sc,Vector2(room.x+12.5,room.y+4.5)) or not walk(sc,room.door+Vector2.DOWN):
		push_error("Counter or return through door failed")
		quit(1)
		return
	print("MARKET VIEW PASS: seven counters, full view, counter access and exit")
	quit(0 if sc.room_id==0 else 1)
