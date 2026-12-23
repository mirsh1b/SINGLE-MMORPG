extends Control
## Thin fixed-price market browser. Listings, money, ownership, expiry,
## revisions and available bag items are supplied by native authority.
signal action_requested(action:String,payload:Dictionary)
signal closed
const S:=preload("res://scripts/front/front_style.gd")
const A:=preload("res://scripts/inventory/inventory_art.gd")
const Cell:=preload("res://scripts/inventory/item_cell.gd")
const BASE:=Vector2(1280,720)
const PAGE:=8
const STATE_NAMES:=["Активен","Продан","Отменён","Истёк","Получен"]
var state:Dictionary={}
var built:=false
var prototype:=false
var allowed:=false
var mode:="buy"
var page:int=0
var selected_id:int=0
var selected_item:Dictionary={}
var selected_bag:int=-1
var current_filter:="all"
var query:=""
var stage:Control
var shell:Panel
var list_panel:Panel
var details:Panel
var header:Label
var status:Label
var wallet:Label
var tabs:Array[Button]=[]
var table:Control
var page_label:Label
var previous:Button
var next:Button
var search:LineEdit
var categories:OptionButton
var cards:Array[Control]=[]
var qty:SpinBox
var unit_price:SpinBox
var ttl:OptionButton
var total:Label
var primary:Button
var secondary:Button
var waiting:=false
var expiry:Label

func setup(data:Dictionary,is_prototype:bool=false)->void:
	prototype=is_prototype
	if not built:_build()
	present(data)

func present(data:Dictionary)->void:
	if not built:_build()
	var old_amount:int=int(qty.value) if is_instance_valid(qty) else 0
	var old_price:int=int(unit_price.value) if is_instance_valid(unit_price) else 0
	var old_ttl:int=ttl.selected if is_instance_valid(ttl) else -1
	var old_id:int=int(selected_item.get("instanceId",0))
	var structural:bool=state.is_empty()
	for key in ["marketId","marketAllowed","revision","gold","listings","bag"]:
		if state.get(key,null)!=data.get(key,null):structural=true
	var ack:bool=str(state.get("message",""))!=str(data.get("message",""))
	state=data.duplicate(true)
	if structural or ack:waiting=false
	allowed=bool(state.get("marketAllowed",false))
	header.text="РЫНОК · "+str(state.get("marketName","ТОРГОВЛЯ"))
	wallet.text="Золото  %d"%int(state.get("gold",0))
	status.text=str(state.get("message",""))
	if status.text.is_empty() and not allowed:status.text="Торговля недоступна · подойдите к регистратору рынка."
	if structural:
		if mode=="list" and old_id!=0:
			var bag:Array=state.get("bag",[])
			selected_bag=-1
			for i in bag.size():
				if int(_item(bag[i]).get("instanceId",0))==old_id:selected_bag=i;break
		_rebuild_list()
		if old_amount>0 and is_instance_valid(qty):qty.value=clampi(old_amount,int(qty.min_value),int(qty.max_value))
		if old_price>0 and is_instance_valid(unit_price):unit_price.value=clampi(old_price,int(unit_price.min_value),int(unit_price.max_value))
		if old_ttl>=0 and is_instance_valid(ttl):ttl.select(old_ttl)
	else:
		_refresh_buttons()
		_update_expiry()

func acknowledge(data:Dictionary)->void:
	waiting=false
	present(data)
	_refresh_buttons()

func show_error(message:String)->void:
	waiting=false;status.text=message;_refresh_buttons()

func _fit()->void:
	if size.x<=0 or not built:return
	var k:=minf(size.x/BASE.x,size.y/BASE.y)
	stage.position=(size-BASE*k)*.5;stage.scale=Vector2.ONE*k

