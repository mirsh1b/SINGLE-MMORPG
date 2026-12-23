extends Node2D
const Names=preload("res://scripts/room_names.gd")
var kind:=4
func _draw():
	var font:=ThemeDB.fallback_font
	var text:="%s   %s"%[Names.SEALS[kind],Names.title(kind)]
	var w:=maxf(84,font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,15).x+20)
	draw_rect(Rect2(-4,-8,8,19),Color("#68492e"))
	draw_rect(Rect2(-w/2,-31,w,25),Color("#cba76b"))
	draw_rect(Rect2(-w/2+2,-29,w-4,21),Color("#213b37"))
	draw_string(font,Vector2(-w/2,-14),text,HORIZONTAL_ALIGNMENT_CENTER,w,15,Color("#ffe4aa"))
