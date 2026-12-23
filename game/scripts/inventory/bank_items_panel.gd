extends Control
## C++ owns inventory, bank access, stack merging and ownership.
## Read-only snapshot rendering; no optimistic transfer.
signal action_requested(action:String,payload:Dictionary)
signal closed
const S:=preload("res://scripts/front/front_style.gd")
const Cell:=preload("res://scripts/inventory/bank_cell.gd")
const Detail:=preload("res://scripts/inventory/item_detail.gd")
const BASE:=Vector2(1280,720)
var model:Dictionary={}
var built:=false
var prototype:=false
var allowed:=false
var bank_page:int=0
var stage:Control
var shell:Panel
var bag_panel:Panel
var store_panel:Panel
var status:Label
var state_label:Label
var balance:Label
var bank_balance:Label
var tooltip:Panel
var previous:Button
var next:Button
var page_label:Label
var qty:SpinBox
var transfer:Button
var selected:Control
var hovered:Control
var cells:Array[Control]=[]

func setup(snapshot:Dictionary,is_prototype:bool=false)->void:
	prototype=is_prototype
	if not built:_build()
	apply_snapshot(snapshot)

func apply_snapshot(snapshot:Dictionary)->void:
	var keep:=int(selected.item.get("instanceId",0)) if is_instance_valid(selected) else 0
	model=snapshot.duplicate(true)
	allowed=bool(model.get("bank_allowed",model.get("bankAllowed",false)))
	if not built:return
	state_label.text="●  Банкир доступен" if allowed else "●  Только просмотр · подойдите к банкиру"
	state_label.add_theme_color_override("font_color",Color("#b7e5b3") if allowed else Color("#f49d81"))
	balance.text="Золото при себе: %d"%int(model.get("gold",0))
	bank_balance.text="Золото в банке: %d"%int(model.get("bankBalance",0))
	status.text=""
	_rebuild()
	if keep!=0:
		for c in cells:
			if int(c.item.get("instanceId",0))==keep:
				_select(c);break

func show_error(value:String)->void:
	if built:status.text=value

func _fit()->void:
	if not built or size.x<=0:return
	var k:=minf(size.x/BASE.x,size.y/BASE.y)
	stage.position=(size-BASE*k)*.5;stage.scale=Vector2.ONE*k

