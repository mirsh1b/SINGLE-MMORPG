extends RefCounted
# Test-only startup. Never write into a real profile or change an existing user world.
static func empty_workspace()->String:
	var args:=OS.get_cmdline_user_args()
	var idx:=args.find("--save-root")
	var folder:="" if idx<0 or idx+1>=args.size() else str(args[idx+1]).simplify_path()
	if not folder.is_absolute_path() or not DirAccess.dir_exists_absolute(folder):return ""
	if DirAccess.get_files_at(folder).size()!=0 or DirAccess.get_directories_at(folder).size()!=0:return ""
	return folder
static func run(scene)->void:
	scene.set_process(false)
	var a:WorldBridge=scene.sim
	var count:=a.actors().size()/18-1
	scene.expedition._create(0,"Север",1);scene.expedition._enter(0)
	var ok:bool=count==1999 and a.landmarks().size()==21 and scene.active and a.player_name()=="Север"
	for i in 30:a.advance(.1,Vector2.RIGHT if i<6 else Vector2.ZERO,false)
	ok=ok and scene.expedition.save_now()
	var b:=WorldBridge.new()
	ok=ok and scene.expedition.store.restore(b) and b.enter_slot(0) and b.player_name()=="Север" and b.ticks()==a.ticks()
	var foes_ok:bool=str(b.snapshot().world).contains("\nFOES 633\n")
	ok=ok and foes_ok
	var f:=FileAccess.open(scene.save_folder_override.path_join("install-verification.json"),FileAccess.WRITE)
	if not f:scene.get_tree().quit(6);return
	f.store_string(JSON.stringify({"passed":ok,"npc_count":count,"landmarks":b.landmarks().size(),"creatures":633 if foes_ok else -1,"ticks":b.ticks(),"godot":Engine.get_version_info().string,"backend":OS.get_name()}));f.close()
	scene.get_tree().quit(0 if ok else 7)
