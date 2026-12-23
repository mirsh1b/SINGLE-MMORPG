extends Control
signal activated
var kind:=0
var shortcut:=""
var cooldown:=0
var hover:=false
const COLORS:=[Color("#72c8f2"),Color("#eeb763"),Color("#86ca94")]
func setup(which:int,key:String,tip:String):
	kind=which;shortcut=key;tooltip_text=tip
	mouse_filter=Control.MOUSE_FILTER_STOP
	mouse_entered.connect(func():hover=true;queue_redraw())
	mouse_exited.connect(func():hover=false;queue_redraw())
func _gui_input(e):
	if e is InputEventMouseButton and e.pressed and e.button_index==MOUSE_BUTTON_LEFT:
		activated.emit();accept_event()
func poly(points:Array,colour:Color):
	draw_colored_polygon(PackedVector2Array(points),colour)
func _draw():
	var rim:Color=COLORS[kind]
	draw_rect(Rect2(1,1,44,44),Color("#101b21"))
	draw_rect(Rect2(2,2,42,42),rim.lightened(.16) if hover else Color("#737360"),false,2)
	draw_rect(Rect2(5,5,36,36),Color("#203239"))
	draw_rect(Rect2(7,7,32,32),rim.darkened(.68))
	match kind:
		0:
			poly([Vector2(12,30),Vector2(20,21),Vector2(19,12),Vector2(29,13),Vector2(31,24),Vector2(27,30),Vector2(18,34),Vector2(12,34)],rim)
			poly([Vector2(18,31),Vector2(27,26),Vector2(30,21),Vector2(32,26),Vector2(27,32),Vector2(17,35),Vector2(12,34)],Color("#365b81"))
			draw_line(Vector2(19,16),Vector2(28,18),Color("#e2f5ee"),3)
			for i in 3:draw_line(Vector2(9+i,22+i*3),Vector2(15+i,20+i*3),rim.lightened(.2),1.4)
		1:
			poly([Vector2(9,24),Vector2(16,18),Vector2(26,18),Vector2(28,21),Vector2(24,23),Vector2(31,20),Vector2(35,21),Vector2(26,30),Vector2(17,32)],rim)
			draw_line(Vector2(9,24),Vector2(15,32),Color("#a96840"),5)
			draw_circle(Vector2(25,13),5,Color("#bb872e"));draw_circle(Vector2(25,12),4,Color("#ffe18a"))
		2:
			poly([Vector2(9,15),Vector2(18,11),Vector2(26,15),Vector2(35,11),Vector2(35,31),Vector2(27,35),Vector2(18,31),Vector2(9,35)],Color("#e1c88c"))
			poly([Vector2(18,11),Vector2(26,15),Vector2(26,34),Vector2(18,31)],Color("#a8a67d"))
			draw_polyline(PackedVector2Array([Vector2(12,28),Vector2(21,19),Vector2(26,24),Vector2(32,19)]),Color("#638b70"),2)
			draw_circle(Vector2(31,19),2.6,Color("#a9483b"))
	if cooldown>0:
		draw_rect(Rect2(5,5,36,36),Color("#10242dcc"))
		draw_string(ThemeDB.fallback_font,Vector2(6,30),str(cooldown),HORIZONTAL_ALIGNMENT_CENTER,34,17,Color.WHITE)
	draw_rect(Rect2(15,38,16,13),Color("#172327"))
	draw_string(ThemeDB.fallback_font,Vector2(15,49),shortcut,HORIZONTAL_ALIGNMENT_CENTER,16,11,Color("#f9e3b0"))
