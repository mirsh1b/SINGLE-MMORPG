extends Control
## Painted atlas is a presentation layer. Position, destination, path and
## population are supplied by the actual game; nothing is teleported by the UI.
signal travel_requested(tile:Vector2)
signal destination_selected(tile:Vector2)
signal close_requested
const Cartography = preload("res://scripts/cartography.gd")
const Atlas = preload("res://art/map_atlas.webp")
const Passages = preload("res://scripts/map_passages.gd")
const Notes=preload("res://scripts/map_annotations.gd")
const Chrome = preload("res://scripts/map_chrome.gd")
const REGIONS := ["Зелёный дол","Белый хребет","Рубеж","Пески","Пепельные земли","Море"]
const BLOCKED := [6,9,10,11,12]
const CREAM := Color("#fff1cc")
const GOLD := Color("#ffcf72")
const SEA := Color("#04353a")
var chart := Cartography.new()
var chrome = Chrome.new()
var annotations=Notes.new()
var political:=false
var planned_selection:Dictionary={}
var terrain := PackedByteArray()
var biomes := PackedByteArray()
var landmarks:Array = []
var big:=false
var world_scale:float=1.0
var online_count:int=0
var current_region:int=0
var player:=Vector2.ZERO
var zoom:=1.0
var focus:=Cartography.SHEET/2
var regional:=false
var selected:=Vector2.INF
var selected_name:=""
var selected_ok:=false
var route:=PackedVector2Array()
var dragging:=false
var moved:=false
var down_at:=Vector2.ZERO
var icon_sheet:Texture2D
var buttons:Dictionary={}
var crossings:Array=[]
var route_cells:=0.0

func setup(tiles:PackedByteArray,places:Array,is_big:bool,regions:PackedByteArray=PackedByteArray()) -> void:
	terrain=tiles; landmarks=places; big=is_big; biomes=regions
	if big:crossings=Passages.find_bridges(tiles)
	clip_contents=true
	mouse_filter=Control.MOUSE_FILTER_STOP if big else Control.MOUSE_FILTER_IGNORE
	texture_filter=CanvasItem.TEXTURE_FILTER_LINEAR
	if ResourceLoader.exists("res://art/cartography.svg"):
		icon_sheet=load("res://art/cartography.svg")
	visibility_changed.connect(_opened)
	queue_redraw()

func _opened() -> void:
	if visible and is_visible_in_tree() and big: queue_redraw()
	if not is_visible_in_tree():
		dragging=false
		moved=false
		selected=Vector2.INF
		planned_selection.clear()
		route.clear()

func fit_scale() -> float:
	return maxf(0.0001,minf(size.x/Cartography.SHEET.x,size.y/Cartography.SHEET.y))
func fixed_chrome() -> bool:
	var scale_now:=fit_scale()
	return big and zoom==1.0 and sheet_point(Vector2.ZERO).length()<2.0 and absf(clampf(scale_now,0.58,1.35)-scale_now)<0.00005
func sheet_point(p:Vector2) -> Vector2:
	return (p-focus)*fit_scale()*zoom+size*0.5
func screen_point(p:Vector2) -> Vector2:
	return (p-size*0.5)/(fit_scale()*zoom)+focus
func world_to_screen(p:Vector2) -> Vector2:
	return sheet_point(chart.project(p/world_scale))
func _limit_focus() -> void:
	var half:=size*0.5/(fit_scale()*zoom)
	for k in 2:
		focus[k]=Cartography.SHEET[k]*0.5 if half[k]>=Cartography.SHEET[k]*0.5 else clampf(focus[k],half[k],Cartography.SHEET[k]-half[k])
func _zoom_at(r:float,anchor:Vector2) -> void:
	var held:=screen_point(anchor)
	zoom=clampf(zoom*r,1.0,5.0)
	focus+=held-screen_point(anchor)
	_limit_focus()
	queue_redraw()
func set_zone_query(query:Callable)->void:
	annotations.setup(self,query)
	queue_redraw()

func choose_politics()->void:
	choose_view(false)
	political=true
	selected=Vector2.INF
	planned_selection.clear()
	route.clear()
	queue_redraw()

func choose_view(detail:bool) -> void:
	political=false
	planned_selection.clear()
	regional=detail
	zoom=2.65 if detail else 1.0
	focus=chart.project(player/world_scale) if detail else Cartography.SHEET*0.5
	_limit_focus()
	queue_redraw()
