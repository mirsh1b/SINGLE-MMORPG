extends SceneTree
# Exercise the same keyboard and pointer events as a player. This test is run
# with a graphical Godot driver: button rectangles come from the rendered UI.
var failures:=0
func check(ok:bool,what:String)->bool:
	if not ok:
		push_error(what);failures+=1
	return ok
func _initialize()->void:
	call_deferred("_run")
func key(code:int):
	for pressed in [true,false]:
		var e:=InputEventKey.new();e.keycode=code;e.physical_keycode=code;e.pressed=pressed
		root.push_input(e,true)
	await process_frame
func click(pos:Vector2):
	var motion:=InputEventMouseMotion.new();motion.position=pos;motion.global_position=pos
	root.push_input(motion,true)
	for pressed in [true,false]:
		var e:=InputEventMouseButton.new()
		e.pressed=pressed;e.button_index=MOUSE_BUTTON_LEFT;e.position=pos;e.global_position=pos
		e.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
		root.push_input(e,true)
	await process_frame
func frame():
	await process_frame
	await RenderingServer.frame_post_draw
func snap(name:String):
	if "--capture" in OS.get_cmdline_user_args():
		await frame()
		var img:=root.get_texture().get_image()
		check(img!=null and not img.is_empty(),name)
		if img:check(img.save_png("res://../build/"+name+".png")==OK,"Save "+name)
func walk(sc,town:Dictionary)->int:
	var panel=sc.hud.map_large
	var place:Vector2=town.position
	await key(KEY_M);await frame()
	if not check(sc.hud.wants_map(),"M opened world map"):return -1
	await click(panel.world_to_screen(place));await frame()
	if not check(panel.selected.distance_to(place)<.01 and panel.route.size()>=2 and sc.hud.wants_map(),"Pick generated real preview; no premature walk"):return -1
	if town.region==2:await snap("single-native-route")
	await click(panel.buttons.route.get_center())
	if not check(not sc.hud.wants_map(),"Route confirmation closed map"):return -1
	var tick0:int=sc.sim.ticks()
	var pos:=Vector2.ZERO
	for i in 1600:
		sc.sim.advance(.2,Vector2.ZERO,false)
		var data:PackedFloat32Array=sc.sim.actors()
		pos=Vector2(data[2],data[3])
		if pos.distance_to(place)<.25:break
	sc._refresh()
	check(pos.distance_to(place)<.25,"Native arrival at "+str(town.name))
	return sc.sim.ticks()-tick0
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	sc.save_folder_override=OS.get_temp_dir().path_join("single-map-test-"+str(OS.get_process_id())+"-"+str(Time.get_ticks_usec()))
	root.add_child(sc);current_scene=sc;await frame()
	var gate=sc.expedition.gate
	var enter_world:Button=null
	for b in gate.find_children("*","Button",true,false):
		if b.text.begins_with("ВЫБРАТЬ МИР"):enter_world=b;break
	if not check(enter_world!=null,"Local world card exists"):quit(1);return
	await click(enter_world.get_global_rect().get_center());await frame()
	gate.name_input.text="Разведчик"
	await click(gate.action.get_global_rect().get_center());await frame()
	if not check(bool(sc.sim.character_slots()[0].occupied),"Character created through real front"):quit(1);return
	await click(gate.action.get_global_rect().get_center());await frame()
	if not check(sc.active,"Existing character button starts world"):quit(1);return
	var panel=sc.hud.map_large
	var places:Array=sc.sim.landmarks()
	await key(KEY_M);await frame()
	await click(panel.sheet_point(Vector2(809,434)));await frame()
	check(panel.selected_name=="Волчий мост" and panel.selected_ok and panel.route_cells>0,"Engraved bridge label resolves to native passable deck")
	await key(KEY_ESCAPE)
	var time_first:int=await walk(sc,places[0])
	if time_first<0:quit(1);return
	var crossing:int=await walk(sc,places[6])
	if crossing<0:quit(1);return
	await key(KEY_M);await frame()
	await click(panel.buttons.region.get_center());await frame()
	check(panel.regional and panel.zoom>2.0,"Regional view button")
	await snap("single-native-region")
	var z:float=panel.zoom
	await click(panel.buttons.plus.get_center());check(panel.zoom>z,"Plus button")
	await click(panel.buttons.world.get_center());await frame()
	check(not panel.regional and panel.zoom==1.0,"World view button")
	await snap("single-native-map")
	await key(KEY_ESCAPE);check(not sc.hud.wants_map(),"Esc returns to play")
	check(crossing>=1200 and crossing<=1800,"Between these neighboring city centers: 120–180 s at walking speed.")
	print("NATIVE MAP JOURNEY: ",places[0].name," → ",places[6].name,"; ",crossing," ticks / ",crossing/10.0," simulated seconds; graphical UI, confirmed path, zoom, M and Esc; failures=",failures)
	quit(1 if failures>0 else 0)
