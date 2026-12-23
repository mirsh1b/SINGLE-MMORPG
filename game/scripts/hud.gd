extends CanvasLayer
signal class_chosen(job:int)
signal path_chosen(tile:Vector2)
signal action_chosen(index:int)
signal lod_chosen
const LocalChat=preload("res://scripts/local_chat.gd")
const Tactical=preload("res://scripts/tactical_map.gd")
const Vital=preload("res://scripts/vital_meter.gd")
const ActionSlot=preload("res://scripts/action_slot.gd")
const MapPanel = preload("res://scripts/map_panel.gd")
const HERO_ART := preload("res://art/guild_heroes.png")
const TITLE := Color("#f0dfb8")
const MUTE := Color("#b2c7bd")
const GOLD := Color("#e5be79")
const JOBS := ["ВОИН","ЛУЧНИК","МАГ"]
const INTENTS := ["Ожидание","В пути","Сбор","Торговля","Отдых","Исследование"]
var banner:=preload("res://scripts/room_banner.gd").new()
var ui := Control.new()
var selection: Control
var map_layer: Control
var map_small: Control
var map_large: Control
var stats: Label
var hp_readout:Label
var ep_readout:Label
var resources: Label
var region_name: Label
var notice: Label
var hp:Control
var energy:Control
var xp:Control
var status: Label
var portrait: TextureRect
var ready_to_play := false
var chat:=LocalChat.new()
var old_actions:={}
var skill_button:Control
func line(text:String) -> void:chat.line(text)
func skill_time(n:int):
	if skill_button and skill_button.cooldown!=n:
		skill_button.cooldown=n
		skill_button.queue_redraw()

func _panel(rect:Rect2,bg:Color=Color("#172725e9")) -> Panel:
	var p := Panel.new()
	p.position = rect.position
	p.size = rect.size
	p.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var s := StyleBoxFlat.new()
	s.bg_color = bg
	s.border_color = Color("#857656")
	s.set_border_width_all(1)
	s.set_corner_radius_all(8)
	p.add_theme_stylebox_override("panel",s)
	return p

func _label(parent:Control,at:Vector2,txt:String,font_size:int=14,color:Color=TITLE) -> Label:
	var l := Label.new()
	l.position = at
	l.text = txt
	l.add_theme_font_size_override("font_size",font_size)
	l.add_theme_color_override("font_color",color)
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(l)
	return l

func _bar(parent:Control,at:Vector2,sz:Vector2,color:Color) -> Control:
	var b:=Vital.new();b.position=at;b.size=sz;b.ink=color
	b.mouse_filter=Control.MOUSE_FILTER_IGNORE
	parent.add_child(b);return b

func _portrait(job:int,sz:Vector2) -> TextureRect:
	var t := TextureRect.new()
	var a := AtlasTexture.new()
	a.atlas=HERO_ART
	a.region=Rect2(0,job*48,40,48)
	t.texture=a
	t.texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	t.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	t.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	t.size=sz
	t.mouse_filter=Control.MOUSE_FILTER_IGNORE
	return t

func _button(parent:Control,rect:Rect2,txt:String,cb:Callable) -> Button:
	var b:=Button.new()
	b.text=txt
	b.position=rect.position
	b.size=rect.size
	b.add_theme_color_override("font_color",TITLE)
	b.add_theme_font_size_override("font_size",14)
	for k in ["normal","hover","pressed"]:
		var s:=StyleBoxFlat.new()
		s.bg_color=Color("#2b605d") if k=="hover" else Color("#244743")
		s.border_color=GOLD
		s.set_border_width_all(1)
		s.set_corner_radius_all(5)
		b.add_theme_stylebox_override(k,s)
	b.pressed.connect(cb)
	parent.add_child(b)
	return b

