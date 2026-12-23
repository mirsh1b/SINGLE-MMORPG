extends Node2D
const Threat=preload("res://scripts/level_threat.gd")
var name_tint:=Color.WHITE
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
var hp:=0
var maximum_hp:=1
var selected:=false
var walking:=false
var clock:=0.0
func sync_row(row:Dictionary,player_level:int)->void:
	hp=int(row.get("hp",0));maximum_hp=int(row.get("max_hp",1));selected=bool(row.get("selected",false))
	var fresh:=uid==0
	uid=row.id;kind=row.kind;title=row.name;level=row.level
	name_tint=Threat.tint(level,player_level)
	target=Vector2(row.pos)*32.0;facing=row.facing;walking=row.walking
	if fresh:position=target
	queue_redraw()
func _process(dt:float)->void:
	position=position.lerp(target,1-exp(-20*dt))
	clock=clock+dt*6.5 if walking else 0.0
	queue_redraw()
func _draw()->void:
	if uid==0:return
	if selected:draw_arc(Vector2.ZERO,19,0,TAU,32,Color("#ffc96d"),3,true)
	if tactical:
		Marker.draw_foe(self,level,name_tint);return
	var frame:=int([1,0,2,0][int(clock)%4]) if walking else 0
	var region:=Rect2(frame*48,(kind%4)*48,48,48)
	draw_set_transform(Vector2.ZERO,0,Vector2(1,.37))
	draw_circle(Vector2.ZERO,15,Color("#26332688"))
	draw_set_transform(Vector2.ZERO,0,Vector2(facing*1.35,1.35))
	draw_texture_rect_region(EAST if kind>=4 else WEST,Rect2(-24,-43,48,48),region)
	draw_set_transform(Vector2.ZERO)
