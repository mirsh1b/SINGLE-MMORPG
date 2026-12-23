extends Control
signal travel_requested(tile:Vector2)
const COLORS := [
	Color("#679a53"),Color("#51884b"),Color("#c59761"),Color("#e0c17e"),
	Color("#b0c5cd"),Color("#98746e"),Color("#28788e"),Color("#cea56c"),
	Color("#d8b27b"),Color("#30644d"),Color("#666e6b"),Color("#dfad79"),
	Color("#afb8b1"),Color("#e6bc72"),Color("#ffe3a2"),Color("#9e7894")]
const REGIONS := ["Зелёный дол","Белый хребет","Рубеж","Пески","Пепельные земли"]
const LABELS := [Vector2(75,68),Vector2(116,23),Vector2(178,107),Vector2(226,157),Vector2(221,32)]
var terrain_tex: ImageTexture
var landmarks: Array
var player := Vector2.ZERO
var big := false
var world_scale:float=1.0

func setup(tiles:PackedByteArray,places:Array,is_big:bool,_regions:PackedByteArray=PackedByteArray()) -> void:
	big = is_big
	landmarks = places
	var img := Image.create_empty(288,192,false,Image.FORMAT_RGBA8)
	for y in 192:
		for x in 288:
			var c: Color = COLORS[tiles[y*288+x]]
			var variation := float((x*13+y*23+x*y)%7-3)*0.014
			img.set_pixel(x,y,c.lightened(variation) if variation>=0 else c.darkened(-variation))
	terrain_tex = ImageTexture.create_from_image(img)
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	mouse_filter = Control.MOUSE_FILTER_STOP if big else Control.MOUSE_FILTER_IGNORE
	queue_redraw()

func _map_rect() -> Rect2:
	var scale_factor := minf(size.x/288.0,size.y/192.0)
	var s := Vector2(288,192)*scale_factor
	return Rect2((size-s)*0.5,s)

func _draw() -> void:
	if not terrain_tex:
		return
	var box := _map_rect()
	draw_rect(Rect2(Vector2.ZERO,size),Color("#14272c"))
	draw_texture_rect(terrain_tex,box,false)
	draw_rect(box,Color("#b69a62"),false,2)
	var ratio := box.size.x/288.0
	for place in landmarks:
		var p:Vector2 = box.position + place.position*ratio/world_scale
		if big:
			var font := ThemeDB.fallback_font
			draw_rect(Rect2(p-Vector2(4,4),Vector2(8,8)),Color("#23343a"))
			draw_circle(p,3.0,Color("#f8d695"))
			var title:String = place.name
			draw_string_outline(font,p+Vector2(6,-6),title,HORIZONTAL_ALIGNMENT_LEFT,-1,13,3,Color("#15282a"))
			draw_string(font,p+Vector2(6,-6),title,HORIZONTAL_ALIGNMENT_LEFT,-1,13,Color("#f1e4bc"))
		else:
			draw_circle(p,2,Color("#efc777"))
	if big:
		for i in REGIONS.size():
			var p:Vector2 = box.position+LABELS[i]*ratio
			draw_string_outline(ThemeDB.fallback_font,p,REGIONS[i],HORIZONTAL_ALIGNMENT_LEFT,-1,18,4,Color("#244548"))
			draw_string(ThemeDB.fallback_font,p,REGIONS[i],HORIZONTAL_ALIGNMENT_LEFT,-1,18,Color("#f7f0d7"))
	var dot_pos := box.position + player*ratio/world_scale
	draw_circle(dot_pos,5 if big else 3,Color("#122828"))
	draw_circle(dot_pos,3.5 if big else 2,Color("#fff6c8"))

func _gui_input(event:InputEvent) -> void:
	if big and event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		var box := _map_rect()
		if box.has_point(event.position):
			travel_requested.emit((event.position-box.position)/box.size*Vector2(288,192)*world_scale)
