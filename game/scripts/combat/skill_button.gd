extends Button
## Rendering only. Cooldown, costs and validity come from authority snapshot.
signal skill_pressed(id:int)
const S:=preload("res://scripts/front/front_style.gd")
const ICONS:=preload("res://art/combat/abilities.png")
var skill_id:=0
var icon_view:TextureRect
var rank:Label
var key_lbl:Label
var state_lbl:Label
var atlas:AtlasTexture
var key_number:=0

func configure(key:int)->void:
	key_number=key
	focus_mode=Control.FOCUS_NONE
	mouse_default_cursor_shape=Control.CURSOR_POINTING_HAND
	S.paint_button(self,false,false)
	atlas=AtlasTexture.new()
	atlas.atlas=ICONS
	atlas.region=Rect2(0,0,32,32)
	icon_view=S.image(self,Rect2(6,5,36,36),atlas)
	key_lbl=S.label(self,Rect2(1,1,16,15),str(key),12,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
	key_lbl.add_theme_constant_override("outline_size",3)
	key_lbl.add_theme_color_override("font_outline_color",Color("#122529"))
	state_lbl=S.label(self,Rect2(0,42,48,18),"—",10,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	pressed.connect(func():if skill_id!=0 and not disabled:skill_pressed.emit(skill_id))
	disabled=true

func present(entry:Dictionary,level:int)->void:
	if entry.is_empty():
		skill_id=0
		disabled=true
		icon_view.hide()
		state_lbl.text="—"
		tooltip_text=""
		return
	var id:=int(entry.get("id",0))
	if id!=skill_id:
		skill_id=id
		var row:=id/100-1
		var col:=id%100-1
		if row>=0 and row<3 and col>=0 and col<4:
			atlas.region=Rect2(col*32,row*32,32,32)
			icon_view.show()
		else:icon_view.hide()
	var unlock:=maxi(1,int(entry.get("unlock_level",1)))
	var left:=maxi(0,int(entry.get("remaining_ticks",0)))
	var locked:=level<unlock
	var ready:=bool(entry.get("enabled",false)) and not locked and left==0
	disabled=not ready
	icon_view.modulate=Color.WHITE if ready else Color(1,1,1,.48 if locked else .66)
	state_lbl.text="ур.%d"%unlock if locked else ("%.1fс"%(left/10.0) if left>0 else ("Готово" if ready else "Недост."))
	state_lbl.add_theme_color_override("font_color",S.GOLD if locked else (Color("#b7e5b3") if ready else S.SOFT))
	tooltip_text="%d · %s\n%s\nЭнергия: %d · Требуется ур. %d\n%s"%[
		key_number,str(entry.get("name","")),str(entry.get("detail","")),int(entry.get("cost",0)),unlock,state_lbl.text]
