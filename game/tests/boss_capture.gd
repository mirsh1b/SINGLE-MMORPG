extends SceneTree
# CI-only scenario. A new named slot is restored at level 100 beside an
# existing Ash Island elite, via the real roster/save validator. The hero,
# creature states and all subsequent combat are the ordinary WorldBridge and
# main scene. No replayed/fabricated events, fake entities or edited monster HP.
const FRAME_COUNT:=70
const FPS:=10
const MAX_TICKS:=520
var simulate_only:=false
var output:=""
var scene
var boss_id:=0
var boss_life:=0
var first_hp:=0
var phases:Dictionary={}
var phase_frame_count:=0
var hits:=0
var frames:=0
var start_tick:=-1
var png_saved:=false

func _initialize()->void:call_deferred("_test")
func _require(ok:bool,why:String)->bool:
	if not ok:
		push_error("CAPTURE FAILED: "+why)
		quit(1)
	return ok

func _player()->Vector2:
	var data:PackedFloat32Array=scene.sim.actors()
	return Vector2(data[2],data[3])

func _boss()->Dictionary:
	for row:Dictionary in scene.sim.creatures_near(_player(),48.0):
		if int(row.id)==boss_id and int(row.life)==boss_life:return row
	return {}

func _warning(data:Dictionary)->Dictionary:
	for row:Dictionary in data.get("boss_warnings",[]):
		if int(row.source_id)==boss_id and int(row.source_life)==boss_life:return row
	return {}

func _phase(hp:int,maximum:int)->int:
	if hp*100<=maximum*35:return 3
	if hp*100<=maximum*70:return 2
	return 1

func _seed_hero()->bool:
	if not scene.sim.create_slot(0,"Сокол",0):return false
	var snapshot:Dictionary=scene.sim.snapshot()
	var spawn:=Vector2.ZERO
	for row:Dictionary in scene.sim.creatures_near(Vector2.ZERO,4000.0):
		if int(row.kind)!=6:continue
		for delta:Vector2 in [Vector2(1.1,0),Vector2(-1.1,0),Vector2(0,1.1),Vector2(0,-1.1)]:
			var candidate:Vector2=Vector2(row.pos)+delta
			# Native navigation checks physical clearance and connection.
			if scene.sim.preview_route(candidate).is_empty():continue
			spawn=candidate;boss_id=int(row.id);boss_life=int(row.life);first_hp=int(row.hp)
			break
		if boss_id>0:break
	if boss_id<=0:return false
	var lines:PackedStringArray=str(snapshot.get("roster","")).split("\n")
	for i in lines.size():
		if not lines[i].begins_with('SLOT 0 1 "Сокол" '):continue
		var fields:PackedStringArray=lines[i].split(" ")
		if fields.size()!=14 or fields[4]!="0" or fields[13]!="0":return false
		# Only the test hero's initial progression/position; all real
		# authoritative items, creatures, timers, NPCs remain untouched.
		fields[5]="100";fields[6]="0"
		fields[8]=str(1110+int(fields[11]));fields[9]=str(456+int(fields[12]))
		fields[13]="1";fields.append(str(spawn.x));fields.append(str(spawn.y))
		lines[i]=" ".join(fields)
		snapshot.roster="\n".join(lines)
		return scene.sim.restore_snapshot(snapshot)
	return false

func _refresh()->void:
	scene.social.update(scene.sim.ticks())
	scene._refresh()
	scene.camera.position=_player()*32.0
	scene.camera.zoom=Vector2(1.35,1.35)
	scene.view.update_chunks(scene.camera.position)
	scene.camera.reset_smoothing()
	scene.camera.force_update_scroll()

func _frame(warning:Dictionary)->bool:
	if simulate_only:return true
	await process_frame
	await RenderingServer.frame_post_draw
	var image:Image=root.get_texture().get_image()
	if image==null or image.is_empty() or image.get_width()<960 or image.get_height()<540:return false
	if image.save_png(output.path_join("frames/frame-%03d.png"%frames))!=OK:return false
	# A real native-warning frame, not an idle image or a fabricated inset.
	# Keep a first valid one, and prefer a visible midcast at frame 5.
	if not warning.is_empty() and int(warning.skill)==1201:
		if not png_saved or frames==5:
			if image.save_png(output.path_join("boss.png"))!=OK:return false
			png_saved=true
	return true

