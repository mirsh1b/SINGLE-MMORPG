extends Node2D
const CreatureView=preload("res://scripts/creature_view.gd")
var foes:Dictionary={}
const InteriorView=preload("res://scripts/interior_view.gd")
const Rail=preload("res://scripts/bridge_edge.gd")
const Captions=preload("res://scripts/nameplates.gd")
const Ground = preload("res://scripts/ground_chunk.gd")
const Avatar = preload("res://scripts/avatar.gd")
const PROP := preload("res://art/props.svg")
const TREES := preload("res://art/canopy.png")
const DETAILS := preload("res://art/market_details.png")
const DISTRICTS := preload("res://art/town_landmarks.png")
const CHUNK_WORLD := 512.0
var ground_root := Node2D.new()
var depth_root := Node2D.new()
var captions:=Captions.new()
var chunks := {}
var buildings := {}
var region_atlases:Dictionary={}
var rooms_by_chunk:Dictionary={}
var room_visuals:Dictionary={}
var avatars := {}
var new_avatar_budget:=6
var surfaces:=PackedByteArray()
var tiles := PackedByteArray()
var regions := PackedByteArray()
var previous_center := Vector2i(-100,-100)
var player_caption:="Герой"
var tactical:=false
var goal := Vector2(-1,-1)

func setup(data:PackedByteArray,b:PackedByteArray, architecture:Array,ground_data:PackedByteArray,rooms:Array=[]) -> void:
	for room in rooms:
		var ck:=Vector2i((int(room.x)+int(room.w)/2)/16,(int(room.y)+int(room.h))/16)
		if not rooms_by_chunk.has(ck):rooms_by_chunk[ck]=[]
		rooms_by_chunk[ck].append(room)
	surfaces=ground_data
	for side in ["west","east"]:
		var path:="res://art/regions/%s_props.png"%side
		if ResourceLoader.exists(path):region_atlases[side]=load(path)
	for item in architecture:
		var anchor:=Vector2(float(item.x)+item.w*.5,int(item.y)+int(item.h))*32
		var ck:=Vector2i(floori(anchor.x/512),floori(anchor.y/512))
		if not buildings.has(ck): buildings[ck]=[]
		buildings[ck].append([anchor,int(item.style)])
	tiles = data
	regions = b
	add_child(ground_root)
	ground_root.z_index=-2
	add_child(depth_root)
	add_child(captions)
	captions.people=avatars
	captions.creatures=foes
	depth_root.y_sort_enabled = true
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST

func update_chunks(center: Vector2) -> void:
	var ck := Vector2i(floori(center.x/CHUNK_WORLD),floori(center.y/CHUNK_WORLD))
	if ck == previous_center:
		return
	previous_center = ck
	var keep := {}
	var span:=3 if tactical else 2
	for cy in range(ck.y-span,ck.y+span+1):
		for cx in range(ck.x-span,ck.x+span+1):
			if cx < 0 or cy < 0 or cx >= 144 or cy >= 96:
				continue
			var key := Vector2i(cx,cy)
			keep[key] = true
			if not chunks.has(key):
				_make_chunk(key)
	for key in chunks.keys():
		if not keep.has(key):
			for node in chunks[key]:
				node.queue_free()
			chunks.erase(key)