func _build()->void:
	built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage=Control.new();stage.size=BASE;stage.mouse_filter=Control.MOUSE_FILTER_IGNORE;add_child(stage)
	shell=S.pane(stage,Rect2(75,65,1130,591),Color("#14282cf7"),S.GOLD)
	shell.mouse_filter=Control.MOUSE_FILTER_STOP
	header=S.label(shell,Rect2(20,12,754,42),"РЫНОК",27,S.GOLD);header.clip_text=true
	wallet=S.label(shell,Rect2(793,14,254,36),"",17,S.GOLD,HORIZONTAL_ALIGNMENT_RIGHT)
	var close:=S.button(shell,Rect2(1068,14,44,38),"×",false);close.pressed.connect(_dismiss)
	S.line(shell,Vector2(20,62),1092)
	for i in 3:
		var b:=S.button(shell,Rect2(20+i*217,72,206,35),["Купить","Мои лоты","Выставить предмет"][i],false,i==0)
		tabs.append(b);b.pressed.connect(func():_set_mode(["buy","mine","list"][i]))
	var note:=S.label(shell,Rect2(678,72,431,35),"Фиксированная цена · локальный мир",14,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	list_panel=S.pane(shell,Rect2(17,119,714,422),Color("#193438"))
	details=S.pane(shell,Rect2(743,119,370,422),Color("#193438"))
	status=S.label(shell,Rect2(20,548,1091,30),"",14,Color("#f49d81"));status.clip_text=true
	if prototype:
		S.label(stage,Rect2(818,666,383,30),"ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ",14,S.GOLD,HORIZONTAL_ALIGNMENT_RIGHT)
	resized.connect(_fit);call_deferred("_fit")

func _wipe(node:Control)->void:
	for child in node.get_children():node.remove_child(child);child.queue_free()
func _item(v:Variant)->Dictionary:
	return v if v is Dictionary else {}
func _listing_item(row:Dictionary)->Dictionary:
	var nested:=_item(row.get("item",{}))
	return nested if not nested.is_empty() else row
func _listing_id(row:Dictionary)->int:return int(row.get("listingId",0))
func _row_by_id(id:int)->Dictionary:
	for row in state.get("listings",[]):
		if row is Dictionary and _listing_id(row)==id:return row
	return {}
func _set_mode(next_mode:String)->void:
	mode=next_mode;page=0;selected_id=0;selected_bag=-1;selected_item={};query="";current_filter="all";_rebuild_list()

func _listings()->Array:
	var result:Array=[]
	for row in state.get("listings",[]):
		if not row is Dictionary:continue
		var mine:=bool(row.get("isMine",false));var state_id:=int(row.get("state",-1))
		if mode=="mine" and not mine:continue
		if mode=="buy" and (state_id!=0 or mine or int(row.get("remainingQty",0))<=0):continue
		var item:=_listing_item(row)
		if current_filter!="all" and str(item.get("kind",""))!=current_filter:continue
		if not query.is_empty() and not str(item.get("name","")).to_lower().contains(query):continue
		result.append(row)
	result.sort_custom(func(a:Dictionary,b:Dictionary):
		if mode=="mine" and int(a.state)!=int(b.state):return int(a.state)<int(b.state)
		if int(a.get("unitPrice",0))!=int(b.get("unitPrice",0)):return int(a.get("unitPrice",0))<int(b.get("unitPrice",0))
		return _listing_id(a)<_listing_id(b))
	return result

func _rebuild_list()->void:
	for i in tabs.size():S.paint_button(tabs[i],false,["buy","mine","list"][i]==mode)
	_wipe(list_panel);_wipe(details);cards.clear()
	primary=null;secondary=null;qty=null;unit_price=null;ttl=null;total=null;expiry=null
	if mode=="list":
		_bag_view();return
	search=LineEdit.new()
	search.position=Vector2(13,11);search.size=Vector2(455,35)
	search.placeholder_text="Поиск по названию";search.text=query
	search.add_theme_stylebox_override("normal",S.box(Color("#112729"),S.BORDER,1,6))
	list_panel.add_child(search)
	categories=OptionButton.new();categories.position=Vector2(482,11);categories.size=Vector2(216,35)
	var f:=["all","equipment","consumable","material"]
	for label in ["Все предметы","Снаряжение","Расходники","Ресурсы"]:categories.add_item(label)
	categories.select(maxi(0,f.find(current_filter)));list_panel.add_child(categories)
	search.text_changed.connect(func(value:String):query=value.strip_edges().to_lower();page=0;_render_rows())
	categories.item_selected.connect(func(n:int):current_filter=f[n];page=0;_render_rows())
	S.label(list_panel,Rect2(16,54,257,22),"Предмет / качество",13,S.SOFT)
	S.label(list_panel,Rect2(295,54,170,22),"Продавец",13,S.SOFT)
	S.label(list_panel,Rect2(468,54,94,22),"Кол-во",13,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	S.label(list_panel,Rect2(568,54,129,22),"Цена за шт.",13,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT)
	table=Control.new();table.position=Vector2(13,81);table.size=Vector2(688,304);table.mouse_filter=Control.MOUSE_FILTER_IGNORE
	list_panel.add_child(table)
	previous=S.button(list_panel,Rect2(13,388,96,26),"←",false)
	next=S.button(list_panel,Rect2(605,388,96,26),"→",false)
	page_label=S.label(list_panel,Rect2(117,388,478,26),"",13,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	previous.pressed.connect(func():page=maxi(0,page-1);_render_rows())
	next.pressed.connect(func():page+=1;_render_rows())
	_render_rows()

func _render_rows()->void:
	_wipe(table)
	var listings:=_listings()
	var max_page:=maxi(0,ceili(float(listings.size())/PAGE)-1)
	page=clampi(page,0,max_page)
	var shown:=listings.slice(page*PAGE,mini(listings.size(),(page+1)*PAGE))
	if shown.is_empty():
		S.label(table,Rect2(10,94,668,52),"Нет подходящих лотов.",18,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	else:
		for i in shown.size():
			var row:Dictionary=shown[i];var item:=_listing_item(row);var id:=_listing_id(row)
			var b:=S.button(table,Rect2(0,i*38,688,36),"",false,id==selected_id)
			S.image(b,Rect2(5,2,34,32),A.tex(item))
			S.label(b,Rect2(46,0,234,20),str(item.get("name","Предмет")),14,A.ink(item)).clip_text=true
			var state_id:=clampi(int(row.get("state",0)),0,4)
			var meta:="%s · %s"%[A.QUALITY[A.quality(item)],A.grade(item)]
			if mode=="mine":meta+=" · "+STATE_NAMES[state_id]
			S.label(b,Rect2(46,19,234,16),meta,10,S.SOFT).clip_text=true
			S.label(b,Rect2(282,0,164,36),str(row.get("sellerName","—")),13,S.WHITE).clip_text=true
			S.label(b,Rect2(451,0,93,36),str(row.get("remainingQty",0)),14,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
			S.label(b,Rect2(553,0,125,36),str(row.get("unitPrice",0)),15,S.GOLD,HORIZONTAL_ALIGNMENT_RIGHT)
			b.pressed.connect(func():selected_id=id;_render_rows())
	page_label.text="%d / %d · %d лотов"%[page+1,max_page+1,listings.size()]
	previous.disabled=page<=0;next.disabled=page>=max_page
	var row:=_row_by_id(selected_id)
	if not row.is_empty() and row not in listings:row={}
	_listing_details(row)

func _render_item_header(parent:Control,item:Dictionary)->int:
	var thumb:=S.pane(parent,Rect2(12,13,64,64),Color("#10292c"),A.ink(item))
	S.image(thumb,Rect2(7,7,50,50),A.tex(item))
	S.label(parent,Rect2(87,13,270,33),str(item.get("name","Предмет")),18,A.ink(item)).clip_text=true
	S.label(parent,Rect2(87,48,270,27),"%s · грейд %s"%[A.QUALITY[A.quality(item)],A.grade(item)],13,S.SOFT).clip_text=true
	var stats:Dictionary=item.get("stats",{})
	var summary:=""
	for key in stats:
		if not summary.is_empty():summary+=" · "
		summary+="%s %s"%[A.display_stat(str(key)),str(stats[key])]
	S.label(parent,Rect2(13,83,344,44),summary,14,S.WHITE).clip_text=true
	return 132

func _spin(parent:Control,at:Rect2,value:int,lo:int,hi:int)->SpinBox:
	var s:=SpinBox.new();s.position=at.position;s.size=at.size
	s.min_value=lo;s.max_value=maxi(lo,hi);s.step=1;s.allow_greater=false;s.allow_lesser=false;s.value=value
	parent.add_child(s);return s

func _listing_details(row:Dictionary)->void:
	_wipe(details);primary=null;secondary=null;qty=null;total=null;expiry=null
	if row.is_empty():
		S.label(details,Rect2(16,137,337,59),"Выберите лот из списка.",18,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER);return
	var item:=_listing_item(row);_render_item_header(details,item)
	var st:=clampi(int(row.get("state",0)),0,4)
	var mine:=bool(row.get("isMine",false))
	S.label(details,Rect2(13,132,344,26),"Состояние: "+STATE_NAMES[st],15,S.SOFT)
	S.label(details,Rect2(13,159,344,30),"Цена за штуку: %d золота"%int(row.get("unitPrice",0)),17,S.GOLD)
	if state.has("currentTick") and row.has("expiresTick") and st==0:
		expiry=S.label(details,Rect2(13,190,344,25),"",13,S.SOFT)
		_update_expiry()
	if not mine and st==0:
		S.label(details,Rect2(13,229,169,32),"Количество",15,S.WHITE)
		qty=_spin(details,Rect2(207,227,150,34),1,1,maxi(1,int(row.get("remainingQty",0))))
		total=S.label(details,Rect2(13,273,344,36),"",20,S.GOLD)
		qty.value_changed.connect(func(_v:float):_update_total(row))
		primary=S.button(details,Rect2(13,351,344,48),"Купить",true)
		primary.pressed.connect(func():_buy(row))
		_update_total(row)
	elif mine and st==0:
		primary=S.button(details,Rect2(13,351,344,48),"Снять лот",false)
		primary.pressed.connect(func():_listing_action("cancel",row))
	elif mine and st in [1,2,3]:
		primary=S.button(details,Rect2(13,351,344,48),"Получить",true)
		primary.pressed.connect(func():_listing_action("claim",row))
	_refresh_buttons()

func _update_expiry()->void:
	if not is_instance_valid(expiry) or not state.has("currentTick"):return
	var row:=_row_by_id(selected_id)
	if row.has("expiresTick"):
		var seconds:int=maxi(0,int(row.expiresTick)-int(state.currentTick))/10
		expiry.text="До конца: %d мин %d сек"%[seconds/60,seconds%60]
func _update_total(row:Dictionary)->void:
	if not is_instance_valid(qty) or not is_instance_valid(total):return
	var cost:=int(qty.value)*int(row.get("unitPrice",0))
	total.text="Итого: %d золота"%cost
	total.add_theme_color_override("font_color",S.GOLD if cost<=int(state.get("gold",0)) else Color("#f49d81"))
	_refresh_buttons()

func _bag_view()->void:
	S.label(list_panel,Rect2(13,12,687,34),"ВЫБЕРИТЕ ПРЕДМЕТ ИЗ РЮКЗАКА",18,S.GOLD)
	S.label(list_panel,Rect2(13,49,687,24),"Выставляются только реально принадлежащие вам предметы.",13,S.SOFT)
	var bag:Array=state.get("bag",[])
	for i in 30:
		var c:=Cell.new();c.position=Vector2(13+(i%6)*114,77+(i/6)*65);c.size=Vector2(60,60)
		list_panel.add_child(c);c.setup("bag",i,"",_item(bag[i]) if i<bag.size() else {})
		cards.append(c)
		c.left.connect(func(cell:Control,_twice:bool):_select_bag(cell.index))
		if i==selected_bag:c.selected=true;c.queue_redraw()
	if selected_bag>=0 and selected_bag<bag.size():selected_item=_item(bag[selected_bag])
	else:selected_item={}
	_list_form()

func _select_bag(index:int)->void:
	selected_bag=index
	for c in cards:c.selected=c.index==index;c.queue_redraw()
	var bag:Array=state.get("bag",[])
	selected_item=_item(bag[index]) if index<bag.size() else {}
	_list_form()

func _list_form()->void:
	_wipe(details);primary=null;qty=null;unit_price=null;ttl=null
	if selected_item.is_empty():
		S.label(details,Rect2(16,130,337,60),"Выберите предмет из рюкзака.",18,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER);return
	_render_item_header(details,selected_item)
	S.label(details,Rect2(13,137,186,32),"Количество",15,S.WHITE)
	qty=_spin(details,Rect2(205,136,152,34),int(selected_item.get("qty",1)),1,int(selected_item.get("qty",1)))
	S.label(details,Rect2(13,181,186,32),"Цена за штуку",15,S.WHITE)
	unit_price=_spin(details,Rect2(205,180,152,34),1,1,int(state.get("maxUnitPrice",1000000000)))
	S.label(details,Rect2(13,225,186,32),"Срок продажи",15,S.WHITE)
	ttl=OptionButton.new();ttl.position=Vector2(205,224);ttl.size=Vector2(152,34)
	for label in ["5 минут","15 минут","30 минут","1 час"]:ttl.add_item(label)
	ttl.select(1);details.add_child(ttl)
	total=S.label(details,Rect2(13,274,344,36),"",19,S.GOLD)
	var refresh:=func(_v:float):total.text="Сумма лота: %d"%int(qty.value*unit_price.value)
	qty.value_changed.connect(refresh);unit_price.value_changed.connect(refresh);refresh.call(0.0)
	primary=S.button(details,Rect2(13,351,344,48),"Выставить лот",true)
	primary.pressed.connect(_list_item)
	_refresh_buttons()

func _refresh_buttons()->void:
	if not is_instance_valid(primary):return
	var ok:=allowed and not waiting
	if mode=="list":
		ok=ok and not selected_item.is_empty() and bool(selected_item.get("tradable",true))
	else:
		var row:=_row_by_id(selected_id)
		if row.is_empty():ok=false
		elif not bool(row.get("isMine",false)) and is_instance_valid(qty):
			ok=ok and int(qty.value)*int(row.get("unitPrice",0))<=int(state.get("gold",0)) and int(qty.value)<=int(row.get("remainingQty",0))
	primary.disabled=not ok

func _emit_action(action_name:String,payload:Dictionary)->void:
	if not allowed or waiting:return
	payload["expectedRevision"]=int(state.get("revision",0))
	waiting=true;_refresh_buttons();action_requested.emit(action_name,payload)
func _buy(row:Dictionary)->void:
	if primary.disabled or not is_instance_valid(qty):return
	_emit_action("buy",{"listingId":_listing_id(row),"instanceId":int(row.get("instanceId",_listing_item(row).get("instanceId",0))),
		"qty":int(qty.value),"unitPrice":int(row.get("unitPrice",0)),"listingRevision":int(row.get("listingRevision",0))})
func _listing_action(key:String,row:Dictionary)->void:
	if primary.disabled:return
	_emit_action(key,{"listingId":_listing_id(row),"listingRevision":int(row.get("listingRevision",0))})
func _list_item()->void:
	if primary.disabled or selected_item.is_empty():return
	_emit_action("list",{"instanceId":int(selected_item.get("instanceId",0)),"qty":int(qty.value),"unitPrice":int(unit_price.value),"ttl":[3000,9000,18000,36000][ttl.selected]})
func _dismiss()->void:
	hide();closed.emit()
func _unhandled_input(event:InputEvent)->void:
	if visible and event is InputEventKey and event.pressed and event.keycode==KEY_ESCAPE:
		_dismiss();get_viewport().set_input_as_handled()