func setup(tiles:PackedByteArray, landmarks:Array, biomes:PackedByteArray,fine:PackedByteArray) -> void:
	add_child(ui)
	ui.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ui.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var left:=_panel(Rect2(10,10,242,84),Color("#15252bf0"))
	ui.add_child(left)
	portrait=_portrait(0,Vector2(49,62));portrait.position=Vector2(5,8);left.add_child(portrait)
	stats=_label(left,Vector2(58,5),"ГЕРОЙ · УР. 1",15)
	hp=_bar(left,Vector2(60,32),Vector2(165,12),Color("#d25145"))
	hp_readout=_label(left,Vector2(62,30),"",10,Color.WHITE)
	energy=_bar(left,Vector2(60,47),Vector2(165,10),Color("#418da9"))
	ep_readout=_label(left,Vector2(62,44),"",10,Color.WHITE)
	xp=_bar(left,Vector2(60,60),Vector2(165,2),Color("#d3ad60"))
	resources=_label(left,Vector2(59,63),"",11,MUTE)
	status=_label(left,Vector2(8,63),"",10,GOLD)
	var high:=_panel(Rect2(482,10,316,32),Color("#16262bdc"))
	ui.add_child(high)
	ui.add_child(banner);banner.position=Vector2(483,51)
	region_name=_label(high,Vector2(5,4),"",16,GOLD)
	region_name.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER;region_name.size.x=306
	var right:=_panel(Rect2(1100,10,170,135),Color("#15252bf0"))
	ui.add_child(right)
	map_small=Tactical.new();map_small.position=Vector2(4,4);map_small.size=Vector2(162,100)
	right.add_child(map_small);map_small.setup(fine)
	var nav:=_button(right,Rect2(4,108,78,22),"M  Карта",_toggle_map)
	var lod:=_button(right,Rect2(84,108,82,22),"Z  Обзор",func():lod_chosen.emit())
	lod.tooltip_text="Ближний вид / тактические иконки"
	nav.tooltip_text="M · мир, Z · тактический вид, колесо · масштаб"
	ui.add_child(chat);chat.sites=landmarks
	var bottom:=_panel(Rect2(556,644,168,65),Color("#17262ae6"));ui.add_child(bottom)
	for k in 3:
		var b:=ActionSlot.new();b.position=Vector2(9+k*52,7);b.size=Vector2(45,52)
		b.setup(k,["Q","E","M"][k],["Приём класса: ускоряет бег за энергию","Взаимодействовать рядом с местом","Открыть карту"][k])
		b.activated.connect(func():
			if k==2:_toggle_map()
			else:action_chosen.emit(k))
		bottom.add_child(b)
		if k==0:skill_button=b
	notice=_label(ui,Vector2(794,680),"",12,Color("#f5eac8"))
	notice.add_theme_constant_override("outline_size",3)
	notice.add_theme_color_override("font_outline_color",Color("#172b29"))
	# Map panel is separate from movement, with an explicit close button and real path requests.
	map_layer=Control.new()
	map_layer.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	map_layer.mouse_filter=Control.MOUSE_FILTER_STOP
	ui.add_child(map_layer)
	map_large=MapPanel.new()
	map_layer.add_child(map_large)
	map_large.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	map_large.setup(tiles,landmarks,true,biomes)
	map_large.world_scale=8
	map_large.close_requested.connect(_toggle_map)
	map_large.travel_requested.connect(func(p): path_chosen.emit(p))
	map_layer.hide()
	_build_selection()

func _build_selection() -> void:
	selection=Control.new()
	selection.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	selection.mouse_filter=Control.MOUSE_FILTER_STOP
	ui.add_child(selection)
	var veil:=ColorRect.new()
	veil.color=Color(0.035,0.075,0.09,0.78)
	veil.size=Vector2(1280,720)
	selection.add_child(veil)
	var pane:=_panel(Rect2(232,122,816,476),Color("#192f32f5"))
	selection.add_child(pane)
	_label(pane,Vector2(30,22),"SINGLE MMORPG",28,GOLD)
	_label(pane,Vector2(30,62),"Выберите одного героя. Остальные жители сами решают, как жить.",16,MUTE)
	var role_texts:=["120 HP · 60 энергии\nСтойкость • ближний бой",
		"90 HP · 85 энергии\nСкорость • дистанция",
		"70 HP · 120 энергии\nРесурс • заклинания"]
	for j in 3:
		var card:=_panel(Rect2(28+j*256,113,244,300),Color("#243e3f"))
		pane.add_child(card)
		var art:=_portrait(j,Vector2(144,144))
		art.position=Vector2(50,8)
		card.add_child(art)
		_label(card,Vector2(16,155),JOBS[j],22,GOLD)
		_label(card,Vector2(16,190),role_texts[j],15,TITLE)
		_button(card,Rect2(16,252,212,32),"ИГРАТЬ",func(): _choose(j))

func _choose(j:int) -> void:
	if ready_to_play:
		return
	ready_to_play=true
	selection.hide()
	var a:=portrait.texture as AtlasTexture
	a.region=Rect2(0,j*48,40,48)
	class_chosen.emit(j)

func _toggle_map() -> void:
	if ready_to_play:
		map_layer.visible=not map_layer.visible

func wants_map() -> bool:
	return map_layer.visible

func update_state(data:PackedFloat32Array,b:int,ticks:int,near:String) -> void:
	if data.is_empty():
		return
	var j:=int(data[1])
	stats.text="%s  ·  УР. %d"%[JOBS[j],int(data[6])]
	hp.max_value=data[8];hp.value=data[7]
	hp_readout.text="HP   %d/%d"%[int(data[7]),int(data[8])]
	ep_readout.text="ЭН   %d/%d"%[int(data[9]),int(data[10])]
	energy.max_value=data[10];energy.value=data[9]
	xp.max_value=data[12];xp.value=data[11]
	resources.text="Золото %d    •    Ресурсы %d"%[int(data[13]),int(data[14])]
	status.text="Ур. %d"%int(data[6])
	for n in range(18,data.size(),18):
		var id:=int(data[n])
		var num:=int(data[n+16])
		if num>int(old_actions.get(id,0)):
			line("%s: %s"%[LocalChat.display_name(id),INTENTS[int(data[n+15])]])
		old_actions[id]=num
	region_name.text=["ЗЕЛЁНЫЙ ДОЛ","БЕЛЫЙ ХРЕБЕТ","РУБЕЖ","ПЕСКИ","ПЕПЕЛЬНЫЕ ЗЕМЛИ","МОРЕ"][b]
	if not near.is_empty():region_name.text+="   /   "+near.to_upper()
	var p:=Vector2(data[2],data[3])
	map_small.update_actors(data)
	chat.actors=data;chat.region=region_name.text
	map_large.online_count=data.size()/18
	map_large.current_region=b
	map_large.player=p
	if map_layer.visible: map_large.queue_redraw()
	notice.text="E   %s  — взаимодействовать"%near if not near.is_empty() else ""
