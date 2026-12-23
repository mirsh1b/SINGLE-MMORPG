extends Control
var ink:=Color.WHITE
var max_value:=1.0
var value:=1.0:
	set(v):value=v;queue_redraw()
func _draw():
	draw_rect(Rect2(Vector2.ZERO,size),Color("#35464b"))
	draw_rect(Rect2(0,0,size.x*clampf(value/maxf(1,max_value),0,1),size.y),ink)
	if size.y>4:draw_rect(Rect2(0,0,size.x*clampf(value/maxf(1,max_value),0,1),1),ink.lightened(.23))
