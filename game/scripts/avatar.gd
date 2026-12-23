extends Node2D
const Marker=preload("res://scripts/unit_marker.gd")
var tactical:=false
const ART := preload("res://art/guild_heroes.png")
const NAMES := ["Герой","Лисса","Рун","Кай","Мира","Тарен","Брен","Ная","Альрик"]
const ROLES := ["Воин","Лучник","Маг"]
var id := 0
var job := 0
var nameplate := ""
var row := PackedFloat32Array()
var desired := Vector2.ZERO
var walk_clock := 0.0
var fresh := true

func apply_state(data: PackedFloat32Array) -> void:
	row = data
	id = int(data[0])
	job = int(data[1])
	nameplate = NAMES[id-1] if id <= NAMES.size() else "Житель %d" % id
	desired = Vector2(data[2],data[3])*32.0
	if fresh:
		position = desired
		fresh = false
	queue_redraw()

func _process(delta: float) -> void:
	if row.is_empty():
		return
	position = position.lerp(desired,1.0-exp(-18.0*delta))
	if row[5] > 0.02:
		walk_clock += delta * (5.0 + row[5])
	else:
		walk_clock = 0.0
	queue_redraw()

func _draw() -> void:
	if row.is_empty():
		return
	if tactical:
		Marker.draw_unit(self,job,id==1,row[7]/maxf(row[8],1))
		return
	var f := 0 if row[5] <= 0.02 else [1,0,2,0][int(walk_clock)%4] as int
	var region := Rect2((int(row[4])*3+f)*40,job*48,40,48)
	if id == 1:
		draw_circle(Vector2(0,-2),16.0,Color("#ffe17e"),false,2.5)
	draw_set_transform(Vector2.ZERO,0,Vector2(1.0,0.42))
	draw_circle(Vector2(0,0),12.0,Color(0.055,0.10,0.10,0.46))
	draw_set_transform(Vector2.ZERO)
	draw_texture_rect_region(ART,Rect2(-22,-49.5,44,52.8),region)
