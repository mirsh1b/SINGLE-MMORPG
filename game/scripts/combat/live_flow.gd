extends RefCounted
const Overlay=preload("res://scripts/combat/combat_overlay.gd")
const Names=preload("res://scripts/resident_names.gd")
var fx:=preload("res://scripts/combat/combat_fx.gd").new()
var boss_warning:=preload("res://scripts/combat/boss_warning.gd").new()
var telegraph:=preload("res://scripts/combat/spatial_telegraph.gd").new()
var hud:=Overlay.new()
var world
var data:Dictionary={}
var receipt:=0
var notice:=""
var until:=0
func setup(scene)->void:
	world=scene;world.add_child(boss_warning);world.add_child(telegraph);world.add_child(fx);world.hud.ui.add_child(hud);hud.hide()
	hud.auto_requested.connect(func():world.sim.combat_auto())
	hud.skill_requested.connect(func(id:int):world.sim.combat_cast(id))
func sync_block()->bool:
	var b:bool=not world.active or world.inventory.visible or world.market.panel.visible or world.arena.panel.visible or world.bank_items.visible or world.services.visible or world.hud.wants_map() or world.hud.chat.expanded or world.social.is_open()
	hud.visible=not b;telegraph.visible=not b
	if b:boss_warning.clear()
	return b
func refresh()->void:
	if sync_block():return
	data=world.sim.combat_state()
	fx.present(data.get("visuals",[]),world.sim.ticks(),int(data.get("player",{}).get("space",0)))
	boss_warning.present(data.get("boss_warnings",[]),world.sim.ticks(),int(data.get("player",{}).get("space",0)))
	telegraph.present(data.get("telegraphs",[]),world.sim.ticks(),int(data.get("player",{}).get("space",0)))
	var target:Dictionary=data.get("target",{})
	if target.get("kind")==2:target.name=Names.label(int(target.id))
	var tick:int=world.sim.ticks()
	for e:Dictionary in data.get("events",[]):
		if e.id<=receipt:continue
		receipt=e.id
		if e.kind==9 and e.outgoing:
			notice={1:"Нет цели",4:"Эту цель нельзя атаковать",5:"Цель вне досягаемости",6:"Цель не видна",7:"Не хватает энергии",8:"Умение восстанавливается",9:"Уже выполняется действие",13:"Требуется подходящее оружие"}.get(int(e.reason),"Действие прервано")
			until=tick+14
		elif e.kind==4 and e.amount>0:
			notice=("Урон: %d" if e.outgoing else "Получен урон: %d")%e.amount;until=tick+9
	data.message=notice if tick<until else ""
	hud.present(data)
func input_key(code:int)->bool:
	if sync_block():return false
	if code==KEY_TAB:world.sim.combat_cycle();return true
	if code==KEY_F:world.sim.combat_auto();return true
	if code>=KEY_1 and code<=KEY_5:
		var list:Array=data.get("skills",[])
		var i:=code-KEY_1
		if i<list.size():world.sim.combat_cast(int(list[i].id))
		return true
	return false
func nearest_drop()->Dictionary:
	var best:=1.51;var result:Dictionary={}
	for drop:Dictionary in data.get("drops",[]):
		var d:float=(world.view.player_pos()/32.0).distance_to(drop.pos)
		if d<best:best=d;result=drop
	return result
func pickup()->bool:
	var drop:=nearest_drop()
	if drop.is_empty():return false
	var err:int=world.sim.loot_claim(drop.id,drop.life)
	world.hud.line(("Получено: %s ×%d"%[drop.name,drop.qty]) if err==0 else "Не удалось поднять добычу.")
	if err==0:world.expedition.save_now()
	return true
