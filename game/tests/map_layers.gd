extends SceneTree
# Actual M map, with native zone-at data. No fabricated population or owners.
var fails:=0
func check(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);fails+=1
	return ok
func _initialize():call_deferred("_run")
func frame():
	await process_frame
	await RenderingServer.frame_post_draw
func click(pos:Vector2):
	for pressed in [true,false]:
		var e:=InputEventMouseButton.new()
		e.pressed=pressed;e.button_index=MOUSE_BUTTON_LEFT;e.position=pos;e.global_position=pos
		e.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
		root.push_input(e,true)
	await frame()
func snap(name:String):
	if "--capture" in OS.get_cmdline_user_args():
		await frame()
		check(root.get_texture().get_image().save_png("res://../build/"+name+".png")==OK,"Save "+name)
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await frame()
	sc.hud._choose(0);sc.hud._toggle_map();await frame()
	var p=sc.hud.map_large
	check(p.annotations.info.is_valid() and p.annotations.zones.size()==6,"Map reads native progression")
	for z in p.annotations.zones:
		print("ZONE ",z.spec.name,": ",z.rule)
	for point in p.annotations.points:
		print("POI ",point.spec.name," ",point.rule," planned level=",point.level)
	await snap("map-levels-world")
	await click(p.buttons.region.get_center())
	check(p.regional and not p.political and p.zoom>2.0,"Regional view button works")
	await snap("map-levels-region")
	if not p.annotations.hot_regions.is_empty():
		var marker=p.annotations.hot_regions[0]
		await click(marker.rect.get_center())
		check(not p.planned_selection.is_empty() and not p.selected_ok,"Future landmark selected without fabricated travel or action")
	await click(p.buttons.politics.get_center())
	check(p.political and not p.regional and not p.annotations.disputed_cells.is_empty(),"Political view shows real disputed flags, no fake owners")
	await snap("map-levels-politics")
	await click(p.buttons.world.get_center())
	check(not p.political and not p.regional,"World tab restores normal atlas")
	print("MAP LAYERS PASS: zones, ",p.annotations.points.size()," planned records, ",p.annotations.disputed_cells.size()," flagged dispute cells, errors=",fails)
	quit(1 if fails else 0)
