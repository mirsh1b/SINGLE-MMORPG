extends SceneTree
var errors:=0
func check(ok:bool,label:String):
	if not ok:push_error(label);errors+=1
func _initialize():call_deferred("_test")
func key(code:int):
	for down in [true,false]:
		var e:=InputEventKey.new();e.keycode=code;e.physical_keycode=code;e.pressed=down
		root.push_input(e,true)
	await process_frame
func click_right(c:Control):
	var at:=c.get_global_rect().get_center()
	var m:=InputEventMouseMotion.new();m.position=at;m.global_position=at;root.push_input(m,true)
	for down in [true,false]:
		var e:=InputEventMouseButton.new();e.button_index=MOUSE_BUTTON_RIGHT;e.pressed=down;e.position=at;e.global_position=at
		root.push_input(e,true)
	await process_frame
func scene(folder:String):
	var s=load("res://scenes/main.tscn").instantiate();s.save_folder_override=folder;root.add_child(s);current_scene=s;await process_frame
	return s
func _test():
	var folder:=OS.get_temp_dir().path_join("actual-inventory-"+str(OS.get_process_id())+"-"+str(Time.get_ticks_usec()))
	var sc=await scene(folder);sc.expedition._create(0,"Сокол",1);sc.expedition._enter(0);await key(KEY_I)
	check(sc.inventory.visible and not sc.inventory.prototype,"Actual inventory did not open")
	var state:Dictionary=sc.sim.inventory_state();var id:int=state.equipped.main_hand.instanceId;var attack:int=state.characterStats.attack
	await click_right(sc.inventory.cells[0])
	var off:Dictionary=sc.sim.inventory_state()
	check(off.equipped.main_hand==null and off.bag[0].instanceId==id,"Right-click did not unequip unique bow")
	check(int(off.characterStats.attack)<attack and off.revision>state.revision,"Unequipped bow did not reduce actual damage")
	var invalid:Dictionary={"instanceId":id,"expectedRevision":state.revision,"fromSlot":0,"toSlot":"main_hand","fromZone":"bag","toZone":"equipped","qty":1}
	check(sc.sim.inventory_action("equip",invalid)!=0,"Old inventory revision accepted")
	for cell in sc.inventory.cells:
		if cell.zone=="bag" and cell.index==0:
			await click_right(cell);break
	var back:Dictionary=sc.sim.inventory_state();check(back.equipped.main_hand.instanceId==id and back.characterStats.attack==attack,"Reequip failed")
	if "--capture" in OS.get_cmdline_user_args():
		await RenderingServer.frame_post_draw
		var img:=root.get_texture().get_image();check(img.save_png("res://../build/single-inventory-live.png")==OK,"capture")
	sc.expedition.save_now();root.remove_child(sc);sc.free();await process_frame
	var re=await scene(folder);re.expedition._enter(0);var loaded:Dictionary=re.sim.inventory_state()
	check(loaded.equipped.main_hand.instanceId==id and loaded.revision==back.revision,"Reopen lost item ID/gear revision")
	print("LIVE INVENTORY: I, real right-click unequip/equip, persistent unique ID, changed damage, stale command rejected; failures=",errors)
	quit(1 if errors else 0)
