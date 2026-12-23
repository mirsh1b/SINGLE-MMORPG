extends SceneTree
# Same fixed authoritatively executed _process input. Branch A keeps map
# closed; branch B opens it through actual M input and changes tabs. All
# snapshots are from the live WorldBridge with distinct private save folders.
var fails:=0
func ck(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);fails+=1
	return ok
func _initialize():call_deferred("_run")
func key(code:int):
	for pressed in [true,false]:
		var e:=InputEventKey.new()
		e.pressed=pressed;e.keycode=code;e.physical_keycode=code
		root.push_input(e,true)
	await process_frame
func snap(name:String):
	if "--capture" in OS.get_cmdline_user_args():
		await process_frame;await RenderingServer.frame_post_draw
		var img:=root.get_texture().get_image()
		ck(img.save_png(ProjectSettings.globalize_path("res://../build/"+name+".png"))==OK,"Save "+name)
func branch(open:bool)->Dictionary:
	var sc=load("res://scenes/main.tscn").instantiate()
	sc.save_folder_override=OS.get_temp_dir().path_join("atlas-gate-"+str(OS.get_process_id())+"-"+str(open)+"-"+str(Time.get_ticks_usec()))
	root.add_child(sc);current_scene=sc;await process_frame
	sc.set_process(false)
	sc.expedition._create(0,"Картограф",0);sc.expedition._enter(0)
	if not ck(sc.active,"Actual named slot entered"):return {}
	var initial:PackedFloat32Array=sc.sim.actors()
	ck(initial.size()==101*18,"Actual 100 NPC + hero")
	if open:await key(KEY_M)
	ck(sc.hud.wants_map()==open,"Real M input opens only branch B")
	for i in 600:
		if open and i==150:sc.hud.map_large.choose_view(true)
		if open and i==300:sc.hud.map_large.choose_politics()
		if open and i==450:sc.hud.map_large.choose_view(false)
		sc._process(.1)
		if i%150==0:await process_frame
	ck(sc.sim.ticks()==600,"Fixed native simulation advanced 600 ticks")
	var last:PackedFloat32Array=sc.sim.actors()
	var moved:=0;var changed:=0
	for i in range(18,last.size(),18):
		if Vector2(last[i+2],last[i+3]).distance_to(Vector2(initial[i+2],initial[i+3]))>.1:moved+=1
		if last[i+7]!=initial[i+7] or last[i+11]!=initial[i+11] or last[i+6]!=initial[i+6]:changed+=1
	ck(moved>0 and changed>0,"NPCs really moved/acted despite map")
	var snapshot:Dictionary=sc.sim.snapshot()
	ck(snapshot.has("encounter") and not str(snapshot.encounter).is_empty(),"Actual battle/AI/loot checkpoint available")
	print("ATLAS BRANCH ",open," ticks=",sc.sim.ticks()," NPC moved=",moved," HP/XP/L changed=",changed)
	await snap("atlas-open-gate" if open else "atlas-closed-gate")
	sc.queue_free();await process_frame
	return snapshot
func _run():
	var a:=await branch(false)
	var b:=await branch(true)
	if ck(not a.is_empty() and not b.is_empty(),"Both branches completed"):
		for k in ["world","encounter","items","services","roster","wallets"]:
			ck(a[k]==b[k],"Authoritative "+k+" differs when atlas visible")
	print("ATLAS OPEN/CLOSED DETERMINISM: ",fails," errors, actual World/Encounter/item/save snapshots")
	quit(1 if fails else 0)
