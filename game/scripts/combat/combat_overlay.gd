extends Control
## Thin, non-authoritative combat HUD. No keyboard interception; U owns F,
## 1–4, Tab, target selection and pressure rules. Real short buttons only.
signal auto_requested
signal skill_requested(skill_id:int)
const S:=preload("res://scripts/front/front_style.gd")
const SkillCell:=preload("res://scripts/combat/skill_button.gd")
var built:=false
var controls_blocked:=false
var target_panel:Panel
var target_name:Label
var target_level:Label
var target_hp:Label
var target_track:ColorRect
var target_fill:ColorRect
var target_note:Label
var ability_strip:Panel
var auto_switch:Button
var auto_state:=false
var skill_cells:Array[Button]=[]
var cast_plate:Panel
var cast_text:Label
var message_plate:Panel
var message_text:Label
var latest:Dictionary={}

func _ready()->void:
	if not built:_build()

func _build()->void:
	built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	target_panel=S.pane(self,Rect2(266,10,208,84),Color("#14282cf3"),Color("#826e58"))
	S.label(target_panel,Rect2(9,3,118,17),"ЦЕЛЬ",12,S.GOLD)
	target_level=S.label(target_panel,Rect2(129,2,70,21),"",13,S.WHITE,HORIZONTAL_ALIGNMENT_RIGHT)
	target_name=S.label(target_panel,Rect2(9,22,191,24),"",16,S.WHITE)
	target_name.clip_text=true
	target_track=ColorRect.new();target_track.color=Color("#354246")
	target_track.position=Vector2(9,48);target_track.size=Vector2(190,14)
	target_track.mouse_filter=Control.MOUSE_FILTER_IGNORE
	target_panel.add_child(target_track)
	target_fill=ColorRect.new();target_fill.color=Color("#d45e54")
	target_fill.size=target_track.size;target_fill.mouse_filter=Control.MOUSE_FILTER_IGNORE
	target_track.add_child(target_fill)
	target_hp=S.label(target_panel,Rect2(9,46,190,17),"",11,Color.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
	target_hp.add_theme_constant_override("outline_size",3)
	target_hp.add_theme_color_override("font_outline_color",Color("#283337"))
	target_note=S.label(target_panel,Rect2(9,63,190,18),"Tab · сменить цель",11,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	target_panel.hide()
	message_plate=S.pane(self,Rect2(266,101,208,43),Color("#472e2be8"),Color("#b97a5c"))
	message_text=S.label(message_plate,Rect2(8,3,192,37),"",12,Color("#ffd5af"),HORIZONTAL_ALIGNMENT_CENTER)
	message_text.clip_text=true
	message_text.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	message_plate.hide()
	# Adjacent to the existing Q/E/M strip at x556, not on top of it.
	ability_strip=S.pane(self,Rect2(332,594,218,115),Color("#15282df1"))
	auto_switch=S.button(ability_strip,Rect2(7,6,204,30),"F  Автоатака: выкл",false)
	auto_switch.focus_mode=Control.FOCUS_NONE
	auto_switch.add_theme_font_size_override("font_size",13)
	auto_switch.tooltip_text="Автоатака: включить / отключить. Выбор цели — Tab."
	auto_switch.pressed.connect(func():auto_requested.emit())
	for k in 4:
		var b:=SkillCell.new()
		b.position=Vector2(6+k*52,43);b.size=Vector2(48,64)
		ability_strip.add_child(b);b.configure(k+1)
		b.skill_pressed.connect(func(id:int):skill_requested.emit(id))
		skill_cells.append(b)
	cast_plate=S.pane(self,Rect2(332,550,218,37),Color("#20393de8"),Color("#b88d54"))
	cast_text=S.label(cast_plate,Rect2(6,2,206,33),"",13,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	cast_text.clip_text=true
	cast_plate.hide()

func set_controls_blocked(blocked:bool)->void:
	controls_blocked=blocked
	if built:
		ability_strip.visible=not blocked
		var cast:Dictionary=latest.get("cast",{})
		cast_plate.visible=not blocked and not cast.is_empty() and int(cast.get("left_ticks",0))>0

func present(snapshot:Dictionary)->void:
	if not built:_build()
	latest=snapshot.duplicate(true)
	var player:Dictionary=snapshot.get("player",{})
	var level:=int(player.get("level",1))
	var job:=int(player.get("job",0))
	var target:Dictionary=snapshot.get("target",{})
	target_panel.visible=not target.is_empty()
	if not target.is_empty():
		var tl:=maxi(1,int(target.get("level",1)))
		target_name.text=str(target.get("name","Цель"))
		target_level.text="Ур. %d"%tl
		target_level.add_theme_color_override("font_color",Color("#f49d81") if tl>level+3 else (Color("#b6dca3") if tl+3<level else S.GOLD))
		var hp:=maxi(0,int(target.get("hp",0)))
		var max_hp:=maxi(1,int(target.get("max_hp",1)))
		target_fill.size.x=190.0*clampf(float(hp)/float(max_hp),0.0,1.0)
		target_hp.text="%d / %d"%[hp,max_hp]
		target_note.text="Цель повержена" if hp==0 else "Tab · сменить цель"
		var old:=bool(snapshot.get("auto",false))
		target_panel.tooltip_text="Выбрана цель: "+str(target.get("name",""))+(" · автоатака" if old else "")
	var active:=bool(snapshot.get("auto",false))
	if active!=auto_state:
		auto_state=active
		S.paint_button(auto_switch,false,active)
	auto_switch.text="F  Автоатака: ВКЛ" if active else "F  Автоатака: выкл"
	var abilities:Array=snapshot.get("skills",[])
	# Stable IDs define the four hotkeys. Missing entries remain empty and
	# never emit a fabricated skill catalog call.
	var by_id:Dictionary={}
	for entry in abilities:
		if entry is Dictionary:by_id[int(entry.get("id",0))]=entry
	for k in 4:
		var id:=(job+1)*100+k+1
		skill_cells[k].present(by_id.get(id,{}),level)
	var cast:Dictionary=snapshot.get("cast",{})
	cast_plate.visible=not controls_blocked and not cast.is_empty() and int(cast.get("left_ticks",0))>0
	if cast_plate.visible:
		cast_text.text="%s   %.1fс"%[str(cast.get("name","")),float(cast.get("left_ticks",0))/10.0]
	var msg:=str(snapshot.get("message",""))
	message_plate.visible=not msg.is_empty()
	message_text.text=msg
	ability_strip.visible=not controls_blocked
