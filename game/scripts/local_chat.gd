extends Control
## Offline local chat. Commands inspect the live state, never fabricate a raid or economy.
const ResidentNames=preload("res://scripts/resident_names.gd")
const INTENTS:=["ожидаю","в пути","собираю ресурсы","продаю товары","отдыхаю","гуляю"]
var feed:=Label.new()
var editor:=LineEdit.new()
static func pace_title(pace:int)->String:
	if pace>=90:return "Заядлый гриндер"
	if pace>=70:return "Играет интенсивно"
	if pace>=40:return "Ровный темп"
	if pace>=20:return "Без спешки"
	return "Играет в своё удовольствие"

static func display_name(id:int)->String:
	return ResidentNames.label(id)

var records:Array[String]=[]
var expanded:=false
var actors:=PackedFloat32Array()
var sites:Array=[]
var region:=""
var trait_query:Callable
func _ready():
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	texture_filter=CanvasItem.TEXTURE_FILTER_LINEAR
	position=Vector2(10,640);size=Vector2(310,69)
	var title:=Label.new();title.text="МИР";title.position=Vector2(11,3)
	title.add_theme_color_override("font_color",Color("#eacd81"));title.add_theme_font_size_override("font_size",11)
	title.mouse_filter=Control.MOUSE_FILTER_IGNORE;add_child(title)
	var hint:=Button.new();hint.text="Enter · написать";hint.flat=true;hint.position=Vector2(195,1);hint.size=Vector2(109,16)
	hint.add_theme_font_size_override("font_size",11);hint.pressed.connect(open);add_child(hint)
	feed.position=Vector2(10,19);feed.size=Vector2(290,43);feed.clip_text=true
	feed.autowrap_mode=TextServer.AUTOWRAP_OFF;feed.mouse_filter=Control.MOUSE_FILTER_IGNORE
	feed.add_theme_color_override("font_color",Color("#f2e7c7"));feed.add_theme_font_size_override("font_size",13);add_child(feed)
	editor.position=Vector2(8,173);editor.size=Vector2(390,27);editor.max_length=120
	editor.placeholder_text="Сказать в мир…   /кто   /где   /цель   /навыки";editor.add_theme_font_size_override("font_size",13)
	add_child(editor);editor.hide();editor.text_submitted.connect(submit)
	editor.gui_input.connect(func(e):
		if e is InputEventKey and e.pressed and e.keycode==KEY_ESCAPE:
			close();get_viewport().set_input_as_handled())
	line("Система: добро пожаловать в Липовец.")
func _draw():
	draw_rect(Rect2(Vector2.ZERO,size),Color("#142328ed"))
	draw_rect(Rect2(Vector2.ZERO,size),Color("#897d5c"),false,1)
func line(text:String):
	records.append(text)
	if records.size()>48:records.pop_front()
	_refresh()
func _refresh():
	var count:=8 if expanded else 2
	feed.text="\n".join(records.slice(maxi(0,records.size()-count)))
func open():
	if expanded:return
	expanded=true;position=Vector2(10,503);size=Vector2(406,206)
	feed.size=Vector2(385,151);editor.show();editor.grab_focus();_refresh();queue_redraw()
func close():
	if not expanded:return
	expanded=false;editor.clear();editor.release_focus();editor.hide()
	position=Vector2(10,640);size=Vector2(310,69);feed.size=Vector2(290,43);_refresh();queue_redraw()
func _nearest() -> Array:
	var result:Array=[]
	if actors.size()<18:return result
	var p:=Vector2(actors[2],actors[3])
	for i in range(18,actors.size(),18):
		result.append([p.distance_to(Vector2(actors[i+2],actors[i+3])),i])
	result.sort_custom(func(a,b):return a[0]<b[0])
	return result
func _answer(who:int) -> String:
	var name:=display_name(int(actors[who]))
	var intent:String=INTENTS[int(actors[who+15])]
	var which:=int(actors[who+17])
	return "%s: %s%s."%[name,intent," → "+str(sites[which].name) if which>=0 and which<sites.size() else ""]
func submit(raw:String):
	var text:=raw.strip_edges()
	if text.is_empty():close();return
	line("Герой: "+text)
	var nearby:=_nearest()
	if text.to_lower()=="/кто":
		var names:Array[String]=[]
		for entry in nearby.slice(0,3):
			var i:int=entry[1]
			names.append("%s (%d кл.)"%[display_name(int(actors[i])),roundi(entry[0])])
		line("Рядом: "+", ".join(names))
	elif text.to_lower().get_slice(" ",0) in ["/характер","/навыки"] and trait_query.is_valid():
		var command:=text.to_lower().get_slice(" ",0)
		var requested:=text.substr(command.length()).strip_edges().to_lower()
		var found:=false
		for i in range(18,actors.size(),18):
			var id:=int(actors[i]);var nick:=display_name(id)
			if (requested.is_empty() and not nearby.is_empty() and i==int(nearby[0][1])) or requested==nick.to_lower():
				var p:Dictionary=trait_query.call(id)
				if not p.is_empty() and command=="/навыки":
					line("%s · Навыки из 100"%nick)
					line("Реакция %d · Позиционирование %d"%[p.reaction,p.positioning])
					line("Ротация %d · Управление ресурсами %d"%[p.rotation,p.resources])
					line("Тактика %d · Командность %d · Упорство %d"%[p.tactics,p.teamwork,p.persistence])
					line("Темп прокачки %d/100 · %s"%[p.leveling_pace,pace_title(p.leveling_pace)])
					line("По плану на отдых — %d%% времени"%p.break_percent)
					editor.clear()
					open()
					return
				if not p.is_empty():
					line("%s: смелость %d, осторожность %d, общительность %d, тяга к выгоде %d."%[nick,p.bravery,p.caution,p.sociability,p.greed]);found=true
				break
		if not found:line("Житель не найден. %s Имя"%command)
	elif text.to_lower()=="/где":
		line("Место: "+region.capitalize())
	elif text.to_lower()=="/цель" and not nearby.is_empty():
		line(_answer(nearby[0][1]))
	elif text.begins_with("/"):
		line("/кто /где /цель /характер /навыки Имя")
	else:
		# A directly addressed nearby resident can share its current activity.
		for entry in nearby:
			var i:int=entry[1]
			if entry[0]<=20.0 and text.to_lower().begins_with(display_name(int(actors[i])).to_lower()):
				line(_answer(i));break
	editor.clear();close()
