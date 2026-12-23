extends Node2D
# 24x18 physical ring. Mirrored obstructions agree with native/arena/geometry.cpp.
const CELL:=32
func flag_at(p:Vector2,ink:Color):
	draw_rect(Rect2(p,Vector2(5,69)),Color("#c79d62"));var q:=p+Vector2(3,3)
	draw_colored_polygon(PackedVector2Array([q,q+Vector2(28,0),q+Vector2(28,36),q+Vector2(15,28),q+Vector2(0,39)]),ink)
	draw_line(q+Vector2(6,7),q+Vector2(22,25),Color("#ebd29c"),3);draw_line(q+Vector2(22,7),q+Vector2(6,25),Color("#ebd29c"),3)
func _draw():
	draw_rect(Rect2(-64,-56,896,690),Color("#202e35"))
	for y in 18:
		for x in 24:
			var p:=Vector2(x,y)*CELL
			var edge:=not x or not y or x==23 or y==17
			var n:=absi(hash(Vector2i(x,y)))%6
			var stone:=Color("#77756d").lightened(n*.012) if not edge else Color("#52616a").lightened(n*.035)
			draw_rect(Rect2(p,Vector2(32,32)),Color("#414a4a"));draw_rect(Rect2(p+Vector2(1,1),Vector2(30,30)),stone)
			draw_line(p+Vector2(2,2),p+Vector2(28,2),stone.lightened(.11),1)
			if not edge and n==2:draw_line(p+Vector2(15,0),p+Vector2(11,7),stone.darkened(.14),1)
	for i in [1,2]:
		draw_rect(Rect2(40+i*3,40+i*3,688-i*6,496-i*6),Color("#9b895f"),false,1)
	var c:=Vector2(384,288)
	for r in [48,53,71,75]:draw_arc(c,r,0,TAU,64,Color("#a99c77"),2,true)
	for j in 8:
		var v:=Vector2.RIGHT.rotated(j*PI/4)
		draw_line(c+v*54,c+v*67,Color("#cabb8d"),3)
	for b:Vector2 in [Vector2(8,5),Vector2(14,11)]:
		var p:=b*CELL
		draw_rect(Rect2(p+Vector2(5,7),Vector2(65,62)),Color("#394044a8"))
		draw_rect(Rect2(p,Vector2(64,64)),Color("#415059"))
		draw_rect(Rect2(p+Vector2(3,3),Vector2(58,53)),Color("#889299"))
		draw_rect(Rect2(p+Vector2(7,7),Vector2(50,42)),Color("#626f74"))
		draw_rect(Rect2(p+Vector2(12,12),Vector2(40,32)),Color("#828b85"))
	for p:Vector2 in [Vector2(11,-20),Vector2(11,474)]:flag_at(p,Color("#4299ad"))
	for p:Vector2 in [Vector2(729,-20),Vector2(729,474)]:flag_at(p,Color("#ad5858"))
