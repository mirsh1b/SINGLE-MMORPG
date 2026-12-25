extends SceneTree
var sent:Array=[]
func _initialize():call_deferred("_run")
func ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func _run():
	var bg:=TextureRect.new();bg.texture=load("res://art/front/gate_landscape.png")
	bg.expand_mode=TextureRect.EXPAND_IGNORE_SIZE;bg.stretch_mode=TextureRect.STRETCH_SCALE;bg.size=Vector2(1280,720)
	root.add_child(bg)
	var p=load("res://scripts/menu/arena_panel.gd").new();root.add_child(p)
	p.queue_requested.connect(func():sent.append("queue"))
	p.cancel_requested.connect(func():sent.append("cancel"))
	var badge:=Label.new();badge.text="ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ"
	badge.position=Vector2(820,680);badge.add_theme_font_size_override("font_size",15)
	badge.add_theme_constant_override("outline_size",4)
	root.add_child(badge)
	p.present({"available":true,"atRegistrar":false,"canQueue":true})
	p.show()
	await process_frame
	if not ask(p.queue_btn.disabled and p.rating.text=="—","no bogus rating and registrar gate"):return
	var state={"available":true,"atRegistrar":true,"staffName":"Регистратор","canQueue":true,"canCancel":false,
		"elo":1000,"wins":0,"losses":0,"draws":0,"queued":false}
	p.present(state)
	if not ask(not p.queue_btn.disabled and p.cancel_btn.disabled,"queue availability from authority"):return
	var frames:bool="--capture" in OS.get_cmdline_user_args()
	if frames:await capture("res://../arena-registration.png")
	p.queue_btn.pressed.emit()
	if not ask(sent==["queue"] and not p.state.queued,"no optimistic queue"):return
	state.queued=true;state.joinedTick=200;state.currentTick=260;state.canQueue=false;state.canCancel=true
	p.present(state)
	if not ask(not p.cancel_btn.disabled and p.status.text=="Вы в очереди" and p.timer_text.text=="В очереди: 6 с","real queue tick count"):return
	if frames:await capture("res://../arena-queued.png")
	p.cancel_btn.pressed.emit()
	if not ask(sent==["queue","cancel"] and p.state.queued,"cancel intent only"):return
	state.queued=false;state.match={"phase":1,"opponentName":"Кай"}
	p.present(state)
	if not ask(p.queue_btn.disabled and p.cancel_btn.disabled and p.status.text=="Матч идёт","real match state"):return
	if not ask(not p.report_btn.visible,"A report is not fabricated from a match state"):return
	state.erase("match");state.scorecard={"finished":true}
	p.present(state);p.report_requested.connect(func():sent.append("report"))
	if not ask(p.report_btn.visible,"Actual previous scorecard is discoverable"):return
	p.report_btn.pressed.emit();p._dismiss()
	if not ask(sent==["queue","cancel","report"],"report intent and closing never change queue"):return
	print("ARENA UI PASS: physical registration gate, actual rating/queue/match state, requests only")
	quit()
