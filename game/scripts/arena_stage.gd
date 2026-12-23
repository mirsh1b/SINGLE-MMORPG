extends Node2D
# Visual only: native/arena/geometry.cpp is authority. One baked texture.
const RING:=preload("res://art/arena/tournament_ring.png")
const ORIGIN:=Vector2(-320,-160)
const SIZE:=Vector2(1408,896)
func _ready()->void:
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
func _draw()->void:
	draw_rect(Rect2(-2048,-2048,4864,4672),Color("#233b35"))
	draw_texture_rect(RING,Rect2(ORIGIN,SIZE),false)
