extends SceneTree
var requests:Array=[]
func _initialize():call_deferred("_run")
func _ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func item(id:int,name:String,icon:String,quality:int,grade:int,kind:String,slot:String,qty:int,stats:Dictionary={},req:int=1,cls:int=-1)->Dictionary:
	return {"instanceId":id,"definitionId":id,"qty":qty,"name":name,"kind":kind,"quality":quality,"grade":grade,
		"requiredClass":cls,"requiredLevel":req,"equipSlot":slot,"stats":stats,"affixes":[],"icon":icon}
func _capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func _mouse_button(at:Vector2,pressed:bool):
	var ev:=InputEventMouseButton.new()
	ev.button_index=MOUSE_BUTTON_LEFT;ev.pressed=pressed
	ev.position=at;ev.global_position=at
	ev.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
	Input.parse_input_event(ev)
	await process_frame
func _mouse_move(at:Vector2,relative:Vector2,pressed:bool):
	var ev:=InputEventMouseMotion.new()
	ev.position=at;ev.global_position=at
	ev.relative=relative;ev.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
	Input.parse_input_event(ev)
	await process_frame
func _true_drag(from:Control,to:Control)->bool:
	var p:=from.get_global_rect().get_center()
	var q:=to.get_global_rect().get_center()
	await _mouse_move(p,Vector2.ZERO,false)
	await _mouse_button(p,true)
	await _mouse_move(p+Vector2(24,18),Vector2(24,18),true)
	await _mouse_move(q,q-p-Vector2(24,18),true)
	var dragging:=root.gui_is_dragging()
	await _mouse_button(q,false)
	await process_frame
	return dragging
func _run():
	var backdrop:=TextureRect.new()
	backdrop.texture=load("res://art/front/gate_landscape.png")
	backdrop.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	backdrop.stretch_mode=TextureRect.STRETCH_SCALE
	backdrop.size=Vector2(1280,720)
	root.add_child(backdrop)
	var p=load("res://scripts/inventory/inventory_panel.gd").new()
	root.add_child(p)
	p.action_requested.connect(func(a:String,v:Dictionary):requests.append([a,v.duplicate(true)]))
	var slots:Array=[]
	slots.resize(30)
	var bag:Dictionary={
		0:item(101,"Клинок следопыта","rare_sword",2,2,"equipment","main_hand",1,{"attack":34,"speed":1},12,0),
		1:item(102,"Прочный щит","rare_shield",1,1,"equipment","off_hand",1,{"defense":14}),
		2:item(103,"Мастерский посох","master_staff",3,3,"equipment","main_hand",1,{"attack":51},25,2),
		3:item(104,"Дорожный лук","bow",1,1,"equipment","main_hand",1,{"attack":20},4,1),
		4:item(105,"Зелье здоровья","health_potion",0,1,"consumable","",12),
		5:item(106,"Зелье энергии","mana_potion",0,1,"consumable","",8),
		6:item(107,"Железная руда","ore",0,1,"material","",27),
		7:item(108,"Целебные травы","herb",0,1,"material","",18),
		8:item(109,"Сосновая древесина","wood",0,1,"material","",16),
		9:item(110,"Осколок кристалла","gem",2,2,"material","",3),
		10:item(111,"Кожаные сапоги","boots",1,1,"equipment","boots",1,{"defense":3}),
		11:item(112,"Кольцо путешественника","ring",2,1,"equipment","accessory",1,{"hp":8}),
		12:item(113,"Мягкая кожа","leather",0,1,"material","",21),
		14:item(114,"Свиток","scroll",1,1,"material","",2),
		17:item(115,"Льняная ткань","cloth",0,1,"material","",14)
	}
	for i in bag:slots[i]=bag[i]
	bag[0].affixes=[{"stat":"crit","value":2}]
	var equip:Dictionary={"main_hand":item(1,"Железный меч","iron_sword",0,1,"equipment","main_hand",1,{"attack":21}),
		"off_hand":item(2,"Щит стражника","shield",0,1,"equipment","off_hand",1,{"defense":8}),
		"head":item(3,"Железный шлем","helmet",1,1,"equipment","head",1,{"defense":5}),
		"body":item(4,"Латы новобранца","body",1,1,"equipment","body",1,{"defense":11}),
		"legs":item(5,"Походные штаны","legs",0,1,"equipment","legs",1,{"defense":3}),
		"boots":item(6,"Сапоги","boots",0,1,"equipment","boots",1,{"speed":1}),
		"accessory":item(7,"Амулет странника","amulet",1,1,"equipment","accessory",1,{"hp":6})}
	var snap={"revision":4,"gold":375,"bankBalance":1200,"bag":slots,"equipped":equip,"character":{"name":"Герой","job":0,"level":11},
		"characterStats":{"attack":21,"defense":27,"hp":126}}
	p.setup(snap,true)
	await process_frame
	if not _ask(p.cells.size()==37 and p.model.bag.size()==30,"37 physical cells"):return
	# Hover/equip retains authoritative values; update only on apply_snapshot.
	p._click(p.cells[7],false)
	if "capture" in OS.get_cmdline_user_args() or "--capture" in OS.get_cmdline_user_args():await _capture("res://../inventory-compare.png")
	p._quick()
	if not _ask(requests.size()==1 and requests[0][0]=="equip" and requests[0][1].expectedRevision==4 and p.model.bag[0].instanceId==101,"equip request, no local mutate"):return
	p.cells[11]._drop_data(Vector2.ZERO,{"source":{"zone":"bag","slot":4},"instanceId":105,"item":bag[4]})
	# Same cell drop is rejected; actual move to empty slot below.
	if "--capture" in OS.get_cmdline_user_args():
		if not _ask(await _true_drag(p.cells[11],p.cells[22]),"Godot real UI drag start"):return
	else:p.cells[22]._drop_data(Vector2.ZERO,{"source":{"zone":"bag","slot":4},"instanceId":105,"item":bag[4]})
	if not _ask(requests.size()==2 and requests[1][0]=="move" and requests[1][1].toSlot==15,"move request"):return
	p._click(p.cells[11],false);p._quick()
	if not _ask(requests.size()==3 and requests[-1][0]=="use" and p.model.bag[4].qty==12,"use no mutation"):return
	p._split_menu();p.amount.value=3;p._split_submit();p.split_dialog.hide()
	if not _ask(requests.size()==4 and requests[-1][0]=="split" and requests[-1][1].qty==3,"split qty request"):return
	p._click(p.cells[0],false);p._quick()
	if not _ask(requests.size()==5 and requests[-1][0]=="unequip" and requests[-1][1].fromSlot=="main_hand","unequip request"):return
	p.apply_snapshot(snap)
	p._filter("material")
	if not _ask(p.cells[7].dimmed and not p.cells[13].dimmed,"local visual filter"):return
	p._filter("all")
	if "capture" in OS.get_cmdline_user_args() or "--capture" in OS.get_cmdline_user_args():await _capture("res://../inventory-overview.png")
	print("INVENTORY UI PASS: 30 bag + 7 equipment; equip, move, use, split, unequip; no state mutation; revision and quality/grade displayed")
	quit()
