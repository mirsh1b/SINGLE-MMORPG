extends Control
## Thin, local presentation of authoritative C++ service state.
## Amount is an intent, never an edited local gold balance.
signal vault_requested
signal command(action:int, amount:int)
signal dismissed

const GOLD:=Color("#e5be79")
const TITLE:=Color("#f0dfb8")
const MUTE:=Color("#a8c0b9")
const INK:=Color("#172b30")
const JADE:=Color("#6ac5a5")
const RED:=Color("#e2a38e")
const KIND_TITLE:=["Трактир · Еда","Банк Липовца","Трактир · Отдых"]
const KIND_ICON:=["✦","◆","◇"]

var state:Dictionary={}
var shell:Panel
var heading:Label
var status_label:Label
var staff_label:Label
var primary:Button
var secondary:Button
var vault_button:Button
var eat_button:Button
var qty:SpinBox
var qty_label:Label
var money_label:Label
var bank_label:Label
var food_label:Label
var detail_label:Label
var result_label:Label
var result_box:Panel
var amount_row:Panel
var close_button:Button
var _built:=false
var _station:=-1
var _primary_action:=-1
var _secondary_action:=-1

func _ready()->void:
	_build()
	if state.is_empty():hide()

func _box(bg:Color,border:Color,radius:int=5)->StyleBoxFlat:
	var st:=StyleBoxFlat.new()
	st.bg_color=bg;st.border_color=border
	st.set_border_width_all(1);st.set_corner_radius_all(radius)
	st.content_margin_left=8;st.content_margin_right=8
	st.content_margin_top=3;st.content_margin_bottom=3
	return st

func _pane(parent:Control,rect:Rect2,bg:Color,border:Color,radius:int=5)->Panel:
	var p:=Panel.new()
	p.position=rect.position;p.size=rect.size
	p.mouse_filter=Control.MOUSE_FILTER_IGNORE
	p.add_theme_stylebox_override("panel",_box(bg,border,radius))
	parent.add_child(p)
	return p

func _label(parent:Control,rect:Rect2,txt:String,px:int=14,tint:Color=TITLE,wrap:=false)->Label:
	var l:=Label.new()
	l.position=rect.position;l.size=rect.size;l.text=txt
	l.mouse_filter=Control.MOUSE_FILTER_IGNORE
	l.add_theme_font_size_override("font_size",px)
	l.add_theme_color_override("font_color",tint)
	l.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
	if wrap:l.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	else:l.text_overrun_behavior=TextServer.OVERRUN_TRIM_ELLIPSIS
	parent.add_child(l)
	return l

func _button(parent:Control,rect:Rect2,text:String,callback:Callable,accent:=false)->Button:
	var b:=Button.new()
	b.position=rect.position;b.size=rect.size;b.text=text
	b.add_theme_font_size_override("font_size",15)
	b.add_theme_color_override("font_color",TITLE)
	b.add_theme_color_override("font_hover_color",Color("#fff6e2"))
	b.add_theme_color_override("font_disabled_color",Color("#80938d"))
	b.add_theme_stylebox_override("normal",_box(Color("#326451") if accent else Color("#253e42"),GOLD if accent else Color("#6a8278")))
	b.add_theme_stylebox_override("hover",_box(Color("#3a7661"),GOLD))
	b.add_theme_stylebox_override("pressed",_box(Color("#214838"),GOLD))
	b.add_theme_stylebox_override("disabled",_box(Color("#253134"),Color("#3a5350")))
	var focus:=_box(Color.TRANSPARENT,GOLD,4);focus.set_border_width_all(2)
	b.add_theme_stylebox_override("focus",focus)
	parent.add_child(b);b.pressed.connect(callback)
	return b

func _card(x:int,caption:String)->Label:
	var card:=_pane(shell,Rect2(x,82,160,63),Color("#183235"),Color("#46635d"),6)
	_label(card,Rect2(10,4,140,21),caption,12,MUTE)
	return _label(card,Rect2(10,25,140,29),"0",22,GOLD)

