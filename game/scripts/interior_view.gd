extends Node2D
## Presentation of a native room. No collision or movement is implemented here.
## An open plan remains visible from the street; only actors and objects are depth-sorted.
const COUNTERS:=preload("res://art/overhead/counters.png")
const CUTAWAY=preload("res://art/inn_cutaway.svg")
const FURNITURE=preload("res://art/inn_furniture.svg")
const ThresholdSign=preload("res://scripts/room_sign.gd")
const FOOTPRINT=[Rect2i(0,0,128,64),Rect2i(128,0,48,64),Rect2i(176,0,48,64),Rect2i(224,0,32,64),Rect2i(0,64,48,64),Rect2i(48,64,48,64)]
const FEET=[Vector2(64,58),Vector2(24,58),Vector2(24,58),Vector2(16,58),Vector2(24,58),Vector2(24,58)]
var bounds:Rect2
var floor_art:Sprite2D
var signpost:Node2D
var furnishings:Array[Sprite2D]=[]
var room_id:int
var inside:=false

func setup(room:Dictionary)->void:
	room_id=room.id
	bounds=Rect2(room.x*32,room.y*32,room.w*32,room.h*32)
	position=bounds.position
	y_sort_enabled=true
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	var slug:String=["citadel","market","arena","bank","tavern","stables","guild_office"][int(room.type)]
	var tavern:=slug=="tavern"
	var floor_tex:Texture2D=CUTAWAY if tavern else load("res://art/facilities/%s_floor.png"%slug)
	var prop_tex:Texture2D=FURNITURE if tavern else load("res://art/facilities/%s_items.png"%slug)
	floor_art=_sprite(floor_tex,Rect2i(0,0,room.w*16,room.h*16),Vector2.ZERO,Vector2.ZERO,2.0)
	floor_art.z_index=-1
	signpost=ThresholdSign.new()
	signpost.kind=int(room.type)
	signpost.position=Vector2((room.door.x-room.x+3.0)*32,(room.door.y-room.y+.4)*32)
	add_child(signpost)
	for item in room.furnishing:
		var at:=Vector2((item.x-room.x+item.w*.5)*32,(item.y-room.y+item.h)*32)
		var kind:int=item.kind
		if slug=="market" and kind==0:
			# Native bar origins, measured relative to this room's north-west corner.
			var column:int=item.x-room.x
			var row:int=item.y-room.y
			var slot:=6 if column==10 else [4,10,15].find(row)*2+int(column>10)
			var counter:=_sprite(COUNTERS,Rect2i(0,48*slot,128,48),Vector2(64,46),at,1.5)
			furnishings.append(counter)
		elif tavern:
			furnishings.append(_sprite(FURNITURE,FOOTPRINT[kind],FEET[kind],at,2.0))
		else:
			furnishings.append(_sprite(prop_tex,Rect2i((kind%3)*112,(kind/3)*64,112,64),Vector2(56,58),at,2.0))
	for chair in (room.seats if tavern else []):
		var at:=Vector2((chair.x-room.x)*32,(chair.y-room.y+.5)*32)
		furnishings.append(_sprite(FURNITURE,Rect2i(96,64,24,40),Vector2(12,35),at,2.0))
	inside=false
	show_player(Vector2.INF)

func _sprite(tex:Texture2D,source:Rect2i,foot:Vector2,at:Vector2,scale_factor:float)->Sprite2D:
	var s:=Sprite2D.new()
	s.texture=tex;s.region_enabled=true;s.region_rect=source;s.centered=false
	s.offset=-foot;s.position=at;s.scale=Vector2.ONE*scale_factor
	add_child(s)
	return s

func show_player(world_pixel:Vector2)->void:
	inside=bounds.has_point(world_pixel)
