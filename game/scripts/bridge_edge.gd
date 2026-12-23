extends Node2D
# The rail stands on the lip outside the playable hull, directly over water.
const MARKERS:=preload("res://art/bridge_heraldry.png")
var cell:=Vector2i.ZERO
var side:=1
func setup(x:int,y:int,d:int):
	cell=Vector2i(x,y);side=d
	position=Vector2(x*32,(y+(1 if d>0 else 0))*32)
func _draw():
	var dark:=Color("#514839")
	draw_rect(Rect2(0,-9,32,13),dark)
	draw_rect(Rect2(0,-7,32,7),Color("#8e816b"))
	draw_rect(Rect2(0,-8,32,2),Color("#cabda1"))
	draw_rect(Rect2(0,-30,32,6),Color("#6a4b33"))
	draw_rect(Rect2(0,-30,32,2),Color("#cf9e60"))
	draw_rect(Rect2(0,-19,32,3),Color("#916a46"))
	if cell.x%3==0:
		draw_rect(Rect2(1,-31,5,26),Color("#694b34"))
		draw_rect(Rect2(1,-32,5,3),Color("#e4bf87"))
	if cell.x%6!=0:return
	var style:=2 if cell.x%12==6 else (0 if cell.x<145*8 else 1)
	draw_texture_rect_region(MARKERS,Rect2(-22,-67,55,77),Rect2(style*40,0,40,56))
