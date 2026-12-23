extends Control
## Thin authority adapter: every action emits request; only apply_snapshot
## changes the displayed inventory. No gold, stacks or gear are mutated here.
signal action_requested(action:String,payload:Dictionary)
signal closed
const S:=preload("res://scripts/front/front_style.gd")
const A:=preload("res://scripts/inventory/inventory_art.gd")
const Cell:=preload("res://scripts/inventory/item_cell.gd")
const Card:=preload("res://scripts/inventory/item_detail.gd")
const BASE:=Vector2(1280,720)
var model:Dictionary={}
var prototype:=false
var ready_ui:=false
var stage:Control
var pane:Panel
var body:Panel
var bag_panel:Panel
var tooltip:Panel
var title:Label
var status:Label
var capacity:Label
var money:Label
var bank_money:Label
var equip_name:Label
var cells:Array[Control]=[]
var selected:Control
var hover_cell:Control
var use_button:Button
var split_button:Button
var compare_button:Button
var filter_buttons:Array[Button]=[]
var filters:=["all","equipment","consumable","material"]
var current_filter:="all"
var compare:=true
var current_job:=0
var current_level:=1
var split_dialog:ConfirmationDialog
var amount:SpinBox
var split_target:Dictionary={}

func setup(snapshot:Dictionary,is_prototype:bool=false)->void:
	prototype=is_prototype
	if not ready_ui:_build()
	apply_snapshot(snapshot)

func apply_snapshot(snapshot:Dictionary)->void:
	var keep_id:int=int(selected.item.get("instanceId",0)) if is_instance_valid(selected) else 0
	model=snapshot.duplicate(true)
	if not ready_ui:return
	var hero:Dictionary=model.get("character",{})
	current_job=clampi(int(hero.get("job",model.get("job",0))),0,2)
	current_level=maxi(1,int(hero.get("level",model.get("level",1))))
	title.text="ИНВЕНТАРЬ   ·   "+str(hero.get("name",model.get("name","Герой")))
	status.text=""
	_rebuild_cells()
	if keep_id!=0:
		for c in cells:
			if int(c.item.get("instanceId",0))==keep_id and not c.dimmed:
				_click(c,false);break

func show_error(message:String)->void:
	if is_instance_valid(status):status.text=message

func _fit()->void:
	if not is_instance_valid(stage):return
	var screen:=size
	if screen.x<1:return
	var n:=minf(screen.x/BASE.x,screen.y/BASE.y)
	stage.position=(screen-BASE*n)*.5
	stage.scale=Vector2.ONE*n

