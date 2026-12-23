extends Node2D
const Ground = preload("res://scripts/ground_chunk.gd")
const Avatar = preload("res://scripts/avatar.gd")
const PROP := preload("res://art/props.svg")
const CHUNK_WORLD := 512.0
var ground_root := Node2D.new()
var depth_root := Node2D.new()
var chunks := {}
var avatars := {}
var tiles := PackedByteArray()
var regions := PackedByteArray()
var previous_center := Vector2i(-100,-100)
var goal := Vector2(-1,-1)

func setup(data: PackedByteArray,b: PackedByteArray) -> void:
	tiles = data
	regions = b
	add_child(ground_root)
	add_child(depth_root)
	depth_root.y_sort_enabled = true
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST

func update_chunks(center: Vector2) -> void:
	var ck := Vector2i(floori(center.x/CHUNK_WORLD),floori(center.y/CHUNK_WORLD))
	if ck == previous_center:
		return
	previous_center = ck
	var keep := {}
	for cy in range(ck.y-2,ck.y+3):
		for cx in range(ck.x-2,ck.x+3):
			if cx < 0 or cy < 0 or cx >= 18 or cy >= 12:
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
	land.init_chunk(key,tiles,regions)
	ground_root.add_child(land)
	var nodes: Array[Node] = [land]
	for y in range(key.y*16,key.y*16+16):
		for x in range(key.x*16,key.x*16+16):
			var t: int = tiles[y*288+x]
			if t < 9:
				continue
			var sprite := Sprite2D.new()
			sprite.texture = PROP
			sprite.region_enabled = true
			var style := 1 if regions[y*288+x] == 1 or regions[y*288+x] == 2 or regions[y*288+x] == 3 else 0
			sprite.region_rect = Rect2((t-9)*24,style*32,24,32)
			sprite.position = Vector2(x*32+16,y*32+25)
			sprite.scale = Vector2(1.75,1.75)
			sprite.offset = Vector2(0,-12)
			depth_root.add_child(sprite)
			nodes.append(sprite)
	chunks[key] = nodes

func update_actors(data: PackedFloat32Array) -> void:
	var player_loc := Vector2(data[2],data[3])*32
	for i in range(0,data.size(),18):
		var id := int(data[i])
		var pos := Vector2(data[i+2],data[i+3])*32
		if id != 1 and pos.distance_to(player_loc) > 1600:
			if avatars.has(id):
				avatars[id].queue_free()
				avatars.erase(id)
			continue
		if not avatars.has(id):
			var avatar = Avatar.new()
			depth_root.add_child(avatar)
			avatars[id] = avatar
		avatars[id].apply_state(data.slice(i,i+18))

func player_pos() -> Vector2:
	return avatars[1].position if avatars.has(1) else Vector2(4208,3088)
