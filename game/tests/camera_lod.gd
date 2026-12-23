extends SceneTree
func _initialize()->void:call_deferred("_run")
func check(ok:bool,msg:String)->bool:
	if not ok:
		push_error(msg);quit(1)
	return ok
func press(sc,code:int):
	var e:=InputEventKey.new();e.keycode=code;e.physical_keycode=code;e.pressed=true
	sc._unhandled_input(e)
	await process_frame
func snap(name:String):
	if "--capture" not in OS.get_cmdline_user_args():return
	await create_timer(.8).timeout;await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png("res://../build/"+name+".png")
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	sc.hud._choose(0)
	var first:PackedFloat32Array=sc.sim.actors();var tick:int=sc.sim.ticks()
	await press(sc,KEY_Z);sc._process(.05)
	if not check(sc.view.tactical and sc.view.avatars[1].tactical and not sc.view.captions.visible,"Tactical toggle failed"):return
	await snap("SINGLE-Tactical")
	for step in 20:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._refresh();var now:PackedFloat32Array=sc.sim.actors()
	if not check(now.size()==first.size() and sc.sim.ticks()>tick+90,"Zoom changed simulation"):return
	for i in range(0,now.size(),18):
		if not check(now[i]==first[i],"Lost identity across zoom"):return
	await press(sc,KEY_M)
	if not check(sc.hud.wants_map(),"M did not open atlas from tactical view"):return
	sc.hud._toggle_map()
	await press(sc,KEY_Z);sc._process(.05)
	if not check(not sc.view.tactical and not sc.view.avatars[1].tactical and sc.view.captions.visible,"Near sprite restore failed"):return
	print("LOD PASS: near, tactical, atlas, return; identities and offcamera simulation continuous")
	quit()
