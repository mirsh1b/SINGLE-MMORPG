extends RefCounted
# Tactical emblems are world-space at a known tactical zoom; they are not actors.
static func draw_unit(node:Node2D,job:int,primary:bool,health:float)->void:
	var c:=Vector2(0,-14)
	var accent:Color=[Color("#efaa75"),Color("#98d2aa"),Color("#bcacff")][job]
	var ink:=Color("#fff6d8")
	node.draw_circle(c+Vector2(0,3),23,Color("#172625a8"))
	node.draw_circle(c,22,Color("#162d34"))
	node.draw_arc(c,21.0,0,TAU,40,Color("#f9d775") if primary else accent,3,true)
	if job==0: # Shield: the centre point and shoulder mark distinguish a warrior at a glance.
		node.draw_colored_polygon(PackedVector2Array([c+Vector2(-10,-8),c+Vector2(0,-12),c+Vector2(10,-8),c+Vector2(8,3),c+Vector2(0,12),c+Vector2(-8,3)]),accent)
		node.draw_line(c+Vector2(0,-8),c+Vector2(0,7),ink,2,true)
	elif job==1:
		node.draw_polyline(PackedVector2Array([c+Vector2(-8,-11),c+Vector2(4,-4),c+Vector2(7,3),c+Vector2(8,11)]),accent,3,true)
		node.draw_line(c+Vector2(-8,-11),c+Vector2(8,11),ink,1.8,true)
		node.draw_line(c+Vector2(-8,7),c+Vector2(8,-6),ink,3,true)
		node.draw_line(c+Vector2(8,-6),c+Vector2(3,-5),ink,2,true)
	else:
		node.draw_line(c+Vector2(-7,10),c+Vector2(5,-6),ink,3,true)
		node.draw_colored_polygon(PackedVector2Array([c+Vector2(5,-13),c+Vector2(11,-7),c+Vector2(5,0),c+Vector2(0,-7)]),accent)
	var at:=c+Vector2(-18,24)
	node.draw_rect(Rect2(at,Vector2(36,5)),Color("#23302d"))
	node.draw_rect(Rect2(at+Vector2(1,1),Vector2(34*clampf(health,0,1),3)),Color("#99d98b"))
static func draw_foe(node:Node2D,level:int)->void:
	var mid:=Vector2(0,-12)
	var verts:=PackedVector2Array([mid+Vector2(0,-18),mid+Vector2(17,0),mid+Vector2(0,18),mid+Vector2(-17,0)])
	node.draw_colored_polygon(verts,Color("#693e3b"))
	verts.append(verts[0]);node.draw_polyline(verts,Color("#e79d80"),2.5,true)
	node.draw_string(ThemeDB.fallback_font,mid+Vector2(-14,6),str(level),HORIZONTAL_ALIGNMENT_CENTER,28,16,Color("#fff5d8"))
