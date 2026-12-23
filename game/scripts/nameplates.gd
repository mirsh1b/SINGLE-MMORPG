extends Node2D
# This single presentation node draws actual state after scene depth, leaving
# canopies and tall stalls unable to hide HP. Feet and gameplay stay unaltered.
var people:Dictionary
func _process(_delta):queue_redraw()
func _draw():
	if not people:return
	var labels:Array[Rect2]=[]
	var font:=ThemeDB.fallback_font
	for id in people:
		var actor=people[id]
		if not is_instance_valid(actor) or actor.row.is_empty():continue
		var point:Vector2=actor.position
		var txt:="%s  %d"%[actor.nameplate,int(actor.row[6])]
		var w:=maxf(51,font.get_string_size(txt,HORIZONTAL_ALIGNMENT_LEFT,-1,12).x+10)
		var box:=Rect2(point+Vector2(-w/2,-72),Vector2(w,18))
		for step in 5:
			var busy:=false
			for ob in labels:
				if ob.grow(1).intersects(box):busy=true;break
			if not busy:break
			box.position.y-=17
		labels.append(box)
		if box.position.y<point.y-77:draw_line(box.get_center()+Vector2(0,8),point+Vector2(0,-48),Color("#40533dcc"),1)
		draw_rect(Rect2(box.position,Vector2(w,14)),Color("#15211bed"))
		draw_string(font,box.position+Vector2(5,11),txt,HORIZONTAL_ALIGNMENT_LEFT,-1,12,Color("#ffe093") if id==1 else Color("#f0efe2"))
		var pos:=Vector2(point.x-21,box.position.y+15)
		draw_rect(Rect2(pos,Vector2(42,4)),Color("#264535"))
		draw_rect(Rect2(pos+Vector2(1,1),Vector2(40*actor.row[7]/maxf(1,actor.row[8]),2)),Color("#86d562"))