func set_route(points:PackedVector2Array) -> void:
	route=points
	route_cells=0
	var prior:=player
	for point in points:
		route_cells+=prior.distance_to(point)
		prior=point
	if selected.is_finite(): selected_ok=not points.is_empty()
	queue_redraw()

func _draw() -> void:
	draw_rect(Rect2(Vector2.ZERO,size),SEA)
	var k:=fit_scale()*zoom
	var box:=Rect2(sheet_point(Vector2.ZERO),Cartography.SHEET*k)
	draw_texture_rect(Atlas,box,false)
	# Clear the four baked marginal legend panels in chart space. Replace them
	# with the original adjacent water texture, then draw live, fixed-size chrome.
	if not fixed_chrome():
		for region in [Rect2(1,1,522,74),Rect2(1424,2,248,62),Rect2(3,749,209,183),Rect2(1277,861,395,76)]:
			var r:Rect2=region
			draw_texture_rect_region(Atlas,Rect2(sheet_point(r.position),r.size*k),Rect2(227,884,45,37))
	if not big:
		_player_pin(world_to_screen(player),3.0)
		return
	if political:
		annotations.draw_political()
	else:
		if regional or zoom>1.3:_draw_sites()
		if annotations.info.is_valid():annotations.draw_normal(regional or zoom>1.3)
	if icon_sheet:
		for bridge in crossings:
			if bridge.sea or (regional and not bridge.central):
				var at:=world_to_screen(Passages.position(bridge.cell,world_scale))
				draw_texture_rect_region(icon_sheet,Rect2(at-Vector2(12,12),Vector2(24,24)),Rect2(200,40,40,40))
	if route.size()>1: _draw_route()
	if selected.is_finite() and planned_selection.is_empty():
		var target:=world_to_screen(selected)
		draw_arc(target,8,0,TAU,32,Color("#1c272c"),5,true)
		draw_arc(target,8,0,TAU,32,GOLD if selected_ok else Color("#ff9d87"),2,true)
	_player_pin(world_to_screen(player),6.5)
	buttons=chrome.paint(self)

func _player_pin(p:Vector2,r:float) -> void:
	draw_circle(p,r+3.0,Color("#182f35"))
	draw_circle(p,r+1.3,Color("#fff5d5"))
	draw_circle(p,r,Color("#3ddfd2"))
	if big:
		draw_line(p-Vector2(3,0),p+Vector2(3,0),Color("#194c52"),1.5,true)
		draw_line(p-Vector2(0,3),p+Vector2(0,3),Color("#194c52"),1.5,true)

func _draw_route() -> void:
	# Native navigation simplifies straight segments. The painted projection is
	# not linear across triangles, so re-sample in world space before drawing.
	var points:=PackedVector2Array()
	var last:Vector2=player
	points.append(world_to_screen(player))
	for node in route:
		var steps:=maxi(1,ceili(last.distance_to(node)/maxf(0.01,world_scale)))
		for i in range(1,steps+1):
			var p:=world_to_screen(last.lerp(node,float(i)/steps))
			if p.distance_to(points[-1])>=2.0: points.append(p)
		last=node
	if points.size()>1:
		draw_polyline(points,Color("#122f38e8"),5,true)
		draw_polyline(points,Color("#63fff0"),2.4,true)

func _draw_sites() -> void:
	for site in landmarks:
		var p:=world_to_screen(site.position)
		if not Rect2(Vector2.ZERO,size).grow(25).has_point(p):continue
		if icon_sheet:
			var slot: int = (6 if site.region==0 or site.region==1 else 7 if site.region==2 else 8) if site.kind==0 else (10 if site.kind==3 else 9)
			var src:=Rect2((slot%6)*40,(slot/6)*40,40,40)
			draw_texture_rect_region(icon_sheet,Rect2(p-Vector2(12,12),Vector2(24,24)),src)
		else:
			draw_circle(p,4.0,Color("#3f2f25"))
			draw_circle(p,2.4,GOLD)

