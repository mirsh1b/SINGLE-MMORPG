extends RefCounted
const PanelUI=preload("res://scripts/menu/arena_panel.gd")
const Names=preload("res://scripts/resident_names.gd")
const Stage=preload("res://scripts/arena_stage.gd")
const Board=preload("res://scripts/menu/arena_scoreboard.gd")
var panel:=PanelUI.new()
var stage:=Stage.new()
var scoreboard:=Board.new()
var world
var state:Dictionary={}
var space:=0
func setup(scene)->void:
	world=scene;world.hud.ui.add_child(panel);panel.hide();world.add_child(stage);stage.z_index=-1;stage.hide()
	panel.queue_requested.connect(func():command(true))
	panel.cancel_requested.connect(func():command(false))
	world.hud.ui.add_child(scoreboard);scoreboard.setup(scene)
	panel.report_requested.connect(func():
		panel.hide();scoreboard.show_recent())
func command(join:bool)->void:
	var ok:bool=world.sim.arena_join() if join else world.sim.arena_cancel()
	refresh()
	if not ok:panel.show_error("Не удалось изменить заявку. Подойдите к стойке или проверьте состояние очереди.")
	else:world.expedition.save_now()
func open()->void:
	if not world.active:return
	refresh();panel.show();panel.present(state)
func refresh()->void:
	state=world.sim.arena_state()
	world.hud.map_small.instance_data=state
	if state.has("match"):state.match.opponentName=Names.label(int(state.match.opponentId))
	var previous:=space;space=int(state.get("space",0))
	stage.visible=space!=0
	scoreboard.present(state)
	if space:
		stage.position=Vector2(state.origin)*32
		world.hud.region_name.text="АРЕНА · 1 НА 1"
		world.hud.chat.region="Арена"
		if world.combat.hud.target_note!=null:world.combat.hud.target_note.text="ЛКМ · цель | Tab · табло"
	if state.get("atRegistrar",false):world.hud.notice.text="E   Регистрация на арену"
	if space!=previous:
		if space:panel.hide()
		var a:PackedFloat32Array=world.sim.actors();var pos:=Vector2(a[2],a[3])*32
		world.camera.position=pos;world.camera.reset_smoothing();world.camera.force_update_scroll()
		if world.view.avatars.has(1):world.view.avatars[1].position=pos
	if panel.visible:panel.present(state)
