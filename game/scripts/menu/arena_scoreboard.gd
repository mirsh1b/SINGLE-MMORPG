extends Control
## Thin scoreboard: exact native amounts, time and result only. No UI counters.
const S:=preload("res://scripts/front/front_style.gd")
const Names:=preload("res://scripts/resident_names.gd")
var world
var state:Dictionary={}
var card:Panel
var header:Label
var time_label:Label
var hint:Panel
var footer:Label
var close_btn:Button
var rows:Array=[]
var holding:=false
var last_space:=0

func setup(scene)->void:
	world=scene
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	hint=S.pane(self,Rect2(503,105,274,31),Color("#14282ce8"))
	S.label(hint,Rect2(7,2,260,27),"Tab · табло  |  ЛКМ · цель",14,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	card=S.pane(self,Rect2(285,225,710,256),Color("#14282cfa"),S.GOLD)
	header=S.label(card,Rect2(20,12,522,36),"",24,S.GOLD)
	time_label=S.label(card,Rect2(545,12,145,36),"",18,S.WHITE,HORIZONTAL_ALIGNMENT_RIGHT)
	S.line(card,Vector2(20,55),670)
	var widths:=[210,100,100,70,100,90]
	var titles:=["Боец","Урон","Лечение","Смерти","Ассисты","Elo"]
	var x:=20
	for col in titles.size():
		S.label(card,Rect2(x,61,widths[col]-4,28),titles[col],14,S.SOFT,HORIZONTAL_ALIGNMENT_LEFT if col==0 else HORIZONTAL_ALIGNMENT_CENTER)
		x+=widths[col]
	for i in 2:
		var band:=S.pane(card,Rect2(20,96+i*50,670,44),Color("#1c393b" if i==0 else "#273a3b"))
		var fields:Array[Label]=[]
		x=0
		for col in widths.size():
			var label:=S.label(band,Rect2(x+4,3,widths[col]-8,38),"",17,S.WHITE,HORIZONTAL_ALIGNMENT_LEFT if col==0 else HORIZONTAL_ALIGNMENT_CENTER)
			label.clip_text=true;fields.append(label);x+=widths[col]
		rows.append(fields)
	footer=S.label(card,Rect2(20,204,530,36),"",13,S.SOFT)
	close_btn=S.button(card,Rect2(563,205,127,33),"Закрыть",false)
	close_btn.focus_mode=Control.FOCUS_NONE
	close_btn.pressed.connect(card.hide)
	hint.hide();card.hide()

func _blocked()->bool:
	return world==null or not world.active or world.hud.chat.expanded or world.hud.wants_map() or world.inventory.visible or world.services.visible or world.market.panel.visible or world.arena.panel.visible or world.bank_items.visible or world.social.is_open()

func present(data:Dictionary)->void:
	state=data.get("scorecard",{})
	var space:=int(data.get("space",0))
	var available:bool=not state.is_empty() and world.active
	var finished:=bool(state.get("finished",false))
	var block:=_blocked()
	hint.visible=available and space!=0 and not finished and not block
	if not available:
		card.hide();holding=false
	elif last_space!=0 and space==0 and finished:
		card.show();holding=false
	elif block and not finished:
		card.hide();holding=false
	if available:_render()
	last_space=space

func show_recent()->void:
	if not state.is_empty() and bool(state.get("finished",false)):
		_render();card.show()

func _render()->void:
	var finished:=bool(state.get("finished",false))
	var outcome:=int(state.get("outcome",0))
	var reason:=int(state.get("finishReason",0))
	var victory:=bool(state.get("won",false))
	header.text="ДУЭЛЬ · ТАБЛО"
	header.add_theme_color_override("font_color",S.GOLD)
	if finished:
		if outcome==4:header.text="МАТЧ ПРЕРВАН"
		elif outcome==3:header.text="НИЧЬЯ"
		else:
			header.text="ПОБЕДА" if victory else "ПОРАЖЕНИЕ"
			header.add_theme_color_override("font_color",Color("#9bdfa8") if victory else Color("#f0a49a"))
	var seconds:int=int(state.get("elapsedTicks",0))/10
	time_label.text="%02d:%02d"%[seconds/60,seconds%60]
	var values:Array=state.get("rows",[])
	for i in rows.size():
		var row:Dictionary=values[i] if i<values.size() else {}
		var own:=bool(row.get("self",false))
		var label:String=world.sim.player_name()+" · вы" if own else Names.label(int(row.get("actorId",0)))
		rows[i][0].text=label
		for j in 4:
			var key:String=["damage","healing","deaths","assists"][j]
			rows[i][j+1].text=str(row[key]) if row.has(key) else "—"
		var delta:=int(row.get("eloDelta",0))
		rows[i][5].text=("+%d"%delta if delta>0 else str(delta)) if finished and row.has("eloDelta") else "—"
	footer.text="Tab · отпустите, чтобы закрыть. Симуляция продолжается." if not finished else {3:"Время истекло · Elo не изменился.",4:"Перенос отменён · Elo не изменился.",5:"Матч прерван при загрузке · Elo не изменился.",6:"Матч отменён · Elo не изменился."}.get(reason,"Итог по фактическим боевым событиям.")
	close_btn.visible=finished

func _input(event:InputEvent)->void:
	if not event is InputEventKey or event.echo or world==null:return
	var finished:=bool(state.get("finished",false))
	if event.keycode==KEY_ESCAPE and event.pressed and card.visible and finished:
		card.hide();get_viewport().set_input_as_handled();return
	if event.keycode!=KEY_TAB:return
	if not event.pressed and holding:
		holding=false
		if not finished:card.hide()
		get_viewport().set_input_as_handled();return
	# Only the live arena takes over Tab. Overworld target selection is untouched.
	if not event.pressed or last_space==0 or state.is_empty() or finished or _blocked():return
	holding=true;card.show();get_viewport().set_input_as_handled()

func _process(_delta:float)->void:
	if world!=null and not world.active:
		hint.hide();card.hide();holding=false;last_space=0
