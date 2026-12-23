extends SceneTree
# Real main-scene entry. With --capture this renders actual viewport pixels.
func _initialize():
	call_deferred("_run")

func _require(condition:bool, message:String) -> bool:
	if not condition:
		push_error(message)
		quit(1)
	return condition

func _capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():
		im.save_png(path)
	else:
		push_error("No rendered image")

func _run():
	var sc = load("res://scenes/main.tscn").instantiate()
	root.add_child(sc)
	current_scene=sc
	await process_frame
	if not _require(sc.sim.actors().size()==101*18,"native one-player + 100 actors missing"): return
	if not _require(sc.sim.landmarks().size()==15,"continent landmarks missing"): return
	var capture:= "--capture" in OS.get_cmdline_user_args()
	if capture:
		await _capture("res://../build/single-class.png")
	sc.hud._choose(0)
	if not _require(sc.sim.fine_terrain().size()==2304*1536 and sc.sim.buildings().size()>150,"native world geometry missing"):return
	if not _require(sc.active,"class UI didn't start simulation"):return
	# Delay normal frames to let the world run and capture the playable start.
	if capture:
		await create_timer(.8).timeout
		await _capture("res://../build/single-play.png")
		sc.hud._toggle_map()
		await create_timer(.2).timeout
		await _capture("res://../build/single-map.png")
		sc.hud._toggle_map()
	# Exercise map path via normal UI signal, then advance exact native time through main.
	sc.hud._toggle_map()
	sc.hud.path_chosen.emit(Vector2(1452.5,772.5))
	for i in 1000:
		sc.sim.advance(.2,Vector2.ZERO,false)
	sc._refresh()
	var p:PackedFloat32Array = sc.sim.actors()
	if not _require(Vector2(p[2],p[3]).distance_to(Vector2(1452.5,772.5))<.25,"bridge movement failed"):return
	sc.view.update_chunks(Vector2(p[2],p[3])*32)
	if not _require(sc.sim.ticks()>=360,"fixed tick did not advance"):return
	if not _require(sc.view.chunks.size()>0 and sc.view.chunks.size()<=25,"chunk bounds invalid"):return
	# Individual NPCs independently updated even with camera far away.
	var acted:=0
	for i in range(18,p.size(),18):
		if p[i+16]>0:acted+=1
	if not _require(acted>0,"NPCs were frozen off-screen"):return
	print("MAIN SMOKE: 101 actors, 15 places, bridge crossed, ticks=",sc.sim.ticks()," autonomous action actors=",acted)
	quit()
