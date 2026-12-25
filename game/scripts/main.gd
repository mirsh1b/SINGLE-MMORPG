extends Node2D
const RoomNames=preload("res://scripts/room_names.gd")
const WorldView = preload("res://scripts/world_view.gd")
const GameHud = preload("res://scripts/hud.gd")
var combat:=preload("res://scripts/combat/live_flow.gd").new()
var market:=preload("res://scripts/menu/market_flow.gd").new()
var arena:=preload("res://scripts/menu/arena_flow.gd").new()
var social:=preload("res://scripts/menu/social_flow.gd").new()
var inventory:=preload("res://scripts/inventory/inventory_panel.gd").new()
var bank_items:=preload("res://scripts/inventory/bank_items_panel.gd").new()
var services:=preload("res://scripts/service_panel.gd").new()
var expedition:=preload("res://scripts/expedition_flow.gd").new()
var save_folder_override:=""
var sim: WorldBridge
var view := WorldView.new()
var hud := GameHud.new()
var camera := Camera2D.new()
var terrain := PackedByteArray()
var biomes := PackedByteArray()
var places: Array
var rooms:Array
var room_id:=0
var market_bounds:=Rect2()
var active := false
var interact := false
var zoom_factor:=1.0
var last_tick := -1

func _ready() -> void:
	if "--verify-install" in OS.get_cmdline_user_args():
		save_folder_override=preload("res://scripts/verify_install.gd").empty_workspace()
		if save_folder_override.is_empty():get_tree().quit(4);return
		preload("res://scripts/verify_install.gd").run.call_deferred(self)
	sim = WorldBridge.new()
	terrain=sim.terrain()
	biomes=sim.regions()
	places=sim.landmarks()
	rooms=sim.interiors()
	for room in rooms:
		if room.type==1:
			market_bounds=Rect2(room.x*32,room.y*32,room.w*32,room.h*32)
	add_child(view)
	view.setup(sim.fine_terrain(),biomes,sim.buildings(),sim.surfaces(),rooms)
	add_child(camera)
	var actors:=sim.actors()
	camera.position=Vector2(actors[2],actors[3])*32
	camera.zoom=Vector2(.93,.93)
	camera.make_current()
	view.update_chunks(camera.position)
	view.update_actors(sim.actors())
	add_child(hud)
	hud.setup(terrain,places,biomes,view.tiles)
	hud.chat.trait_query=Callable(sim,"resident_traits")
	hud.map_large.set_zone_query(Callable(sim,"zone_at"))
	hud.class_chosen.connect(_choose)
	hud.path_chosen.connect(_map_travel)
	hud.action_chosen.connect(_action)
	hud.lod_chosen.connect(_toggle_lod)
	hud.ui.add_child(inventory);inventory.hide();inventory.closed.connect(inventory.hide);inventory.action_requested.connect(_inventory_action)
	hud.ui.add_child(services)
	services.command.connect(_service_command)
	hud.ui.add_child(bank_items);bank_items.hide();bank_items.closed.connect(bank_items.hide)
	bank_items.action_requested.connect(_bank_action)
	services.vault_requested.connect(func():
		var snapshot:=sim.inventory_state()
		if snapshot.get("bankAllowed",false):services.hide();bank_items.setup(snapshot);bank_items.show())
	market.setup(self)
	arena.setup(self)
	social.setup(self)
	combat.setup(self)
	expedition.setup(self,save_folder_override)
	hud.map_large.destination_selected.connect(func(p): hud.map_large.set_route(sim.preview_route(p)))
	_refresh()

func _choose(job:int) -> void:
	# Kept for scripted regression harnesses; the production gate creates a named slot.
	active=sim.choose_class(job)
	if active:expedition.gate.hide()
	_refresh()

func _toggle_lod()->void:
	if active and not hud.wants_map() and not hud.chat.expanded:zoom_factor=1.16 if view.tactical else .64

func _map_travel(tile:Vector2) -> void:
	if sim.travel(tile):
		hud._toggle_map()

func _action(which:int) -> void:
	if not active or hud.wants_map() or hud.chat.expanded or services.visible or market.panel.visible or social.is_open():return
	if which==0:
		if sim.technique():
			hud.line("Герой: "+["Рывок","Лёгкий шаг","Тайная поступь","Боевой натиск"][int(sim.actors()[1])])
		else:hud.line("Приём пока недоступен.")
	if which==1:_use_context()

