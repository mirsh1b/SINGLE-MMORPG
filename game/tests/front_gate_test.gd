extends SceneTree
var created:Array=[]
var entered:Array=[]
func _initialize():call_deferred("_run")
func _ask(ok:bool,msg:String)->bool:
	if not ok:
		push_error(msg);quit(1)
	return ok
func _capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func _run():
	var gate=load("res://scripts/front/expedition_gate.gd").new()
	root.add_child(gate)
	var data:Array=[{"occupied":true,"name":"Роберт","job":0,"level":14}]
	for i in 4:data.append({"occupied":false,"name":"","job":0,"level":1})
	gate.create_requested.connect(func(slot:int,name:String,job:int):created.append([slot,name,job]))
	gate.enter_requested.connect(func(slot:int):entered.append(slot))
	gate.setup(data,9)
	await process_frame
	var capture:bool="--capture" in OS.get_cmdline_user_args()
	if not _ask(gate.world_page.visible and not gate.slots_page.visible and gate.rows.size()==5,"world first"):return
	if capture:await _capture("res://../front-world.png")
	gate._show_slots()
	gate._select(1)
	gate.name_input.text="Роберт"
	gate._pick(3)
	gate._submit()
	if not _ask(created.is_empty() and not gate.error_text.text.is_empty(),"duplicate casefold rejection"):return
	gate.name_input.text="Луна"
	gate.show_error("Проверка; имя должно остаться")
	if not _ask(gate.name_input.text=="Луна" and gate.current_job==3,"error retained form"):return
	gate.error_text.text=""
	if capture:
		await process_frame
		await _capture("res://../front-create.png")
	gate._submit()
	if not _ask(created==[[1,"Луна",3]],"real create signal"):return
	data[1]={"occupied":true,"name":"Луна","job":3,"level":1}
	gate.apply_slots(data)
	if not _ask(gate.current_slot==1 and not is_instance_valid(gate.name_input),"new occupied slot stayed selected"):return
	if capture:
		await process_frame
		await _capture("res://../front-enter.png")
	gate._enter()
	if not _ask(entered==[1],"real enter signal"):return
	gate.show_error("Не удалось войти")
	if not _ask(not gate.action.disabled,"server error retry"):return
	print("FRONT GATE PASS: 1 real local world, 5 slots, duplicate/name safeguards, class choice, create/apply/enter signals")
	quit()