func _make_chunk(key: Vector2i) -> void:
	var land = Ground.new()
	land.init_chunk(key,surfaces,regions)
	ground_root.add_child(land)
	var nodes: Array[Node] = [land]
	for room in rooms_by_chunk.get(key,[]):
		var cutaway:=InteriorView.new()
		cutaway.setup(room)
		depth_root.add_child(cutaway)
		cutaway.show_player(player_pos())
		room_visuals[room.id]=cutaway
		nodes.append(cutaway)
	for pair in buildings.get(key,[]):
		var style:int=pair[1]
		if style<8:
			nodes.append(_sprite(DISTRICTS,Rect2i((style%4)*96,(style>>2)*112,96,112),Vector2(48,104),pair[0],2.0))
		elif style>=32:
			var east:=style>=48
			var id:=style-(48 if east else 32)
			var atlas:Texture2D=region_atlases.get("east" if east else "west")
			if atlas:nodes.append(_sprite(atlas,Rect2i((id%4)*64,(id/4)*64,64,64),Vector2(32,58),pair[0],2.0))
		else:
			var id:=style-8
			var foot_x:int=[43,40,40,42,25,25,34,38,40][id]
			nodes.append(_sprite(DETAILS,Rect2i((id%3)*80,(id/3)*88,80,88),Vector2(foot_x,83),pair[0],1.0))
	for y in range(key.y*16,key.y*16+16):
		for x in range(key.x*16,key.x*16+16):
			var t:int=tiles[y*2304+x]
			if t==7:
				for sign_y:int in [-1,1]:
					var ny:=y+sign_y
					if ny>=0 and ny<1536 and tiles[ny*2304+x]==6:
						var rail:=Rail.new();rail.setup(x,y,sign_y);depth_root.add_child(rail);nodes.append(rail)
			var biome:int=regions[(y>>3)*288+(x>>3)]
			var h:int=absi(hash(Vector2i(x,y)))%1009
			var foot:=Vector2(x*32+16,y*32+32)
			if t in [9,10] and biome==1 and region_atlases.has("west"):
				var snow_slot:=2 if t==10 else h%2
				nodes.append(_sprite(region_atlases["west"],Rect2i(snow_slot*64,0,64,64),Vector2(32,58),foot,1.15 if t==10 else 1.65))
			elif t==9 or (t in [0,1] and h%25==0):
				var style:int
				if t!=9:style=7+h%4
				elif biome==0:style=[0,1,2,3,3,4,4,5,6][h%9]
				elif biome==1:style=h%3
				else:style=[2,4,5][h%3]
				var piece:=_sprite(TREES,Rect2i((style%6)*48,(style/6)*64,48,64),Vector2(24,56),foot,2.0)
				nodes.append(piece)
			elif t in [10,13,14,15]:
				var piece:=_sprite(PROP,Rect2i((t-9)*24,(0 if biome==0 else 1)*32,24,32),Vector2(12,28),foot,1.75)
				nodes.append(piece)
	chunks[key]=nodes

func _sprite(atlas:Texture2D,source:Rect2i,foot:Vector2,at:Vector2,magnify:float) -> Sprite2D:
	var sprite:=Sprite2D.new()
	sprite.texture=atlas
	sprite.region_enabled=true
	sprite.region_rect=source
	sprite.centered=false
	sprite.offset=-foot
	sprite.position=at
	sprite.scale=Vector2.ONE*magnify
	depth_root.add_child(sprite)
	return sprite

func update_actors(data: PackedFloat32Array,allowed:Dictionary={}) -> void:
	var player_loc := Vector2(data[2],data[3])*32
	var admitted:=0
	for id in room_visuals.keys():
		var cutaway=room_visuals[id]
		if not is_instance_valid(cutaway) or cutaway.is_queued_for_deletion():
			room_visuals.erase(id)
		else:
			cutaway.show_player(player_loc)
	for i in range(0,data.size(),18):
		var id := int(data[i])
		var pos := Vector2(data[i+2],data[i+3])*32
		if id != 1 and (pos.distance_to(player_loc)>1600 or (not allowed.is_empty() and not allowed.has(id))):
			if avatars.has(id):
				avatars[id].queue_free()
				avatars.erase(id)
			continue
		if not avatars.has(id):
			if id!=1 and admitted>=new_avatar_budget:continue
			admitted+=1
			var avatar = Avatar.new()
			avatar.tactical=tactical
			depth_root.add_child(avatar)
			avatars[id] = avatar
		avatars[id].apply_state(data.slice(i,i+18))
		if id==1:avatars[id].nameplate=player_caption

func player_pos() -> Vector2:
	return avatars[1].position if avatars.has(1) else Vector2(4208,3088)

func update_creatures(data:Array,player_level:int)->void:
	var keep:={}
	for row:Dictionary in data:
		var id:int=row.id
		keep[id]=true
		if not foes.has(id):
			var node:=CreatureView.new()
			node.tactical=tactical
			depth_root.add_child(node)
			foes[id]=node
		foes[id].sync_row(row,player_level)
	for id in foes.keys():
		if not keep.has(id):
			foes[id].queue_free()
			foes.erase(id)


func set_tactical(flag:bool)->void:
	if tactical==flag:return
	tactical=flag
	captions.visible=not flag
	previous_center=Vector2i(-100,-100)
	for actors in [avatars,foes]:
		for id in actors:
			actors[id].tactical=flag
			actors[id].queue_redraw()