func _build()->void:
	built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage=Control.new();stage.size=BASE;stage.mouse_filter=Control.MOUSE_FILTER_IGNORE;add_child(stage)
	shell=S.pane(stage,Rect2(48,64,930,592),Color("#14282cf7"),S.GOLD)
	shell.mouse_filter=Control.MOUSE_FILTER_STOP
	S.label(shell,Rect2(20,12,670,44),"БАНК · ЛИЧНОЕ ХРАНИЛИЩЕ",27,S.GOLD)
	var close:=S.button(shell,Rect2(864,14,47,38),"×",false)
	close.pressed.connect(_dismiss)
	S.line(shell,Vector2(18,65),895)
	state_label=S.label(shell,Rect2(19,68,894,27),"",14,S.SOFT)
	bag_panel=S.pane(shell,Rect2(17,103,441,402),Color("#193438"))
	store_panel=S.pane(shell,Rect2(470,103,443,402),Color("#193438"))
	balance=S.label(shell,Rect2(19,511,445,29),"",16,S.GOLD)
	bank_balance=S.label(shell,Rect2(470,511,443,29),"",16,S.GOLD,HORIZONTAL_ALIGNMENT_RIGHT)
	S.label(shell,Rect2(19,546,250,31),"Количество:",14,S.SOFT)
	qty=SpinBox.new();qty.position=Vector2(130,544);qty.size=Vector2(119,35);qty.min_value=1;qty.max_value=1;qty.step=1
	qty.allow_greater=false;qty.allow_lesser=false
	shell.add_child(qty)
	transfer=S.button(shell,Rect2(266,544,246,36),"Перенести",true)
	transfer.pressed.connect(_quick)
	status=S.label(shell,Rect2(526,541,386,41),"",13,Color("#f49d81"))
	status.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART;status.clip_text=true
	tooltip=Detail.new();tooltip.position=Vector2(995,128);tooltip.size=Vector2(272,300)
	tooltip.mouse_filter=Control.MOUSE_FILTER_IGNORE;stage.add_child(tooltip);tooltip.hide()
	var hint:=S.pane(stage,Rect2(995,64,272,48),Color("#1a3b37"),S.BORDER)
	S.label(hint,Rect2(9,0,254,48),"ПРЕДМЕТЫ · БАНК",15,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	if prototype:
		var demo:=S.pane(stage,Rect2(995,620,272,36),Color("#623f37"),Color("#e4a77d"))
		S.label(demo,Rect2(5,0,262,36),"ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ",13,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
	resized.connect(_fit);call_deferred("_fit")

func _wipe(node:Control)->void:
	for child in node.get_children():node.remove_child(child);child.queue_free()
func _item(v:Variant)->Dictionary:
	return v if v is Dictionary else {}
func _used(list:Array)->int:
	var n:=0
	for entry in list:
		if not _item(entry).is_empty():n+=1
	return n
func _cell(parent:Control,at:Vector2,z:String,index:int,item:Dictionary)->Control:
	var c:=Cell.new();c.position=at;c.size=Vector2(60,60)
	parent.add_child(c);c.setup(z,index,"",item)
	c.transfer_allowed=allowed
	c.hovered.connect(_hover);c.unhovered.connect(_unhover)
	c.left.connect(func(cell:Control,twice:bool):_select(cell);if twice:_quick())
	c.right.connect(func(cell:Control):_select(cell);_quick())
	c.dropped.connect(_drop)
	cells.append(c);return c

func _rebuild()->void:
	selected=null;hovered=null;cells.clear();_wipe(bag_panel);_wipe(store_panel)
	var bag:Array=model.get("bag",[])
	var bank:Array=model.get("bank",[])
	S.label(bag_panel,Rect2(13,9,230,30),"РЮКЗАК",18,S.GOLD)
	S.label(bag_panel,Rect2(245,10,181,29),"%d / 30"%_used(bag),15,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	S.label(store_panel,Rect2(13,9,250,30),"ХРАНИЛИЩЕ",18,S.GOLD)
	S.label(store_panel,Rect2(250,10,179,29),"%d / 60"%_used(bank),15,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	for i in 30:
		var pos:=Vector2(13+(i%6)*70,46+(i/6)*65)
		_cell(bag_panel,pos,"bag",i,_item(bag[i]) if i<bag.size() else {})
	for i in 30:
		var pos:=Vector2(13+(i%6)*70,46+(i/6)*65)
		var ix:=bank_page*30+i
		_cell(store_panel,pos,"bank",ix,_item(bank[ix]) if ix<bank.size() else {})
	S.label(bag_panel,Rect2(15,370,411,25),"Двойной клик или перенос в хранилище",13,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	previous=S.button(store_panel,Rect2(15,370,72,25),"←",false)
	next=S.button(store_panel,Rect2(356,370,72,25),"→",false)
	page_label=S.label(store_panel,Rect2(92,370,259,25),"Страница %d / 2"%(bank_page+1),14,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	previous.disabled=bank_page==0;next.disabled=bank_page==1
	previous.pressed.connect(func():bank_page=0;_rebuild())
	next.pressed.connect(func():bank_page=1;_rebuild())
	_refresh()
	_refresh_tip()

func _select(cell:Control)->void:
	if is_instance_valid(selected):selected.selected=false;selected.queue_redraw()
	selected=cell;cell.selected=true;cell.queue_redraw()
	qty.max_value=maxi(1,int(cell.item.get("qty",1)));qty.value=qty.max_value
	_refresh();_refresh_tip()
func _hover(cell:Control)->void:
	hovered=cell;_refresh_tip()
func _unhover(cell:Control)->void:
	if hovered==cell:hovered=null
	_refresh_tip()
func _refresh_tip()->void:
	var focus:=hovered if is_instance_valid(hovered) else selected
	if not is_instance_valid(focus) or focus.item.is_empty():tooltip.hide();return
	var hero:Dictionary=model.get("character",{})
	tooltip.display(focus.item,{},false,int(hero.get("job",model.get("job",0))),int(hero.get("level",model.get("level",1))))
	tooltip.position.y=minf(128,710-tooltip.size.y)
func _refresh()->void:
	var have:bool=is_instance_valid(selected) and not selected.item.is_empty()
	transfer.disabled=not allowed or not have
	qty.editable=allowed and have
	transfer.text=("Внести предмет" if selected.zone=="bag" else "Забрать предмет") if have else "Перенести"

func _first_free(zone:String)->int:
	var list:Array=model.get(zone,[])
	var n:=60 if zone=="bank" else 30
	for i in n:
		if i>=list.size() or _item(list[i]).is_empty():return i
	return -1
func _quick()->void:
	if not allowed or not is_instance_valid(selected) or selected.item.is_empty():return
	var to:="bank" if selected.zone=="bag" else "bag"
	var free:=_first_free(to)
	if free<0:
		show_error("Нет пустой ячейки. Совместимую стопку можно выбрать вручную.");return
	_send(selected.address(),selected.item,{"zone":to,"slot":free},int(qty.value))
func _drop(data:Dictionary,target:Dictionary)->void:
	if not allowed:return
	_send(data.source,data.item,target,int(data.item.get("qty",1)))
func _send(source:Dictionary,item:Dictionary,target:Dictionary,amount:int)->void:
	if not allowed or source.zone==target.zone or amount<1 or amount>int(item.get("qty",1)):return
	status.text=""
	var action_name:="bank_deposit" if source.zone=="bag" else "bank_withdraw"
	action_requested.emit(action_name,{"instanceId":item.get("instanceId",0),"fromSlot":int(source.slot),"toSlot":int(target.slot),
		"fromZone":source.zone,"toZone":target.zone,"qty":amount,"expectedRevision":int(model.get("revision",0))})
func _dismiss()->void:
	hide();closed.emit()
func _unhandled_input(event:InputEvent)->void:
	if visible and event is InputEventKey and event.pressed and event.keycode==KEY_ESCAPE:
		_dismiss();get_viewport().set_input_as_handled()