func _test()->void:
	var args:=OS.get_cmdline_user_args()
	simulate_only="--simulate-only" in args
	for i in args.size()-1:
		if args[i]=="--capture-dir":output=str(args[i+1]).simplify_path()
	if not _require(output.is_absolute_path() and not output.is_empty(),"absolute capture directory required"):return
	if not _require(simulate_only or DisplayServer.get_name()!="headless","headless cannot render pixels"):return
	if not _require(DirAccess.make_dir_recursive_absolute(output.path_join("frames"))==OK,"output folder unavailable"):return
	scene=load("res://scenes/main.tscn").instantiate()
	root.add_child(scene)
	scene.set_process(false) # only explicit 100-ms native ticks below
	await process_frame
	if not _require(not scene.expedition.store.enabled,"capture must not touch any user's saves"):return
	if not _require(_seed_hero(),"native roster/camp fixture rejected"):return
	scene.expedition._enter(0)
	if not _require(scene.active and scene.sim.character_slots()[0].level==100,"ordinary gate failed"):return
	# Ensure all presentation interpolation settles at the actual native
	# actor location before starting. The simulation has not advanced.
	_refresh()
	for i in 12:await process_frame
	var target:=_boss()
	if not _require(not target.is_empty() and scene.sim.combat_select(target.pos),"cannot select actual sentinel"):return

	for step in MAX_TICKS:
		var foe:=_boss()
		if foe.is_empty():break
		var data:Dictionary=scene.combat.data
		if int(data.get("player",{}).get("hp",0))<=0:break
		var warning:=_warning(data)
		if not warning.is_empty():
			phases[str(warning.skill)]=true
			if int(warning.skill)==1201 and start_tick<0:start_tick=scene.sim.ticks()
		for event:Dictionary in data.get("visuals",[]):
			if int(event.kind)==4 and int(event.source_kind)==1 and int(event.target_id)==boss_id and int(event.target_life)==boss_life and int(event.amount)>0:
				hits+=1
		if start_tick>=0:
			if not warning.is_empty() and int(warning.skill)==1201:
				if not _require(scene.combat.boss_warning.active_count()>0,"native cast is not visible in scene"):return
				phase_frame_count+=1
			if not _require(await _frame(warning),"real viewport capture failed"):return
			frames+=1
			if frames>=FRAME_COUNT:break

		# Identical ordinary steering/target/cast bridge commands as gameplay.
		# Wait for the real warning of each HP phase; run out of its circle.
		var steer:=Vector2.ZERO
		var here:=_player()
		var there:=Vector2(foe.pos)
		if not warning.is_empty() and here.distance_to(there)<float(warning.radius_centi+30)/100.0:
			var away:=here-there
			steer=away.normalized() if away.length()>.1 else Vector2.RIGHT
		else:
			var phase:=_phase(int(foe.hp),int(foe.max_hp))
			var needed:=str([1097,1201,1202][phase-1])
			var player_cast:Dictionary=data.get("cast",{})
			if phases.has(needed) and warning.is_empty() and player_cast.is_empty() and step%15==0:
				if here.distance_to(there)>1.25:
					scene.sim.travel(there)
				elif scene.sim.combat_select(there):
					scene.sim.combat_cast(101)
		scene.sim.advance(.1,steer,false)
		_refresh()

	var end_hp:=int(_boss().get("hp",0))
	if not _require(frames==FRAME_COUNT and hits>0 and first_hp>end_hp and phases.has("1097") and phases.has("1201") and phase_frame_count>=5,"no complete authentic phased combat sequence"):return
	if not _require(simulate_only or png_saved,"no rendered phase PNG"):return
	var receipt:=FileAccess.open(output.path_join("receipt.json"),FileAccess.WRITE)
	if not _require(receipt!=null,"receipt unavailable"):return
	receipt.store_string(JSON.stringify({"sha":OS.get_environment("GITHUB_SHA"),
		"godot":Engine.get_version_info().string,"mode":"simulation-only" if simulate_only else "actual-render",
		"display":DisplayServer.get_name(),"boss_id":boss_id,"boss_life":boss_life,
		"hero_level":100,"starting_hp":first_hp,"ending_hp":end_hp,"actual_hero_hits":hits,
		"phases":phases.keys(),"phase_1201_frames":phase_frame_count,"start_tick":start_tick,
		"end_tick":scene.sim.ticks(),"frames":frames,"fps":FPS,"population":scene.sim.actors().size()/18-1}))
	receipt.close()
	print("LIVE BOSS CAPTURE: actual hero hits=",hits," boss HP=",first_hp,"->",end_hp,
		" phases=",phases.keys()," 1201 warning frames=",phase_frame_count," frames=",frames," mode=",DisplayServer.get_name())
	quit()
