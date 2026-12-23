extends SceneTree
# Actual main-scene capture. The only movement commands sent are normal
# WorldBridge path/steer commands, not coordinate assignments.
var fails:=0
func check(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);fails+=1
	return ok
func _initialize():call_deferred("_run")
func frame():
	await process_frame
	await RenderingServer.frame_post_draw
func snap(name:String):
	await create_timer(.48).timeout
	await frame()
	if "--capture" in OS.get_cmdline_user_args():
		var img:=root.get_texture().get_image()
		check(img.save_png("res://../build/"+name+".png")==OK,"Save "+name)
func walk(sc,goal:Vector2):
	check(sc.sim.travel(goal),"Native walking route exists "+str(goal))
	for i in 700:
		sc.sim.advance(.1,Vector2.ZERO,false)
		var data:PackedFloat32Array=sc.sim.actors()
		if Vector2(data[2],data[3]).distance_to(goal)<.20 and data[5]<.02:break
	sc._refresh()
	await create_timer(.45).timeout
	var actual:PackedFloat32Array=sc.sim.actors()
	check(Vector2(actual[2],actual[3]).distance_to(goal)<.25,"Arrived at "+str(goal))
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc
	await frame()
	sc.hud._choose(0)
	var room:Dictionary={}
	for entry:Dictionary in sc.sim.interiors():
		if int(entry.type)==4:room=entry;break
	var sill:Vector2=room.door
	var street:=sill+Vector2(0,1.0)
	var stop:Vector2=room.stop
	# User-selected magnification, ensuring the existing view clearly shows the threshold.
	sc.zoom_factor=.85
	await walk(sc,street)
	var cut:Node2D=sc.view.room_visuals.get(room.id)
	if not check(cut!=null,"Room streamed normally in world"):quit(1);return
	check(cut.floor_art.visible and cut.signpost.visible and sc.room_id==0,"Street sees floor and entrance sign before entry")
	var entries:int=sc.hud.banner.sequence
	# Separate real viewpoint from the open door, in the same scene.
	# From the east-side actual street, the whole new facade fits the
	# normal zoomed-out gameplay viewport without any camera teleport.
	await walk(sc,Vector2(room.x+room.w+4.5,room.y+9.5))
	await snap("inn-street")
	await walk(sc,street)
	var ticks:int=sc.sim.ticks()
	await walk(sc,stop)
	check(cut.floor_art.visible and cut.inside and sc.room_id==room.id and sc.hud.banner.sequence==entries+1,"One banner on physical entry")
	await snap("inn-entry")
	check(sc.sim.ticks()>ticks and current_scene==sc,"Simulation advances and scene identity unchanged")
	# Walk toward the middle of the open room for a complete camera view.
	var middle:=Vector2(room.x+13.5,room.y+9.5)
	await walk(sc,middle)
	await snap("inn-interior")
	await walk(sc,street)
	check(cut.floor_art.visible and not cut.inside and sc.room_id==0 and not sc.hud.banner.visible and sc.hud.banner.sequence==entries+1,"Open room and region restore on exit; no repeat banners")
	print("INTERIOR VIEW: actual Godot main scene entry/exit, same scene, native ticks advanced, open floor/sign and entry banner correct; failures=",fails)
	quit(1 if fails else 0)
