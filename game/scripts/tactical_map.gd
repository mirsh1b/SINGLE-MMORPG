extends Control
# A local 96×60 sample of the actual collision map, not a second world atlas.
const W:=96
const H:=60
const COLORS:=[Color("#76a04c"),Color("#47814e"),Color("#ae895b"),Color("#d4b674"),Color("#b2c5ca"),Color("#8b7474"),Color("#3988a9"),Color("#a87e51"),Color("#c2a073"),Color("#245f4b"),Color("#6b7166"),Color("#406a88"),Color("#77817d"),Color("#99845d"),Color("#a77d57"),Color("#71646d"),Color("#c2b9a2"),Color("#aca994"),Color("#625f4e"),Color("#bd8954"),Color("#734829")]
var instance_data:Dictionary={}
var contact_ids:=PackedInt32Array()
var data:PackedByteArray
var anchor:=Vector2i(-200,-200)
var img:ImageTexture
var visible_tiles:=Vector2(43,24)
var pins:=PackedVector2Array()
func setup(tiles:PackedByteArray) -> void:
	data=tiles;texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST;mouse_filter=Control.MOUSE_FILTER_IGNORE
func update_actors(row:PackedFloat32Array):
	if int(instance_data.get("space",0)):
		pins.clear();contact_ids.clear()
		var accepted:Dictionary=instance_data.actors
		for i in range(0,row.size(),18):
			var id:=int(row[i])
			if accepted.has(id):
				pins.append(Vector2(row[i+2],row[i+3])-Vector2(instance_data.origin));contact_ids.append(id)
		anchor=Vector2i(-200,-200);queue_redraw();return
	var pos:=Vector2(row[2],row[3])
	var center:=Vector2i(pos.floor())
	if center!=anchor:
		anchor=center
		var m:=Image.create_empty(W,H,false,Image.FORMAT_RGB8)
		for y in H:
			for x in W:
				var p:=center+Vector2i(x-W/2,y-H/2)
				var tile:=6
				if p.x>=0 and p.x<2304 and p.y>=0 and p.y<1536:tile=data[p.y*2304+p.x]
				m.set_pixel(x,y,COLORS[tile])
		if img:img.update(m)
		else:img=ImageTexture.create_from_image(m)
	pins.clear()
	for i in range(0,row.size(),18):
		pins.append(Vector2(row[i+2],row[i+3])-Vector2(center))
	queue_redraw()
func _draw():
	if int(instance_data.get("space",0)):
		var dims:=Vector2(instance_data.width,instance_data.height)
		var unit:=minf(size.x/dims.x,size.y/dims.y)
		var offset:=(size-dims*unit)*.5
		draw_rect(Rect2(Vector2.ZERO,size),Color("#324637"))
		draw_rect(Rect2(offset,dims*unit),Color("#827b67"))
		draw_rect(Rect2(offset+Vector2.ONE*unit,(dims-2*Vector2.ONE)*unit),Color("#bba46f"))
		for box:Vector2 in [Vector2(8,5),Vector2(14,11)]:draw_rect(Rect2(offset+box*unit,Vector2(2,2)*unit),Color("#55564b"))
		for i in pins.size():
			var center:=offset+pins[i]*unit
			draw_circle(center,3.8,Color("#263431"));draw_circle(center,2.4,Color("#f9d471") if contact_ids[i]==1 else Color("#dc6d5f"))
		return
	if not img:return
	draw_texture_rect(img,Rect2(Vector2.ZERO,size),false)
	var scale_px:=size/Vector2(W,H)
	var camera_box:=Rect2(size/2-visible_tiles*.5*scale_px,visible_tiles*scale_px)
	draw_rect(camera_box,Color("#f5e6ae99"),false,1)
	for i in range(pins.size()-1,-1,-1):
		var p:=size/2+pins[i]*scale_px
		if not Rect2(Vector2.ZERO,size).has_point(p):continue
		draw_circle(p,3.8 if i==0 else 2,Color("#223839"))
		draw_circle(p,2.4 if i==0 else 1.3,Color("#ffdd72") if i==0 else Color("#bcf0ec"))
