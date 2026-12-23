extends RefCounted
const MarketPanel=preload("res://scripts/menu/market_panel.gd")
const Names=preload("res://scripts/resident_names.gd")
var panel:=MarketPanel.new()
var world
func setup(scene)->void:
	world=scene;world.hud.ui.add_child(panel);panel.hide()
	panel.action_requested.connect(_command)
func snapshot()->Dictionary:
	var data:Dictionary=world.sim.market_state()
	for row:Dictionary in data.get("listings",[]):
		if not row.has("sellerName"):row.sellerName=Names.label(int(row.sellerOwnerId))
	return data
func open()->void:
	if not world.active or not world.sim.market_near():return
	panel.setup(snapshot());panel.show()
func refresh(tick:int)->void:
	if not panel.visible:return
	if not world.sim.market_near():panel.hide();return
	if tick%5==0:panel.present(snapshot())
func _command(action:String,payload:Dictionary)->void:
	var result:int=world.sim.market_action(action,payload)
	var data:=snapshot()
	if not data.get("marketAllowed",false):panel.hide();return
	panel.acknowledge(data)
	if result==0:world.expedition.save_now()
	else:panel.show_error({2:"Лот или сумка изменились.",5:"Сумка заполнена.",6:"Не хватает золота.",8:"Цена изменилась."}.get(result,"Сделка не состоялась."))
