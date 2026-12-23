extends SceneTree
# Main-scene integration check. Atlas coordinates are round-tripped across the
# whole native grid; real pointer clicks select but never silently start a walk.
const Chart=preload("res://scripts/cartography.gd")
var failures:=0
var picked:=Vector2.INF
var submitted:=Vector2.INF
func check(ok:bool,what:String)->void:
	if not ok:
		push_error(what);failures+=1
func _initialize()->void:
	call_deferred("_run")
func click(panel:Control,pos:Vector2):
	for pressed in [true,false]:
		var e:=InputEventMouseButton.new()
		e.pressed=pressed;e.button_index=MOUSE_BUTTON_LEFT;e.position=pos
		panel._gui_input(e)
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc)
	current_scene=sc
	await process_frame
	sc.hud._choose(0)
	sc.hud._toggle_map()
	var panel=sc.hud.map_large
	var points:=0
	for x in range(0,289,3):
		for y in range(0,193,3):
			var source:=Vector2(x,y)
			var art:Vector2=panel.chart.project(source)
			var back:Vector2=panel.chart.unproject(art)
			check(back.is_finite() and source.distance_to(back)<0.008,"bad frame: %s vs %s"%[source,back])
			points+=1
	check(panel.visible and sc.active,"Actual class choice / map open")
	panel.destination_selected.connect(func(goal):picked=goal)
	panel.travel_requested.connect(func(goal):submitted=goal)
	var native_places:Array=sc.sim.landmarks()
	var town:Vector2=native_places[6].position
	click(panel,panel.world_to_screen(town))
	check(picked.distance_to(town)<0.01 and not submitted.is_finite(),"One click selected town without walking")
	panel._action("route")
	check(submitted.distance_to(town)<0.01,"Confirmed target emitted through game UI")
	sc.hud._toggle_map()
	panel.choose_view(true)
	check(panel.regional and panel.zoom>2.0,"Regional view zooms on player")
	panel.choose_view(false)
	check(not panel.regional and panel.zoom==1.0,"World view reset")
	var center:=Vector2(420,300)
	var before:Vector2=panel.screen_point(center)
	panel._zoom_at(1.70,center)
	check(panel.screen_point(center).distance_to(before)<.05,"Wheel zoom anchors under cursor")
	panel.choose_view(false)
	# Scale ×8 must project the same geographic point and return fine tiles.
	var marker:Vector2=panel.world_to_screen(town)
	var original_scale:float=panel.world_scale
	panel.world_scale=original_scale*8
	check(panel.world_to_screen(town*8).distance_to(marker)<.001,"Scaled physical coordinates")
	panel.world_scale=original_scale
	print("MAP CONTROLS: ",points," geographic round trips; main scene class/POI/route/tabs/zoom/scale; failures=",failures)
	quit(1 if failures>0 else 0)
