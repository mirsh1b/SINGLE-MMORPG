extends SceneTree
# Actual main-scene route/capture via the normal WorldBridge travel/advance calls.
# No teleport, actor assignment, art-only recreation, or fake NPC station.
var fails:=0
var paths:=0
var capture:=false
func _initialize()->void:
	capture="--capture" in OS.get_cmdline_user_args()
	call_deferred("_run")
func check(ok:bool,msg:String)->bool:
	if not ok:
		push_error(msg);fails+=1
	return ok
func drawn():
	await process_frame
	if capture:await RenderingServer.frame_post_draw
func snap(name:String):
	if not capture:return
	await create_timer(.8).timeout
	await drawn()
	var img:=root.get_texture().get_image()
	check(img.save_png("res://../build/"+name+".png")==OK,"Saved "+name)
func walk(sc,goal:Vector2)->bool:
	if not check(sc.sim.travel(goal),"Native route missing: "+str(goal)):return false
	for i in 2000:
		sc.sim.advance(.1,Vector2.ZERO,false)
		var data:PackedFloat32Array=sc.sim.actors()
		if Vector2(data[2],data[3]).distance_to(goal)<.20 and data[5]<.02:break
	sc._refresh()
	await create_timer(.25).timeout
	var actual:PackedFloat32Array=sc.sim.actors()
	return check(Vector2(actual[2],actual[3]).distance_to(goal)<.25,"Arrived at "+str(goal))
func _visit(sc,room:Dictionary,slug:String):
	var sill:Vector2=room.door
	var street:=sill+Vector2(0,1.0)
	var other:Vector2=street-Vector2(1,0)
	var staff:=Vector2(room.stop.x,room.stop.y-2)
	var stop:Vector2=room.stop
	check(room.w==24 and room.h==18 and room.seats.size()==30,slug+": real 24x18, 30 sites")
	if not await walk(sc,street):return
	var cut:Node2D=sc.view.room_visuals.get(room.id)
	if not check(cut!=null,slug+": streamed room"):return
	check(cut.floor_art.visible and cut.signpost.visible and not cut.inside,slug+": open from street")
	await snap(slug+"-street")
	var before:int=sc.sim.ticks()
	var entries:int=sc.hud.banner.sequence
	# Each of the 30 spots must have a valid route from BOTH entrance lanes.
	for lane:Vector2 in [street,other]:
		if not await walk(sc,lane):return
		for site:Vector2 in room.seats:
			var route:PackedVector2Array=sc.sim.preview_route(site)
			if check(route.size()>0 and route[-1].distance_to(site)<.25,slug+" spot "+str(site)):
				paths+=1
		var clerk_route:PackedVector2Array=sc.sim.preview_route(staff)
		check(clerk_route.size()>0 and clerk_route[-1].distance_to(staff)<.25,slug+": route to official staff side")
	if not await walk(sc,stop):return
	check(cut.floor_art.visible and cut.inside and sc.room_id==room.id and sc.hud.banner.sequence==entries+1,slug+": real entry and banner")
	check(sc.sim.ticks()>before and current_scene==sc,slug+": independent simulation advances, no scene change")
	await snap(slug+"-entry")
	if not await walk(sc,Vector2(room.x+12.5,room.y+9.5)):return
	await snap(slug+"-interior")
	# Both door rows can be left by the same player, not by teleport or reset.
	if not await walk(sc,street):return
	check(cut.floor_art.visible and not cut.inside and sc.room_id==0,slug+": exterior after physical exit")
	if not await walk(sc,other):return
	print(slug,": physical main-scene entry, exit, both doors and 60 route previews")
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc
	await drawn()
	sc.hud._choose(0)
	sc.zoom_factor=.85
	var bank:Dictionary={}
	var arena:Dictionary={}
	for room:Dictionary in sc.sim.interiors():
		if int(room.id)==2:bank=room
		if int(room.id)==3:arena=room
	if not check(not bank.is_empty() and not arena.is_empty(),"Both registered facilities"):quit(1);return
	await _visit(sc,bank,"m2-bank")
	await _visit(sc,arena,"m2-arena")
	check(paths==120,"All 120 native route previews reached exact queue points")
	print("M2 actual main: native path previews=",paths," failures=",fails)
	quit(1 if fails else 0)
