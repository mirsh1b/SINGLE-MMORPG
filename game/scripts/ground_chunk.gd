extends Node2D
# Sixteen physical tiles per chunk. Only the view is streamed, not the simulation.
const WEST_GROUND:=preload("res://art/regions/west_ground.png")
const TILE := 32
const CHUNK := 16
const WIDTH := 2304
const HEIGHT := 1536
const RIVER:=preload("res://art/river_deck.png")
const ART := preload("res://art/terrain.svg")
const GROUND := preload("res://art/district_ground.svg")
const COURT := preload("res://art/courtyard.png")
var tiles: PackedByteArray
var biomes: PackedByteArray
var key := Vector2i.ZERO

static func variant(x:int,y:int) -> int:
	var h := (x*911+y*1321+x*y*27) ^ ((x*37+y*113)>>2)
	return posmod(h,8)

func init_chunk(k:Vector2i,data:PackedByteArray,regions:PackedByteArray) -> void:
	key=k
	tiles=data
	biomes=regions
	position=Vector2(k*CHUNK*TILE)
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST

func _at(x:int,y:int) -> int:
	return tiles[y*WIDTH+x] if x>=0 and y>=0 and x<WIDTH and y<HEIGHT else 6

func _draw() -> void:
	for ly in CHUNK:
		for lx in CHUNK:
			var x:=key.x*CHUNK+lx
			var y:=key.y*CHUNK+ly
			var t:=_at(x,y)
			var b:int=biomes[(y>>3)*288+(x>>3)]
			var material:=-1
			match t:
				0: material=5
				1: material=6
				6: material=3
				7: material=4
				8: material=2
				16: material=0
				17: material=1
			if t>=9 and t<=15 and b==0: material=5
			var v:=variant(x,y)
			var r:=Rect2(lx*TILE,ly*TILE,TILE,TILE)
			if (b==0 and (y>>3)<143 and t in [0,1,9,10]) or (b==1 and t in [4,9,10]):
				var slot:=0 if b==0 else 1
				draw_texture_rect_region(WEST_GROUND,r,Rect2(slot*512+(x%32)*16,(y%32)*16,16,16))
			elif t==6 or t==7:
				var slot:=0 if t==7 else 1
				draw_texture_rect_region(RIVER,r,Rect2(slot*128+(x%8)*16,(y%8)*16,16,16))
			elif t in [16,17] or material==5:
				var slot:=0 if t==16 else 1 if t==17 else 2
				draw_texture_rect_region(COURT,r,Rect2(slot*128+(x%8)*16,(y%8)*16,16,16))
			elif material>=0:
				draw_texture_rect_region(GROUND,r,Rect2(material*16,v*16,16,16))
			else:
				var col:int=t if t<6 else [0,4,2,3,5,6][b]
				draw_texture_rect_region(ART,r,Rect2(col*16,(v%4)*16,16,16))
			if t in [6,7,16,17]:
				for d in [Vector2i.UP,Vector2i.DOWN,Vector2i.LEFT,Vector2i.RIGHT]:
					var nxt:=_at(x+d.x,y+d.y)
					var shore:bool=t==6 and nxt not in [6,7]
					var rail:bool=t==7 and d.y!=0 and nxt==6
					var curb:bool=t in [16,17] and nxt in [0,1]
					if not (rail or shore or curb):continue
					var a:=r.position
					if d==Vector2i.DOWN:a.y+=29
					if d==Vector2i.RIGHT:a.x+=29
					var strip:=Vector2(32,3) if d.y else Vector2(3,32)
					draw_rect(Rect2(a,strip),Color("#77caca") if shore else Color("#aea387") if curb else Color("#b37d43"))
					if rail and x%3==0:draw_rect(Rect2(a-Vector2(0,7),Vector2(5,12)),Color("#584136"))
