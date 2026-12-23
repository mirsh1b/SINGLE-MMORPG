extends Node2D
# This single presentation node draws actual state after scene depth, leaving
# canopies and tall stalls unable to hide HP. Feet and gameplay stay unaltered.
var people:Dictionary
var creatures:Dictionary
func _process(_delta):queue_redraw()
func _draw():
	if not people:return
	var labels:Array[Rect2]=[]
	var font:=ThemeDB.fallback_font
	for id in people:
		var actor=people[id]
		if not is_instance_valid(actor) or actor.row.is_empty() or not actor.is_visible_in_tree():continue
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
	for id in creatures:
		var actor=creatures[id]
		if not is_instance_valid(actor) or actor.uid==0:continue
		var point:Vector2=actor.position
		var text:="%s · %d"%[actor.title,actor.level]
		var w:=font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,12).x+8
		var box:=Rect2(point+Vector2(-w/2,-68),Vector2(w,17))
		for step in 10:
			var busy:=false
			for ob in labels:
				if ob.grow(2).intersects(box):busy=true;break
			if not busy:break
			box.position.y-=18
		labels.append(box)
		if box.position.y<point.y-75:
			draw_line(box.get_center()+Vector2(0,8),point+Vector2(0,-45),Color("#35403acc"),1)
		draw_rect(box,Color("#152026ed"))
		draw_string(font,box.position+Vector2(4,13),text,HORIZONTAL_ALIGNMENT_LEFT,-1,12,actor.name_tint)
		draw_rect(Rect2(box.position+Vector2(2,17),Vector2(w-4,3)),Color("#452a30"))
		draw_rect(Rect2(box.position+Vector2(2,17),Vector2((w-4)*actor.hp/maxf(1,actor.maximum_hp),3)),Color("#ea6d64"))