func _bank_action(action:String,payload:Dictionary)->void:
	var result:=sim.inventory_action(action,payload)
	var snap:=sim.inventory_state()
	if not snap.get("bankAllowed",false):bank_items.hide();return
	bank_items.apply_snapshot(snap)
	if result==0:expedition.save_now()
	else:bank_items.show_error("Операция недоступна. Проверьте ячейку, количество и свободное место.")

func _inventory_action(action:String,payload:Dictionary)->void:
	var code:=sim.inventory_action(action,payload)
	inventory.apply_snapshot(sim.inventory_state())
	if code==0:expedition.save_now()
	else:inventory.show_error({2:"Предмет уже изменился.",6:"Нет свободного места.",7:"Не подходит этому классу.",9:"Нельзя менять снаряжение в бою."}.get(code,"Сейчас действие недоступно."))

func _unhandled_input(event:InputEvent) -> void:
	if active and not services.visible and not market.panel.visible and not arena.panel.visible and not bank_items.visible and not social.is_open() and not hud.wants_map() and not hud.chat.expanded and event is InputEventKey and event.pressed and not event.echo and event.keycode==KEY_I:
		if inventory.visible:inventory.hide()
		else:inventory.setup(sim.inventory_state());inventory.show()
		get_viewport().set_input_as_handled();return
	if market.panel.visible or arena.panel.visible or inventory.visible or bank_items.visible or social.is_open():return
	if not active or services.visible:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		if hud.chat.expanded:return
		if event.keycode in [KEY_ENTER,KEY_KP_ENTER] and not hud.wants_map():
			hud.chat.open();get_viewport().set_input_as_handled();return
		if combat.input_key(event.keycode):
			get_viewport().set_input_as_handled();return
		if event.keycode==KEY_F10:
			expedition.return_to_gate();get_viewport().set_input_as_handled();return
		if event.keycode == KEY_M:
			hud._toggle_map()
			get_viewport().set_input_as_handled()
		if event.keycode==KEY_Z and not hud.wants_map():
			_toggle_lod()
			get_viewport().set_input_as_handled()
		if event.keycode==KEY_Q:_action(0)
		if event.keycode == KEY_E and not hud.wants_map():
			_use_context()
	if event is InputEventMouseButton and event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN] and not hud.wants_map() and not hud.chat.expanded:
		zoom_factor=clampf(zoom_factor*(1.12 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1.0/1.12),0.60,1.58)
		get_viewport().set_input_as_handled()
	if event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_LEFT and not hud.wants_map() and not hud.chat.expanded:
		var click:=get_global_mouse_position()/32
		if not sim.combat_select(click):sim.travel(click)

func _process(delta:float) -> void:
	expedition.advance(delta)
	social.update(sim.ticks())
	combat.sync_block()
	if active:
		var d:=Vector2.ZERO
		if not hud.wants_map() and not hud.chat.expanded and not services.visible and not inventory.visible and not market.panel.visible and not arena.panel.visible and not bank_items.visible and not social.is_open():
			d.x=float(Input.is_physical_key_pressed(KEY_D) or Input.is_physical_key_pressed(KEY_RIGHT))-float(Input.is_physical_key_pressed(KEY_A) or Input.is_physical_key_pressed(KEY_LEFT))
			d.y=float(Input.is_physical_key_pressed(KEY_S) or Input.is_physical_key_pressed(KEY_DOWN))-float(Input.is_physical_key_pressed(KEY_W) or Input.is_physical_key_pressed(KEY_UP))
		sim.advance(delta,d.normalized() if d.length()>1 else d,interact)
		interact=false
		if sim.ticks() != last_tick:
			_refresh()
	# Widen the view on the approach. At default zoom, frame both the
	# door and the back counter. Zooming in hands focus back to the hero.
	var focus:=view.player_pos()
	var framing:=0.0
	if market_bounds.has_area() and not arena.space and not view.tactical:
		var gap:=focus.distance_to(focus.clamp(market_bounds.position,market_bounds.end))
		framing=(1.0-smoothstep(0.0,170.0,gap))*(1.0-smoothstep(1.0,1.25,zoom_factor))
		focus=focus.lerp(market_bounds.get_center(),framing*.94)
	camera.position=camera.position.lerp(focus,1-exp(-5.0*delta))
	var here:=view.player_pos()/32.0
	var near_bridge:=clampf(1.0-here.distance_to(Vector2(1164,772))/45.0,0.0,1.0)
	view.set_tactical(zoom_factor<.82)
	var view_scale:=clampf(lerpf(.93,.74,near_bridge)*zoom_factor,.56,1.46)
	view_scale=lerpf(view_scale,.90*zoom_factor,framing)
	camera.zoom=camera.zoom.lerp(Vector2.ONE*view_scale,1-exp(-4.0*delta))
	hud.map_small.visible_tiles=get_viewport_rect().size/(32.0*camera.zoom)
	view.update_chunks(camera.position)

