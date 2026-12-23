extends RefCounted
const Menu=preload("res://scripts/menu/mmo_menu.gd")
const Names=preload("res://scripts/resident_names.gd")
var menu:=Menu.new()
var world
var seen:=-1
func setup(scene)->void:
	world=scene;world.hud.ui.add_child(menu);menu.hide()
	menu.action_requested.connect(_action)
func is_open()->bool:return menu.has_open_panel()
func update(tick:int)->void:
	var blocked:bool=not world.active or world.hud.wants_map() or world.expedition.gate.visible or world.hud.chat.expanded or world.services.visible or world.inventory.visible or world.market.panel.visible or world.arena.panel.visible or world.bank_items.visible
	if menu.blocked!=blocked:menu.set_blocked(blocked)
	menu.visible=not blocked
	if not blocked and seen<0:_refresh()
	if not blocked and menu.has_open_panel() and (seen<0 or tick-seen>=10):_refresh()
func _refresh()->void:
	var leaders:Array=[]
	var ratings:Dictionary=world.sim.ranking_stats()
	var data:PackedFloat32Array=world.sim.actors()
	for p in range(0,data.size(),18):
		var id:=int(data[p])
		var row:Dictionary=ratings.get(id,{})
		row.merge({"id":id,"name":world.sim.player_name() if id==1 else Names.label(id),"job":int(data[p+1]),"level":int(data[p+6]),"xp":int(data[p+11]),"isPlayer":id==1})
		leaders.append(row)
	menu.present({"leaders":leaders,"playerId":1,"availability":{"arena":true},"guild":{"available":false}})
	seen=world.sim.ticks()
func _action(key:String)->void:
	if not world.active:return
	match key:
		"leaderboard","guild":_refresh()
		"character","inventory":
			world.inventory.setup(world.sim.inventory_state());world.inventory.show()
		"map":world.hud._toggle_map()
		"arena":world.arena.open()
