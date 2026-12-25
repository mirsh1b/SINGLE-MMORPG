extends SceneTree
# Execute input through the Window. Advance the same World faster than wall time between frames.
var errors:=0
func ck(ok:bool,msg:String)->void:
	if not ok:push_error(msg);errors+=1
func _initialize():call_deferred("_test")
func key(code:int):
	for down in [true,false]:
		var e:=InputEventKey.new();e.keycode=code;e.physical_keycode=code;e.pressed=down;root.push_input(e,true)
	await process_frame
func click_at(pos:Vector2):
	var m:=InputEventMouseMotion.new();m.position=pos;m.global_position=pos;root.push_input(m,true)
	for down in [true,false]:
		var e:=InputEventMouseButton.new();e.position=pos;e.global_position=pos;e.button_index=MOUSE_BUTTON_LEFT;e.pressed=down;root.push_input(e,true)
	await process_frame
func _test():
	var s=load("res://scenes/main.tscn").instantiate();s.save_folder_override=OS.get_temp_dir().path_join("fight-ui-%d-%d"%[OS.get_process_id(),Time.get_ticks_usec()])
	root.add_child(s);await process_frame
	var job:=1
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--class="):job=clampi(arg.substr(8).to_int(),0,3)
	s.expedition._create(0,"Сокол",job);s.expedition._enter(0);s.set_process(false);s.social.update(0);s._refresh()
	var seen:={};var chose:=false;var hits:=0;var k:=0
	for attempt in 6:
		var actor:PackedFloat32Array=s.sim.actors();var player:=Vector2(actor[2],actor[3])
		var near:Array=s.sim.creatures_near(player,2000);near=near.filter(func(x):return x.level<=3 and x.hp>0 and not x.id in seen)
		near.sort_custom(func(a,b):return player.distance_to(a.pos)<player.distance_to(b.pos))
		if near.is_empty():break
		var foe:Dictionary=near[0];seen[foe.id]=true
		if not s.sim.travel(foe.pos):continue
		for t in 1500:
			s.sim.advance(.5,Vector2.ZERO,false)
			actor=s.sim.actors();player=Vector2(actor[2],actor[3])
			var local:Array=s.sim.creatures_near(player,12);var candidates:Array=local.filter(func(x):return x.id==foe.id and x.life==foe.life)
			if not candidates.is_empty() and player.distance_to(candidates[0].pos)<7:
				foe=candidates[0];s._refresh()
				s.camera.position=player*32;s.view.update_chunks(s.camera.position);s.camera.reset_smoothing();s.camera.force_update_scroll()
				await process_frame
				var screen:Vector2=s.get_viewport().get_canvas_transform()*(Vector2(foe.pos)*32)
				await click_at(screen);s.sim.advance(.1,Vector2.ZERO,false);s._refresh()
				if s.combat.data.get("target",{}).get("id",-1)==foe.id:chose=true
				break
			if player.distance_to(foe.pos)<.5 and candidates.is_empty():break
		if not chose:continue
		await key(KEY_F);s.sim.advance(.1,Vector2.ZERO,false);s._refresh()
		ck(s.combat.data.auto,"F не включила автоатаку")
		for t in 500:
			if t%35==0:await key(KEY_1)
			s.sim.advance(.1,Vector2.ZERO,false);s._refresh()
			for e:Dictionary in s.combat.data.events:
				if e.outgoing and e.kind==4 and e.amount>0:
					hits+=1
					if hits==1 and "--capture" in OS.get_cmdline_user_args():
						s.camera.position=s.view.player_pos();s.view.update_chunks(s.camera.position);s.camera.force_update_scroll()
						await process_frame;await RenderingServer.frame_post_draw
						root.get_texture().get_image().save_png(ProjectSettings.globalize_path("res://../build/single-live-fight.png"))
				if e.outgoing and e.kind==8:k+=1
			if k>0 or s.combat.data.player.hp==0:break
		if hits>0:break
		chose=false
	ck(chose and hits>0,"Не получен урон от настоящих команд игрового персонажа")
	print("LIVE GODOT COMBAT: class=",job," clicked=",chose," F/1 outgoing hit events=",hits," killer credits=",k," failures=",errors)
	quit(errors)
