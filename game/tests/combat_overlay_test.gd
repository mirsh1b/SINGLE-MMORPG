extends SceneTree
var requests:Array=[]
func _initialize():call_deferred("_run")
func ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func skill(id:int,name:String,level:int,cd:int,enabled:bool,cost:int)->Dictionary:
	return {"id":id,"name":name,"detail":"Проверка отображения данных каталога","unlock_level":level,
		"remaining_ticks":cd,"cost":cost,"enabled":enabled}
func snapshot(job:int)->Dictionary:
	var names:Array=[["Тяжёлый удар","Щит навстречу","Вызов","Сбивающий толчок","Прикрытие союзника"],
		["Точный выстрел","Сдерживающий выстрел","Меткий след","Срыв прицела","Уклонение"],
		["Огневой сгусток","Оберег","Светлая нить","Ледяные оковы","Развеять"],
		["Рассекающий удар","Кровавая борозда","Слом защиты","Добивание","Отбив клинком"]]
	var skills:Array=[]
	for i in 5:skills.append(skill((job+1)*100+i+1,names[job][i],[1,1,5,10,25][i],45 if i==0 else 0,i==1 or i==2,8+i))
	return {"player":{"job":job,"level":7,"hp":92,"max_hp":120,"mp":45,"max_mp":60},
		"target":{"name":"Серый волк","level":4,"hp":37,"max_hp":64,"kind":3,"id":2,"life":1},
		"auto":true,"cast":{"name":names[job][0],"left_ticks":6},"skills":skills,"message":""}
func _run():
	var bg:=TextureRect.new()
	var path:="res://tests/combat_backdrop.png" if ResourceLoader.exists("res://tests/combat_backdrop.png") else "res://art/front/gate_landscape.png"
	bg.texture=load(path)
	bg.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	bg.stretch_mode=TextureRect.STRETCH_SCALE;bg.size=Vector2(1280,720)
	bg.mouse_filter=Control.MOUSE_FILTER_IGNORE
	root.add_child(bg)
	var hud=load("res://scripts/combat/combat_overlay.gd").new()
	root.add_child(hud)
	hud.auto_requested.connect(func():requests.append(0))
	hud.skill_requested.connect(func(id:int):requests.append(id))
	var badge:=Label.new();badge.text="ПРОТОТИП HUD · ТЕСТОВОЕ СОСТОЯНИЕ"
	badge.position=Vector2(820,680);badge.add_theme_font_size_override("font_size",15)
	badge.add_theme_color_override("font_color",Color("#ffe0b6"))
	badge.add_theme_constant_override("outline_size",4)
	root.add_child(badge)
	var show_frames:bool="--capture" in OS.get_cmdline_user_args()
	for j in 4:
		hud.present(snapshot(j))
		await process_frame
		if not ask(hud.target_panel.visible and hud.target_hp.text=="37 / 64","actual target hp"):return
		if not ask(hud.skill_cells[0].disabled and not hud.skill_cells[1].disabled and hud.skill_cells[3].disabled and hud.skill_cells[4].disabled,"cooldown/readiness/unlock"):return
		if not ask(hud.skill_cells[0].skill_id==(j+1)*100+1 and hud.skill_cells[0].state_lbl.text=="4.5с","stable class IDs and exact CD"):return
		if show_frames:await capture("res://../combat-%d.png"%j)
		hud.skill_cells[1].pressed.emit()
	if not ask(requests==[102,202,302,402],"only actual class skill IDs emitted"):return
	hud.auto_switch.pressed.emit()
	if not ask(requests[-1]==0 and hud.auto_state,"auto request did not mutate state"):return
	hud.set_controls_blocked(true)
	if not ask(not hud.ability_strip.visible and not hud.cast_plate.visible,"chat/map/inventory control blocking"):return
	var s:=snapshot(2);s.target={};s.cast={};s.auto=false;s.skills=[]
	hud.present(s);hud.set_controls_blocked(false)
	if not ask(not hud.target_panel.visible and not hud.cast_plate.visible and hud.skill_cells[0].disabled,"no fake target/ability state"):return
	print("COMBAT HUD PASS: four class rows, actual HP/cooldowns/unlocks, request signals and no local outcome")
	quit()
