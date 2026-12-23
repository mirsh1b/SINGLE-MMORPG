extends SceneTree
var failures:=0
func ck(ok:bool,msg:String)->void:
	if not ok:push_error(msg);failures+=1
func _initialize():call_deferred("_test")
func _test():
	var s=load("res://scenes/main.tscn").instantiate()
	s.save_folder_override=OS.get_temp_dir().path_join("leaders-%d-%d"%[OS.get_process_id(),Time.get_ticks_usec()])
	root.add_child(s);await process_frame
	s.expedition._create(0,"Север",2);s.expedition._enter(0);await process_frame
	var menu=s.social.menu;menu.buttons[3].pressed.emit();await process_frame
	ck(menu.visible and menu.leaderboard.visible and menu.leaderboard.rows.size()==101,"World scoreboard count")
	var raw:PackedFloat32Array=s.sim.actors();var ids:={}
	for row:Dictionary in menu.leaderboard.rows:
		var offset:=18*(int(row.id)-1)
		ck(not ids.has(row.id) and raw[offset]==row.id and raw[offset+6]==row.level and raw[offset+11]==row.xp,"Displayed record differs from actual World")
		ids[row.id]=true
	ck(menu.leaderboard.rows[0].name=="Север" and menu.leaderboard.mode_elo.disabled,"Real actor name/Elo availability")
	menu.leaderboard.next.pressed.emit();ck(menu.leaderboard.page==1,"Actual page navigation")
	menu.close_panel();menu.buttons[1].pressed.emit();ck(s.inventory.visible,"Inventory navigation")
	s.inventory.hide();menu.buttons[4].pressed.emit();ck(s.hud.wants_map(),"Atlas navigation")
	print("LIVE LEADERBOARD: 101 verified real records, selected profile, page 2 and inventory/map routes. errors=",failures)
	quit(failures)
