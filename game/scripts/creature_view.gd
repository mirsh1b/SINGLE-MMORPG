extends Node2D
const Marker=preload("res://scripts/unit_marker.gd")
var tactical:=false
const WEST := preload("res://art/creatures/west_foes.png")
const EAST := preload("res://art/creatures/east_foes.png")
var uid:=0
var kind:=0
var title:=""
var level:=0
var target:=Vector2.ZERO
var facing:=1
var walking:=false
var clock:=0.0
func sync_row(row:Dictionary)->void:
	var fresh:=uid==0
	uid=row.id;kind=row.kind;title=row.name;level=row.level
	target=Vector2(row.pos)*32.0;facing=row.facing;walking=row.walking
	if fresh:position=target
	queue_redraw()
func _process(dt:float)->void:
	position=position.lerp(target,1-exp(-20*dt))
	clock=clock+dt*6.5 if walking else 0.0
	queue_redraw()
func _draw()->void:
	if uid==0:return
	if tactical:
		Marker.draw_foe(self,level);return
	var frame:=int([1,0,2,0][int(clock)%4]) if walking else 0
	var region:=Rect2(frame*48,(kind%4)*48,48,48)
	draw_set_transform(Vector2.ZERO,0,Vector2(1,.37))
	draw_circle(Vector2.ZERO,15,Color("#26332688"))
	draw_set_transform(Vector2.ZERO,0,Vector2(facing*1.35,1.35))
	draw_texture_rect_region(EAST if kind>=4 else WEST,Rect2(-24,-43,48,48),region)
	draw_set_transform(Vector2.ZERO)
	var font:=ThemeDB.fallback_font
	var text:="%s · %d"%[title,level]
	var w:=font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,12).x
	var at:=Vector2(-w/2,-55)
	draw_string_outline(font,at,text,HORIZONTAL_ALIGNMENT_LEFT,-1,12,4,Color("#2b201f"))
	draw_string(font,at,text,HORIZONTAL_ALIGNMENT_LEFT,-1,12,Color("#ffe3c3"))
