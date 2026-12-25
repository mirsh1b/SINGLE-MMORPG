extends SceneTree
var errors:=0
func ck(valid:bool,what:String):
	if not valid:push_error(what);errors+=1
func _initialize():call_deferred("_test")
func key(code:int,down:bool):
	var k:=InputEventKey.new();k.keycode=code;k.physical_keycode=code;k.pressed=down;root.push_input(k,true)
func keys(code:int):
	for down in [true,false]:key(code,down)
	await process_frame
func _test():
	var s=load("res://scenes/main.tscn").instantiate();s.save_folder_override=OS.get_temp_dir().path_join("arena-%d-%d"%[OS.get_process_id(),Time.get_ticks_usec()])
	root.add_child(s);await process_frame
	s.expedition._create(0,"Рысь",0);s.expedition._enter(0);s.set_process(false)
	var desk:=Vector2(891.5,753.5);ck(s.sim.travel(desk),"Real path to registration")
	var initial:Dictionary=s.sim.arena_state();ck(not initial.canQueue and not s.sim.arena_join(),"Remote queue blocked")
	for t in 1000:
		s.sim.advance(.5,Vector2.ZERO,false)
		if s.sim.arena_state().canQueue:break
	s._refresh();s._use_context();ck(s.arena.panel.visible and not s.arena.panel.queue_btn.disabled,"Open the physical registrar")
	if not s.arena.panel.visible:quit(1);return
	s.arena.panel.queue_btn.pressed.emit();ck(s.sim.arena_state().queued,"Real queue")
	s.arena.panel._dismiss();var official:Dictionary={};var instance:=0;var hits:=0
	for j in 16000:
		s.sim.advance(.1,Vector2.ZERO,false)
		var a:Dictionary=s.sim.arena_state()
		if int(a.space)!=0:
			if instance==0:
				instance=a.space;s._refresh();official=s.sim.snapshot()
				ck(s.room_id==0 and s.arena.stage.visible,"Distinct physical ring")
				var opponent_id:int=a.match.opponentId;ck(a.actors.size()==2 and a.actors.has(opponent_id),"Only two actual combatants")
				ck(a.has("scorecard") and a.scorecard.rows.size()==2 and a.scorecard.elapsedTicks==0,"Two authoritative combat score rows at start")
				key(KEY_TAB,true);await process_frame
				ck(s.arena.scoreboard.card.visible,"Tab holds real combat scoreboard")
				key(KEY_TAB,false);await process_frame
				ck(not s.arena.scoreboard.card.visible,"Release Tab closes board")
				# Tab is contextual inside arena. Select the opponent through the real click-selection bridge.
				var all:PackedFloat32Array=s.sim.actors();var ix:=(opponent_id-1)*18
				ck(s.sim.combat_select(Vector2(all[ix+2],all[ix+3])),"Select actual opponent by location")
				s.sim.advance(.1,Vector2.ZERO,false);s._refresh()
				await keys(KEY_F)
			if j%14==0:await keys(KEY_1)
			s._refresh()
			for e:Dictionary in s.combat.data.events:
				if e.kind==4:hits+=1
			if hits==1 and "--capture" in OS.get_cmdline_user_args():
				var p:PackedFloat32Array=s.sim.actors();s.camera.position=Vector2(p[2],p[3])*32;s.camera.force_update_scroll()
				await process_frame;await RenderingServer.frame_post_draw
				root.get_texture().get_image().save_png(ProjectSettings.globalize_path("res://../build/single-arena-live.png"))
		elif instance:
			s._refresh();break
		elif not a.queued and j>1802:break
	var after:Dictionary=s.sim.arena_state()
	ck(instance>0 and hits>0 and after.space==0 and after.wins+after.losses+after.draws==1,"Actual rated duel and physical return")
	ck(after.has("scorecard") and after.scorecard.finished,"Real final scorecard after physical return")
	if after.has("scorecard"):
		var card:Dictionary=after.scorecard
		ck(card.rows.size()==2 and card.rows[0].self and not card.rows[1].self,"Local player row and actual opposite fighter")
		ck(card.rows[0].damage+card.rows[1].damage>0 and card.rows[0].eloDelta+card.rows[1].eloDelta==0 and card.elapsedTicks>0,"Observed damage, death, elapsed and Elo delta")
		if card.finishReason==2:
			ck(card.outcome==3 and card.rows[0].deaths==1 and card.rows[1].deaths==1 and card.rows[0].eloDelta==0 and card.rows[1].eloDelta==0 and after.draws==1 and after.elo==1000,"Actual double KO: draw, both deaths and neutral Elo")
		else:
			ck(card.finishReason==1 and card.rows[0].deaths+card.rows[1].deaths==1,"Single confirmed KO")
		ck(s.arena.scoreboard.card.visible,"Final scoreboard automatically displayed")
		var finished=ClassDB.instantiate("WorldBridge");ck(finished.restore_snapshot(s.sim.snapshot()) and finished.enter_slot(0),"Reload completed duel from real save")
		ck(finished.arena_state().scorecard==card,"Completed score totals survive reload")
	if not official.is_empty():
		var other=ClassDB.instantiate("WorldBridge");ck(other.restore_snapshot(official) and other.enter_slot(0),"Resume unfinished checkpoint safely")
		ck(other.arena_state().space==0 and other.arena_state().elo==1000,"Cancelled unfinished match cannot mint Elo")
		ck(other.arena_state().scorecard.finished and other.arena_state().scorecard.finishReason==5,"Restart interruption accurately reported")
	print("LIVE ARENA: instance=",instance," hits=",hits," actual Elo=",after.elo," wins/loss/draw=",after.wins,"/",after.losses,"/",after.draws," errors=",errors)
	quit(errors)
