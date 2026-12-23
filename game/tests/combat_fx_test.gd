extends SceneTree
var failures:=0
func _initialize()->void:call_deferred("_test")
func ck(ok:bool,what:String)->void:
	if not ok:push_error(what);failures+=1
func ev(id:int,kind:int,ability:int,source:Vector2,target:Vector2,space:int=1)->Dictionary:
	return {"id":id,"kind":kind,"ability":ability,"tick":10,"space":space,"serial":ability,"source_kind":1,"source_id":1,
		"source_life":1,"target_kind":3,"target_id":10,"source_job":ability/100-1,"source_pos":source,"target_pos":target,"cast_ticks":7,"amount":21}
func _test()->void:
	var fx=load("res://scripts/combat/combat_fx.gd").new();root.add_child(fx);fx.set_process(false)
	var a:=ev(1,2,101,Vector2(4,4),Vector2(5,4))
	fx.present([a],10,1);ck(fx.animated_count()==1,"actual cast")
	fx.present([a],10,1);ck(fx.animated_count()==1,"duplicate ignored")
	fx._process(.15);ck(fx.pose_for(1,1,1).offset!=Vector2.ZERO,"source windup pose")
	fx.present([ev(2,3,101,Vector2(4,4),Vector2(5,4))],10,1);ck(fx.animated_count()==0,"cancel clears no hit")
	fx.present([ev(3,4,101,Vector2(4,4),Vector2(5,4))],10,1);ck(fx.animated_count()==1,"native hit")
	fx._process(.4);ck(fx.animated_count()==0,"expires")
	fx.present([ev(4,4,101,Vector2(4,4),Vector2(5,4))],20,1);ck(fx.animated_count()==0,"old event not replayed")
	fx.present([ev(5,4,101,Vector2(4,4),Vector2(5,4),2)],10,1);ck(fx.animated_count()==0,"foreign space filtered")
	fx.clear()
	var i:=0
	for ability in [101,102,103,104,201,202,203,204,301,302,303,304]:
		var source:=Vector2(3.0+float(i%4)*9,5.0+float(i/4)*6)
		var dest:=source+Vector2(4,0)
		var k:int={102:6,103:7,203:6,302:6,303:5,304:4}.get(ability,4)
		i+=1
		fx.present([ev(i,k,ability,source,dest)],10,1)
	ck(fx.animated_count()==12,"12 distinct ability presentations")
	await process_frame
	if "--capture" in OS.get_cmdline_user_args():
		await RenderingServer.frame_post_draw
		var im:=root.get_texture().get_image();if im and not im.is_empty():im.save_png("res://../fx-fixture.png")
	for j in 100:fx.present([ev(20+j,4,101,Vector2(4,4),Vector2(5,4))],10,1)
	ck(fx.animated_count()<=64,"bounded effects")
	fx.present([],10,2);ck(fx.animated_count()==0,"instance change clears")
	print("COMBAT FX PASS: cast/cancel, real hit, distinct abilities, dedup/age/space, bounded canvas")
	quit(failures)