func _select(at:Vector2) -> void:
	var sheet:=screen_point(at)
	if not Rect2(Vector2.ZERO,Cartography.SHEET).has_point(sheet):return
	if political:return
	planned_selection=annotations.planned_at(at).duplicate(true)
	if not planned_selection.is_empty():
		selected=planned_selection.position
		selected_name=planned_selection.spec.name
		selected_ok=false
		route.clear()
		queue_redraw()
		return
	var m:=chart.unproject(sheet)
	if not m.is_finite():return
	# On the hand-painted sheet the engraved town plaques sit beneath their towns.
	var best:=24.0*fit_scale()+4.0
	selected=m*world_scale
	selected_name="Точка на карте"
	for site in landmarks:
		var point:=world_to_screen(site.position)
		var dist:=at.distance_to(point)
		if int(site.kind)==0 and not regional:
			var engraved:=Rect2(point+Vector2(-58,-12)*fit_scale()*zoom,Vector2(116,64)*fit_scale()*zoom)
			if engraved.has_point(at):dist=0.0
		if dist<best:
			best=dist;selected=site.position;selected_name=site.name
	for deck in crossings:
		var physical:=Passages.position(deck.cell,world_scale)
		var dist:=at.distance_to(world_to_screen(physical))
		# The engraved caption is 50 sheet pixels above the physical bridge.
		if deck.central and Rect2(745,413,136,42).has_point(sheet):dist=0.0
		if dist<best:
			best=dist;selected=physical;selected_name=deck.name
	var cell:=Vector2i((selected/world_scale).floor())
	var index:=cell.y*288+cell.x
	selected_ok=index>=0 and index<terrain.size() and int(terrain[index]) not in BLOCKED
	if selected_name=="Точка на карте" and index>=0 and index<biomes.size():
		selected_name=REGIONS[clampi(biomes[index],0,REGIONS.size()-1)]
	route.clear()
	destination_selected.emit(selected)
	queue_redraw()

func _action(which:String) -> void:
	match which:
		"world":choose_view(false)
		"region":choose_view(true)
		"politics":choose_politics()
		"minus":_zoom_at(1.0/1.35,size/2)
		"plus":_zoom_at(1.35,size/2)
		"route":
			if selected_ok and selected.is_finite():
				# The first subscriber may close the panel and clear its selection.
				var destination:=selected
				travel_requested.emit(destination)
		"clear":
			selected=Vector2.INF;planned_selection.clear();route.clear();queue_redraw()
		"close":close_requested.emit()

func _unhandled_key_input(event:InputEvent) -> void:
	if not big or not is_visible_in_tree() or not (event is InputEventKey) or not event.pressed:return
	match event.keycode:
		KEY_ESCAPE:close_requested.emit()
		KEY_EQUAL,KEY_PLUS,KEY_KP_ADD:_zoom_at(1.35,size/2)
		KEY_MINUS,KEY_KP_SUBTRACT:_zoom_at(1.0/1.35,size/2)
		KEY_HOME:choose_view(false)
		KEY_R:choose_view(true)
		KEY_P:choose_politics()
		KEY_ENTER,KEY_KP_ENTER:_action("route")
		KEY_LEFT,KEY_RIGHT,KEY_UP,KEY_DOWN:
			var dir:=Vector2(float(event.keycode==KEY_RIGHT)-float(event.keycode==KEY_LEFT),float(event.keycode==KEY_DOWN)-float(event.keycode==KEY_UP))
			focus+=dir*70.0/(fit_scale()*zoom);_limit_focus();queue_redraw()
		_:return
	get_viewport().set_input_as_handled()

func _gui_input(event:InputEvent) -> void:
	if not big:return
	if event is InputEventMouseButton:
		if event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			_zoom_at(1.17 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1.0/1.17,event.position)
			accept_event();return
		if event.button_index in [MOUSE_BUTTON_LEFT,MOUSE_BUTTON_MIDDLE,MOUSE_BUTTON_RIGHT]:
			if event.pressed:
				if event.button_index==MOUSE_BUTTON_LEFT:
					for key in buttons:
						if buttons[key].has_point(event.position):
							_action(key);accept_event();return
				dragging=true;moved=false;down_at=event.position
			elif dragging:
				dragging=false
				if not moved and event.button_index==MOUSE_BUTTON_LEFT:_select(event.position)
			accept_event()
	elif event is InputEventMouseMotion and dragging:
		if event.position.distance_to(down_at)>3.0: moved=true
		if moved:
			focus-=event.relative/(fit_scale()*zoom)
			_limit_focus();queue_redraw()
		accept_event()
