extends Control
const Names=preload("res://scripts/room_names.gd")
var kind:=4
var sequence:=0
var anim:Tween
func _ready():
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	size=Vector2(314,62);hide()
func enter(type:int):
	kind=type;sequence+=1
	if anim:anim.kill()
	modulate.a=0;show();queue_redraw()
	anim=create_tween()
	anim.tween_property(self,"modulate:a",1.0,.22)
	anim.tween_interval(2.5)
	anim.tween_property(self,"modulate:a",0.0,.42)
	anim.tween_callback(hide)
func leave():
	if anim:anim.kill()
	hide()
func _draw():
	var f:=ThemeDB.fallback_font
	draw_rect(Rect2(0,4,size.x,52),Color("#142b2cea"))
	for y in [4,55]:
		draw_line(Vector2(22,y),Vector2(size.x-22,y),Color("#ba9558"),1.5)
	for x in [9,size.x-9]:
		draw_colored_polygon(PackedVector2Array([Vector2(x-4,29),Vector2(x,25),Vector2(x+4,29),Vector2(x,33)]),Color("#ebbe76"))
	draw_string(f,Vector2(0,20),"Л И П О В Е Ц",HORIZONTAL_ALIGNMENT_CENTER,size.x,11,Color("#97b6aa"))
	draw_string(f,Vector2(0,46),Names.title(kind),HORIZONTAL_ALIGNMENT_CENTER,size.x,23,Color("#ffe6b1"))