func _refresh() -> void:
	last_tick=sim.ticks()
	var data:=sim.actors()
	combat.refresh()
	arena.refresh()
	market.refresh(last_tick)
	view.update_actors(data,arena.state.get("actors",{}))
	var p:=Vector2(data[2],data[3])
	view.update_creatures(sim.creatures_near(p,48.0),int(data[6]))
	var x:=clampi(floori(p.x/8),0,287)
	var y:=clampi(floori(p.y/8),0,191)
	var near:=""
	for site in places:
		if p.distance_to(site.position)<1.7: near=site.name;break
	hud.skill_time(sim.cooldown())
	hud.update_state(data,biomes[y*288+x],last_tick,near)
	if x>=142 and x<=149 and y>=95 and y<=97 and view.tiles[floori(p.y)*2304+floori(p.x)]==7:
		hud.region_name.text="ВОЛЧИЙ МОСТ";hud.chat.region="Волчий мост"
	var active_room:=0
	var kind:=-1
	for room:Dictionary in rooms:
		if Rect2(room.x,room.y,room.w,room.h).has_point(p):
			active_room=int(room.id);kind=int(room.type);break
	if active_room!=room_id:
		room_id=active_room
		if room_id:hud.banner.enter(kind)
		else:hud.banner.leave()
	if arena.space:
		hud.region_name.text="АРЕНА · 1 НА 1";hud.chat.region="Арена"
	if kind>=0:
		hud.region_name.text=RoomNames.title(kind).to_upper()
		hud.chat.region=RoomNames.title(kind)
	var service:=sim.service_status()
	if not service.is_empty():
		hud.notice.text="E   "+["Поговорить с трактирщицей","Поговорить с банкиром","Занять место"][int(service.kind)]
	if sim.market_near():hud.notice.text="E   Торговать"
	var drop:=combat.nearest_drop()
	if not drop.is_empty():hud.notice.text="E   Поднять: "+str(drop.name)
	if services.visible:
		if service.is_empty():services._dismiss()
		elif bool(service.open)!=bool(services.state.open):services.present(service)

func _use_context()->void:
	if sim.market_near():market.open();return
	if arena.state.get("atRegistrar",false):arena.open();return
	if combat.pickup():return
	var data:=sim.service_status()
	if data.is_empty():
		interact=true
	else:services.present(data)

func _service_command(action:int,amount:int)->void:
	if not active or not services.visible:return
	var previous:Dictionary=services.state
	var current:=sim.service_status()
	if current.is_empty() or current.station!=previous.station:
		services._dismiss();return
	var result:=sim.service_action(int(previous.station),action,amount,int(previous.serial))
	var after:=sim.service_status()
	if after.is_empty():services._dismiss();return
	var errors:=["Готово.","Проверьте количество.","Запрос устарел.","Сейчас закрыто.","Подойдите ближе.","Сотрудник не на месте.","Не хватает золота.","Нет такого количества.","Недостаточно на счету.","Место занято или запас полон.","Слишком большая сумма.","Вы не отдыхаете.","Вы уже отдыхаете.","Недоступно."]
	after.message=errors[clampi(result,0,errors.size()-1)]
	services.present(after)
	if result==0:expedition.save_now()
	_refresh()


func _notification(what:int)->void:
	if what==NOTIFICATION_WM_CLOSE_REQUEST and is_instance_valid(sim) and active and expedition.world!=null:
		expedition.save_now()