func _build()->void:
	ready_ui=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage=Control.new()
	stage.size=BASE
	stage.mouse_filter=Control.MOUSE_FILTER_IGNORE
	add_child(stage)
	pane=S.pane(stage,Rect2(48,64,930,592),Color("#14282cf7"),S.BORDER)
	pane.mouse_filter=Control.MOUSE_FILTER_STOP
	title=S.label(pane,Rect2(21,12,688,42),"ИНВЕНТАРЬ",29,S.GOLD)
	title.clip_text=true
	var close:=S.button(pane,Rect2(864,14,47,38),"×",false)
	close.pressed.connect(func():hide();closed.emit())
	S.line(pane,Vector2(20,65),890)
	body=S.pane(pane,Rect2(17,81,336,433),Color("#193438"))
	bag_panel=S.pane(pane,Rect2(366,81,548,433),Color("#193438"))
	S.label(pane,Rect2(21,520,340,32),"Перетащите предмет в нужную ячейку",13,S.SOFT)
	status=S.label(pane,Rect2(21,566,888,20),"",14,Color("#f49d81"))
	status.clip_text=true
	use_button=S.button(pane,Rect2(366,524,172,40),"Действие",true)
	split_button=S.button(pane,Rect2(546,524,170,40),"Разделить",false)
	compare_button=S.button(pane,Rect2(724,524,190,40),"Сравнение: вкл",false,true)
	use_button.pressed.connect(_quick)
	split_button.pressed.connect(_split_menu)
	compare_button.pressed.connect(func():compare=not compare;compare_button.text="Сравнение: вкл" if compare else "Сравнение: выкл";S.paint_button(compare_button,false,compare);_refresh_tooltip())
	tooltip=Card.new()
	tooltip.position=Vector2(995,128)
	tooltip.size=Vector2(272,300)
	tooltip.mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage.add_child(tooltip)
	tooltip.hide()
	var hint:=S.pane(stage,Rect2(995,64,272,48),Color("#1a3b37"),S.BORDER)
	S.label(hint,Rect2(9,0,254,48),"I  ·  ЭКИПИРОВКА",15,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	if prototype:
		var demo:=S.pane(stage,Rect2(995,620,272,36),Color("#623f37"),Color("#e4a77d"))
		S.label(demo,Rect2(5,0,262,36),"ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ",13,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
	split_dialog=ConfirmationDialog.new()
	split_dialog.title="Разделить стопку"
	split_dialog.min_size=Vector2i(320,130)
	var controls:=VBoxContainer.new()
	var text:=Label.new();text.text="Количество в новой стопке"
	controls.add_child(text)
	amount=SpinBox.new();amount.min_value=1;amount.step=1
	controls.add_child(amount)
	split_dialog.add_child(controls)
	add_child(split_dialog)
	split_dialog.confirmed.connect(_split_submit)
	resized.connect(_fit)
	call_deferred("_fit")

func _wipe(node:Control)->void:
	for child in node.get_children():
		node.remove_child(child);child.queue_free()

func _slot(parent:Control,at:Vector2,z:String,i:int,key:String,entry:Dictionary,empty_text:String="")->Control:
	var c:=Cell.new()
	c.position=at
	c.size=Vector2(61,61)
	parent.add_child(c)
	c.setup(z,i,key,entry,empty_text)
	c.hovered.connect(_hover)
	c.unhovered.connect(_unhover)
	c.left.connect(_click)
	c.right.connect(_right)
	c.dropped.connect(_drop)
	cells.append(c)
	return c

func _entry(v:Variant)->Dictionary:
	return v if v is Dictionary else {}

func _rebuild_cells()->void:
	selected=null;hover_cell=null;cells.clear();filter_buttons.clear()
	_wipe(body);_wipe(bag_panel)
	var equip:Dictionary=model.get("equipped",{})
	S.label(body,Rect2(15,9,306,30),"СНАРЯЖЕНИЕ",18,S.GOLD)
	S.label(body,Rect2(16,39,302,24),"%s  ·  ур. %d"%[A.CLASSES[current_job],current_level],15,S.SOFT)
	var portrait:=S.pane(body,Rect2(91,76,151,207),Color("#10292c"),S.BORDER)
	S.portrait(portrait,Rect2(12,9,127,162),current_job)
	S.label(portrait,Rect2(3,175,145,26),"Уровень %d"%current_level,15,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	var positions:=[Vector2(15,76),Vector2(259,76),Vector2(15,154),Vector2(259,154),Vector2(15,232),Vector2(259,232),Vector2(138,310)]
	var short:=[ "Оружие","Щит","Шлем","Доспех","Ноги","Обувь","Аксесс."]
	for i in A.GEAR.size():
		var key:String=A.GEAR[i]
		var item:=_entry(equip.get(key,null))
		_slot(body,positions[i],"equipment",-1,key,item,short[i])
		S.label(body,Rect2(positions[i]+Vector2(-7,61),Vector2(75,14)),short[i],10,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	var stats:Dictionary=model.get("characterStats",{})
	var summary:=""
	for key in stats:
		if summary.length()>42:break
		if not summary.is_empty():summary+=" · "
		summary+="%s %s"%[A.display_stat(str(key)),str(stats[key])]
	S.label(body,Rect2(14,390,306,31),summary,13,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER).clip_text=true
	S.label(bag_panel,Rect2(16,9,220,32),"РЮКЗАК",18,S.GOLD)
	capacity=S.label(bag_panel,Rect2(251,10,280,29),"",16,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	var bag:Array=model.get("bag",[])
	var used:=0
	for v in bag:
		if v is Dictionary and not v.is_empty():used+=1
	capacity.text="%d / 30 ячеек"%used
	var names:=["Все","Шмот","Расход.","Ресурсы"]
	for i in 4:
		var f:=S.button(bag_panel,Rect2(16+i*130,45,123,33),names[i],false,filters[i]==current_filter)
		filter_buttons.append(f)
		f.pressed.connect(func():_filter(filters[i]))
	for i in 30:
		var item:=_entry(bag[i]) if i<bag.size() else {}
		_slot(bag_panel,Vector2(16+(i%6)*86,88+(i/6)*65),"bag",i,"",item)
	money=S.label(bag_panel,Rect2(16,411,260,20),"Золото  %d"%int(model.get("gold",0)),16,S.GOLD)
	bank_money=S.label(bag_panel,Rect2(279,411,250,20),"Банк  %d"%int(model.get("bankBalance",0)),15,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	# If actual authority supplies weight, render it; MVP has no weight rule.
	if model.has("weight") and model.has("weightLimit"):
		capacity.text+="   %s/%s кг"%[str(model.weight),str(model.weightLimit)]
	_filter(current_filter)
	_refresh_actions()
	_refresh_tooltip()

func _filter(key:String)->void:
	current_filter=key
	for i in filter_buttons.size():S.paint_button(filter_buttons[i],false,filters[i]==key)
	for cell in cells:
		cell.dimmed=cell.zone=="bag" and key!="all" and not cell.item.is_empty() and str(cell.item.get("kind",""))!=key
		cell.queue_redraw()
	if is_instance_valid(selected) and selected.dimmed:
		selected.selected=false;selected.queue_redraw();selected=null
	if is_instance_valid(hover_cell) and hover_cell.dimmed:hover_cell=null
	_refresh_actions();_refresh_tooltip()

func _hover(cell:Control)->void:
	if cell.dimmed:return
	hover_cell=cell
	_refresh_tooltip()

func _unhover(cell:Control)->void:
	if hover_cell==cell:hover_cell=null
	_refresh_tooltip()

func _click(cell:Control,twice:bool)->void:
	if cell.dimmed:return
	if is_instance_valid(selected):
		selected.selected=false;selected.queue_redraw()
	selected=cell;cell.selected=true;cell.queue_redraw()
	_refresh_actions();_refresh_tooltip()
	if twice:_quick()

func _right(cell:Control)->void:
	if cell.dimmed:return
	_click(cell,false)
	_quick()

func _refresh_tooltip()->void:
	var focus:=hover_cell if is_instance_valid(hover_cell) else selected
	if not is_instance_valid(focus) or focus.item.is_empty():
		tooltip.hide()
		return
	var current:Dictionary=_entry(model.get("equipped",{}).get(str(focus.item.get("equipSlot","")),null))
	tooltip.display(focus.item,current,compare and focus.zone=="bag",current_job,current_level)
	tooltip.position.y=minf(128,710-tooltip.size.y)

func _refresh_actions()->void:
	var entry:Dictionary=selected.item if is_instance_valid(selected) else {}
	use_button.disabled=entry.is_empty()
	split_button.disabled=entry.is_empty() or int(entry.get("qty",1))<2 or not is_instance_valid(selected) or selected.zone!="bag"
	if entry.is_empty():use_button.text="Действие";return
	if selected.zone=="equipment":use_button.text="Снять"
	elif A.is_gear(entry):use_button.text="Надеть"
	elif str(entry.get("kind",""))=="consumable":use_button.text="Использовать"
	else:use_button.text="Материал";use_button.disabled=true

func _free_slot()->int:
	var bag:Array=model.get("bag",[])
	for i in 30:
		if i>=bag.size() or _entry(bag[i]).is_empty():return i
	return -1

func _request(action_name:String,source:Dictionary,item:Dictionary,target:Dictionary,qty:int)->void:
	var payload:={"instanceId":item.get("instanceId",0),"fromSlot":source.slot,"toSlot":target.get("slot",-1),
		"fromZone":"equipped" if source.zone=="equipment" else source.zone,"toZone":"equipped" if target.get("zone","")=="equipment" else target.get("zone",""),"qty":qty,"expectedRevision":int(model.get("revision",0))}
	status.text=""
	action_requested.emit(action_name,payload)

func _quick()->void:
	if not is_instance_valid(selected) or selected.item.is_empty():return
	var src:Dictionary=selected.address()
	var item:Dictionary=selected.item
	if selected.zone=="equipment":
		var free:=_free_slot()
		if free<0:show_error("Рюкзак заполнен.");return
		_request("unequip",src,item,{"zone":"bag","slot":free},1)
	elif A.is_gear(item):
		_request("equip",src,item,{"zone":"equipment","slot":item.equipSlot},1)
	elif str(item.get("kind",""))=="consumable":
		_request("use",src,item,{},1)

func _drop(data:Dictionary,target:Dictionary)->void:
	var source:Dictionary=data.source
	var item:Dictionary=data.item
	var action_name:="move"
	if source.zone=="equipment" and target.zone=="bag":action_name="unequip"
	elif target.zone=="equipment":action_name="equip"
	_request(action_name,source,item,target,int(item.get("qty",1)) if action_name=="move" else 1)

func _split_menu()->void:
	if not is_instance_valid(selected) or selected.zone!="bag":return
	var item:Dictionary=selected.item
	var qty:=int(item.get("qty",1))
	var free:=_free_slot()
	if qty<2:return
	if free<0:show_error("Нет свободной ячейки для разделения.");return
	split_target={"source":selected.address(),"entry":item.duplicate(true),"target":{"zone":"bag","slot":free},"revision":int(model.get("revision",0))}
	amount.max_value=qty-1;amount.value=maxi(1,qty/2)
	split_dialog.popup_centered()

func _split_submit()->void:
	if split_target.is_empty():return
	if int(model.get("revision",0))!=int(split_target.revision):
		show_error("Инвентарь изменился. Повторите разделение.");return
	_request("split",split_target.source,split_target.entry,split_target.target,int(amount.value))
	split_target.clear()

func _unhandled_input(event:InputEvent)->void:
	if visible and event is InputEventKey and event.pressed and not event.echo and event.keycode in [KEY_I,KEY_ESCAPE]:
		hide();closed.emit();get_viewport().set_input_as_handled()
