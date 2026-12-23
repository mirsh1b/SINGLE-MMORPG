extends Control
## Stable cell indices. The view requests actions; it never mutates inventory.
signal hovered(cell:Control)
signal left(cell:Control,twice:bool)
signal right(cell:Control)
signal dropped(from:Dictionary,to:Dictionary)
signal unhovered(cell:Control)
const Art:=preload("res://scripts/inventory/inventory_art.gd")
var zone:="bag"
var index:int=-1
var equip_slot:=""
var item:Dictionary={}
var caption:=""
var selected:=false
var dimmed:=false
var hover:=false
var entry_icon:AtlasTexture
var hovered_event:=false

func setup(z:String,i:int,slot:String,entry:Dictionary,empty_caption:String="")->void:
	zone=z
	index=i
	equip_slot=slot
	item=entry.duplicate(true)
	caption=empty_caption
	entry_icon=Art.tex(item) if not item.is_empty() else null
	mouse_filter=Control.MOUSE_FILTER_STOP
	mouse_default_cursor_shape=Control.CURSOR_POINTING_HAND if not item.is_empty() else Control.CURSOR_ARROW
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	focus_mode=Control.FOCUS_ALL
	mouse_entered.connect(func():hover=true;queue_redraw();hovered.emit(self))
	mouse_exited.connect(func():hover=false;queue_redraw();unhovered.emit(self))
	queue_redraw()

func address()->Dictionary:
	return {"zone":zone,"slot":index if zone=="bag" else equip_slot}

func _draw()->void:
	var r:=Rect2(Vector2.ZERO,size)
	var edge:=Color("#45625c")
	if not item.is_empty():edge=Art.ink(item)
	if selected or hover:edge=Color("#efc879")
	draw_rect(r,Color("#172f33") if not hover else Color("#294649"))
	draw_rect(r.grow(-1),edge,false,2.0 if selected or hover else 1.0)
	if not item.is_empty():
		draw_rect(Rect2(5,5,size.x-10,size.y-10),Color(edge.r,edge.g,edge.b,.075))
		var t:=Vector2.ONE*minf(43.0,size.x-12)
		draw_texture_rect(entry_icon,Rect2((size-t)*.5,t),false,Color.WHITE if not dimmed else Color(1,1,1,.20))
		var f:=ThemeDB.fallback_font
		var c:=edge if not dimmed else Color("#60726c")
		var rank:=Art.grade(item)
		if rank!="—":draw_string(f,Vector2(5,13),rank,HORIZONTAL_ALIGNMENT_LEFT,-1,11,c)
		var count:=int(item.get("qty",1))
		if count>1:
			var txt:=str(count)
			var w:=f.get_string_size(txt,HORIZONTAL_ALIGNMENT_LEFT,-1,14).x
			draw_rect(Rect2(size.x-w-9,size.y-19,w+7,17),Color("#102229"))
			draw_string(f,Vector2(size.x-w-5,size.y-5),txt,HORIZONTAL_ALIGNMENT_LEFT,-1,14,Color("#f9e9c8"))
	elif not caption.is_empty():
		var f:=ThemeDB.fallback_font
		draw_string(f,Vector2(2,size.y*.5+4),caption,HORIZONTAL_ALIGNMENT_CENTER,size.x-4,10,Color("#77908b"))

func _gui_input(e:InputEvent)->void:
	if e is InputEventMouseButton and e.pressed:
		if e.button_index==MOUSE_BUTTON_LEFT:
			left.emit(self,e.double_click)
			accept_event()
		elif e.button_index==MOUSE_BUTTON_RIGHT:
			right.emit(self)
			accept_event()

func _get_drag_data(_p:Vector2)->Variant:
	if item.is_empty() or dimmed:return null
	var pic:=TextureRect.new()
	pic.texture=entry_icon
	pic.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	pic.size=Vector2(46,46)
	pic.texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	set_drag_preview(pic)
	return {"source":address(),"instanceId":item.get("instanceId",0),"item":item.duplicate(true)}

func _can_drop_data(_p:Vector2,data:Variant)->bool:
	if not data is Dictionary or not data.has("source") or not data.has("item"):return false
	if data.source==address():return false
	if zone=="equipment":return str(data.item.get("equipSlot",""))==equip_slot
	return zone=="bag"

func _drop_data(_p:Vector2,data:Variant)->void:
	if _can_drop_data(Vector2.ZERO,data):
		dropped.emit(data,address())