func _build()->void:
	if _built:return
	_built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_STOP
	var veil:=ColorRect.new();veil.color=Color(0.02,0.07,0.08,0.46)
	add_child(veil);veil.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	veil.mouse_filter=Control.MOUSE_FILTER_STOP
	shell=Panel.new();shell.size=Vector2(540,372)
	shell.mouse_filter=Control.MOUSE_FILTER_STOP
	var style:=_box(Color("#182e32f7"),Color("#9a8159"),9);style.set_border_width_all(2)
	style.shadow_color=Color(0.0,0.06,0.07,0.55);style.shadow_size=10
	shell.add_theme_stylebox_override("panel",style)
	add_child(shell)
	shell.set_anchors_and_offsets_preset(Control.PRESET_CENTER)
	shell.offset_left=-270;shell.offset_right=270;shell.offset_top=-186;shell.offset_bottom=186
	var ornament:=ColorRect.new();ornament.color=GOLD;ornament.position=Vector2(20,16);ornament.size=Vector2(4,28)
	ornament.mouse_filter=Control.MOUSE_FILTER_IGNORE;shell.add_child(ornament)
	heading=_label(shell,Rect2(34,12,456,31),"Услуги",23,GOLD)
	close_button=_button(shell,Rect2(490,15,34,29),"×",_dismiss)
	close_button.tooltip_text="Закрыть · Esc"
	staff_label=_label(shell,Rect2(22,51,320,22),"",14,MUTE)
	status_label=_label(shell,Rect2(340,51,177,22),"",13,JADE)
	status_label.horizontal_alignment=HORIZONTAL_ALIGNMENT_RIGHT
	money_label=_card(22,"При себе · золото")
	bank_label=_card(190,"В банке · золото")
	food_label=_card(358,"Еда · порций")
	detail_label=_label(shell,Rect2(24,151,492,41),"",14,TITLE,true)
	amount_row=_pane(shell,Rect2(22,198,496,45),Color("#20393b"),Color("#46635d"),5)
	qty_label=_label(amount_row,Rect2(12,5,280,35),"Количество",15,MUTE)
	qty=SpinBox.new();qty.position=Vector2(322,5);qty.size=Vector2(162,35)
	qty.min_value=1;qty.max_value=999999;qty.step=1;qty.value=1
	qty.allow_greater=false;qty.allow_lesser=false
	qty.tooltip_text="Целое положительное число. Доступность проверит симуляция игры."
	qty.get_line_edit().add_theme_color_override("font_color",TITLE)
	qty.get_line_edit().add_theme_stylebox_override("normal",_box(Color("#14262a"),Color("#708278")))
	amount_row.add_child(qty)
	primary=_button(shell,Rect2(22,253,241,38),"",_send_primary,true)
	secondary=_button(shell,Rect2(277,253,241,38),"",_send_secondary)
	eat_button=_button(shell,Rect2(22,300,155,32),"Съесть порцию",func():command.emit(5,1))
	vault_button=_button(shell,Rect2(186,300,155,32),"Склад вещей",func():vault_requested.emit())
	eat_button.tooltip_text="Использовать одну порцию из реального инвентаря"
	var hint:=_label(shell,Rect2(205,301,312,30),"Tab · выбор   Enter · действие   Esc · закрыть",12,MUTE)
	hint.horizontal_alignment=HORIZONTAL_ALIGNMENT_RIGHT
	result_box=_pane(shell,Rect2(22,337,496,26),Color("#13272a"),Color("#314c46"),4)
	result_label=_label(result_box,Rect2(8,1,478,24),"",12,JADE)

func present(data:Dictionary)->void:
	_build()
	var opening:=not visible
	state=data.duplicate(true)
	var kind:=clampi(int(state.get("kind",0)),0,2)
	var station:=int(state.get("station",-1))
	var changed:=_station!=station
	if changed:qty.value=1
	_station=station
	var available:=bool(state.get("open",false))
	var on_rest:=bool(state.get("resting",false))
	var staff:=str(state.get("staff_name","")).strip_edges()
	heading.text=KIND_ICON[kind]+"  "+KIND_TITLE[kind]
	staff_label.text=("Место для отдыха" if kind==2 else ("На месте: "+staff if available and not staff.is_empty() else ("Сотрудник: "+staff+" (нет обслуживания)" if not staff.is_empty() else "Сотрудника нет на месте")))
	status_label.text=("●  Открыто" if available else "●  Закрыто")
	status_label.add_theme_color_override("font_color",JADE if available else RED)
	money_label.text=str(state.get("gold",0))
	bank_label.text=str(state.get("bank",0))
	food_label.text=str(state.get("food",0))
	var hours:=str(state.get("hours","")).strip_edges()
	var open_info:=("Часы работы: "+hours if not hours.is_empty() else "Обслуживание сейчас недоступно; попробуйте позже.")
	_primary_action=-1;_secondary_action=-1
	if kind==0:
		detail_label.text=("Рагу · %s золота за порцию · в запасе %s"%[state.get("price",0),state.get("stock",0)]) if available else open_info
		qty_label.text="Количество порций"
		primary.text="Купить рагу";_primary_action=0
	elif kind==1:
		detail_label.text="Сбережения доступны лично у кассы. Введите сумму." if available else open_info
		qty_label.text="Сумма в золоте"
		primary.text="Внести";_primary_action=1
		secondary.text="Снять";_secondary_action=2
	else:
		detail_label.text=("Вы отдыхаете. Мир продолжает жить." if on_rest else "Свободное место восстанавливает силы с течением времени.") if available or on_rest else "Место недоступно."
		primary.text="Встать" if on_rest else "Сесть и отдохнуть"
		_primary_action=4 if on_rest else 3
	amount_row.visible=kind!=2
	primary.disabled=not available and not(kind==2 and on_rest)
	secondary.visible=_secondary_action>=0
	secondary.disabled=not available
	primary.size.x=241 if secondary.visible else 496
	eat_button.visible=int(state.get("food",0))>0
	vault_button.visible=kind==1;vault_button.disabled=not available
	var message:=str(state.get("message",""))
	result_label.text=message if not message.is_empty() else ("Выберите действие. Результат определяет игра." if available else "Услуга сейчас недоступна.")
	# Never infer a successful transaction from price, balance, button presses or stock.
	show()
	if opening or changed:
		if kind!=2 and available:qty.get_line_edit().grab_focus()
		elif not primary.disabled:primary.grab_focus()
		else:close_button.grab_focus()

func _send_primary()->void:
	if _primary_action>=0:
		command.emit(_primary_action,int(qty.value) if int(state.get("kind",0))!=2 else 1)

func _send_secondary()->void:
	if _secondary_action>=0:command.emit(_secondary_action,int(qty.value))

func _dismiss()->void:
	hide();dismissed.emit()

func _input(event:InputEvent)->void:
	if visible and event is InputEventKey and event.pressed and not event.echo and event.keycode==KEY_ESCAPE:
		get_viewport().set_input_as_handled()
		_dismiss()
