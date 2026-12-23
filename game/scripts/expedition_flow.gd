extends RefCounted
const Gate=preload("res://scripts/front/expedition_gate.gd")
const Store=preload("res://scripts/world_store.gd")
var store:=Store.new()
var gate:=Gate.new()
var world
var timer:=0.0
func setup(scene,base:String="")->void:
	world=scene;store.configure(base)
	world.hud.ui.add_child(gate)
	gate.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	gate.create_requested.connect(_create)
	gate.enter_requested.connect(_enter)
	world.hud.selection.hide()
	var ok:=store.restore(world.sim)
	gate.setup(world.sim.character_slots(),world.sim.actors().size()/18-1)
	if not ok:gate.show_error(store.last_error)
func _create(slot:int,title:String,job:int)->void:
	if store.blocked:gate.show_error(store.last_error);return
	var before:Dictionary=world.sim.snapshot()
	if not world.sim.create_slot(slot,title,job):gate.show_error("Имя недоступно или слот уже занят.");return
	if not save_now():
		world.sim.restore_snapshot(before);gate.show_error(store.last_error);return
	gate.apply_slots(world.sim.character_slots())
func _enter(slot:int)->void:
	if store.blocked:gate.show_error(store.last_error);return
	if not world.sim.enter_slot(slot):gate.show_error("Не удалось открыть персонажа. Сохранение не менялось.");return
	world.combat.fx.clear();world.combat.receipt=0
	world.active=true;world.hud.ready_to_play=true;world.hud.selection.hide();gate.hide()
	var rows:Array=world.sim.character_slots()
	var tex=world.hud.portrait.texture as AtlasTexture;tex.region=Rect2(0,int(rows[slot].job)*48,40,48)
	world.view.player_caption=world.sim.player_name()
	world._refresh();world.camera.position=world.view.player_pos()
	save_now()
func return_to_gate()->void:
	if not world.active or not world.sim.leave_slot():return
	world.combat.fx.clear()
	world.active=false;world.services.hide();world.hud.map_layer.hide();world.hud.ready_to_play=false
	save_now();world.hud.selection.hide();gate.show()
	gate.setup(world.sim.character_slots(),world.sim.actors().size()/18-1)
func save_now()->bool:
	var ok:bool=store.persist(world.sim)
	if not ok and world.active:world.hud.line(store.last_error)
	return ok
func advance(delta:float)->void:
	if not world.active:return
	timer+=delta
	if timer>=15.0:
		timer=0.0;save_now()
