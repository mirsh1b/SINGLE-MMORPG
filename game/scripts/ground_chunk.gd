extends Node2D
# Ground nodes are presentation only; a discarded chunk never touches native simulation.
const TILE := 32
const CHUNK := 16
const WIDTH := 288
const HEIGHT := 192
const ART := preload("res://art/terrain.svg")
var tiles: PackedByteArray
var biomes: PackedByteArray
var key := Vector2i.ZERO

static func variant(x: int,y: int) -> int:
	return posmod(x * 37 + y * 61 + x * y * 13, 4)

static func ground(t: int, b: int) -> int:
	if t < 9:
		return t
	return [0,4,2,3,5,6][b]

func init_chunk(k: Vector2i, data: PackedByteArray, regions: PackedByteArray) -> void:
	key = k
	tiles = data
	biomes = regions
	position = Vector2(k * CHUNK * TILE)
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST

func _draw() -> void:
	for ly in CHUNK:
		for lx in CHUNK:
			var x := key.x * CHUNK + lx
			var y := key.y * CHUNK + ly
			if x < 0 or y < 0 or x >= WIDTH or y >= HEIGHT:
				continue
			var i := y * WIDTH + x
			var t := int(tiles[i])
			var g := ground(t,biomes[i])
			var rect := Rect2(lx*TILE,ly*TILE,TILE,TILE)
			draw_texture_rect_region(ART,rect,Rect2(g*16,variant(x,y)*16,16,16))
			# River shallows and bridge beam edges have real adjacency, not random marks.
			if t == 6:
				for d in [Vector2i(-1,0),Vector2i(1,0),Vector2i(0,-1),Vector2i(0,1)]:
					var nx: int = x + d.x
					var ny: int = y + d.y
					if nx < 0 or ny < 0 or nx >= WIDTH or ny >= HEIGHT:
						continue
					var near: int = tiles[ny*WIDTH+nx]
					if near != 6 and near != 7:
						var edge := rect
						if d.x != 0:
							edge.size.x = 3
							if d.x > 0: edge.position.x += TILE-3
						else:
							edge.size.y = 3
							if d.y > 0: edge.position.y += TILE-3
						draw_rect(edge,Color("#55b6ba"))
			if t == 7:
				if y > 0 and tiles[(y-1)*WIDTH+x] != 7:
					draw_rect(Rect2(rect.position.x,rect.position.y,TILE,5),Color("#674632"))
					draw_rect(Rect2(rect.position.x,rect.position.y,TILE,2),Color("#dca969"))
				if y < HEIGHT-1 and tiles[(y+1)*WIDTH+x] != 7:
					draw_rect(Rect2(rect.position.x,rect.end.y-5,TILE,5),Color("#674632"))
					draw_rect(Rect2(rect.position.x,rect.end.y-5,TILE,2),Color("#dca969"))
