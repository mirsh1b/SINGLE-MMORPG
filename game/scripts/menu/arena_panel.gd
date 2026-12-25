extends Control
## Thin registration desk UI. No simulated players, counters, matchmaking,
## Elo arithmetic, teleport, victory or elapsed queue time are invented.
signal queue_requested
signal cancel_requested
signal dismissed
signal report_requested
const S:=preload("res://scripts/front/front_style.gd")
const MENU_ART:=preload("res://art/menu/menu_icons.png")
var state:Dictionary={}
var built:=false
var shell:Panel
var status:Label
var status_note:Label
var rating:Label
var wins:Label
var losses:Label
var draws:Label
var staff:Label
var queue_btn:Button
var cancel_btn:Button
var message:Label
var match_text:Label
var timer_text:Label
var report_btn:Button
var waiting:=false

func _ready()->void:
	if not built:_build()
	hide()

func _build()->void:
	built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	shell=S.pane(self,Rect2(320,135,640,450),Color("#14282cf7"),S.GOLD)
	shell.mouse_filter=Control.MOUSE_FILTER_STOP
	var art:=AtlasTexture.new();art.atlas=MENU_ART;art.region=Rect2(5*32,0,32,32)
	S.image(shell,Rect2(19,13,43,43),art)
	S.label(shell,Rect2(70,12,490,50),"АРЕНА · РЕГИСТРАЦИЯ",25,S.GOLD)
	var close:=S.button(shell,Rect2(584,15,40,36),"×",false)
	close.pressed.connect(_dismiss)
	staff=S.label(shell,Rect2(22,65,596,25),"",14,S.SOFT)
	S.line(shell,Vector2(22,94),596)
	var values:Array[Label]=[]
	var captions:=["Elo","Победы","Поражения","Ничьи"]
	for i in 4:
		var card:=S.pane(shell,Rect2(22+i*150,106,144,72),Color("#1c393b"))
		S.label(card,Rect2(5,5,134,25),captions[i],13,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
		values.append(S.label(card,Rect2(5,29,134,37),"—",24,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER))
	rating=values[0];wins=values[1];losses=values[2];draws=values[3]
	var room:=S.pane(shell,Rect2(22,192,596,153),Color("#183739"))
	S.label(room,Rect2(14,8,568,29),"ДУЭЛЬ 1 НА 1",19,S.GOLD)
	status=S.label(room,Rect2(14,38,568,35),"",20,S.WHITE)
	status_note=S.label(room,Rect2(14,74,568,25),"",14,S.SOFT)
	match_text=S.label(room,Rect2(14,100,568,23),"",13,S.WHITE)
	timer_text=S.label(room,Rect2(14,123,568,23),"",13,S.SOFT)
	queue_btn=S.button(shell,Rect2(22,357,294,42),"Встать в очередь",true)
	cancel_btn=S.button(shell,Rect2(326,357,292,42),"Отменить очередь",false)
	queue_btn.pressed.connect(func():
		if not queue_btn.disabled and not waiting:
			waiting=true;queue_btn.disabled=true;cancel_btn.disabled=true;queue_requested.emit())
	cancel_btn.pressed.connect(func():
		if not cancel_btn.disabled and not waiting:
			waiting=true;queue_btn.disabled=true;cancel_btn.disabled=true;cancel_requested.emit())
	message=S.label(shell,Rect2(22,406,386,33),"",14,S.SOFT)
	report_btn=S.button(shell,Rect2(417,404,201,35),"Последний бой",false)
	report_btn.focus_mode=Control.FOCUS_NONE
	report_btn.pressed.connect(func():report_requested.emit())
	message.clip_text=true
	_render()

func present(data:Dictionary)->void:
	if not built:_build()
	state=data.duplicate(true)
	waiting=false
	_render()

func show_error(value:String)->void:
	waiting=false
	state["message"]=value
	_render()

func _field(key:String)->String:
	return str(state[key]) if state.has(key) else "—"

func _render()->void:
	if not built:return
	var available:=bool(state.get("available",false))
	var at:=bool(state.get("atRegistrar",false))
	var queued:=bool(state.get("queued",false))
	var match:Dictionary=state.get("match",{})
	var phase:=int(match.get("phase",-1))
	var registrar:=str(state.get("staffName",""))
	staff.text=("Регистратор: "+registrar if not registrar.is_empty() else "Регистрация на месте") if at else "Подойдите к регистратору в здании арены."
	rating.text=_field("elo");wins.text=_field("wins");losses.text=_field("losses");draws.text=_field("draws")
	var played:=int(state.get("wins",0))+int(state.get("losses",0))+int(state.get("draws",0))
	status_note.text="Рейтинг меняется только по итогам настоящих дуэлей." if played>0 else "Рейтинговых матчей пока нет."
	match_text.text=""
	timer_text.text=""
	if not available:
		status.text="Регистрация недоступна."
	elif phase==0:
		status.text="Матч сформирован · переход"
	elif phase==1:
		status.text="Матч идёт"
	elif phase==2:
		status.text="Возвращение из матча"
	elif queued:
		status.text="Вы в очереди"
		status_note.text="Ожидание реального соперника. Мир продолжает жить."
		if state.has("joinedTick") and state.has("currentTick"):
			var age:=maxi(0,int(state.currentTick)-int(state.joinedTick))
			timer_text.text="В очереди: %d с"%(age/10)
	else:
		status.text="Готов к регистрации" if at else "Регистрация у стойки арены"
		if not at:status_note.text="Зарегистрироваться можно только на месте."
	if not match.is_empty():
		var opponent:=str(match.get("opponentName",""))
		var result:=str(match.get("result",""))
		if not opponent.is_empty():match_text.text="Соперник: "+opponent
		if not result.is_empty():timer_text.text=result
	var current_message:=str(state.get("message",""))
	message.text=current_message
	if message.text.is_empty() and not available:message.text="Нет доступной регистрации. Действия отключены."
	queue_btn.disabled=waiting or not available or not at or queued or phase>=0 or not bool(state.get("canQueue",false))
	cancel_btn.disabled=waiting or not available or not queued or phase>=0 or not bool(state.get("canCancel",false))
	var report:Dictionary=state.get("scorecard",{})
	report_btn.visible=bool(report.get("finished",false))
	# Closing the panel is never cancellation. Only exact cancel signal changes
	# a queue, and only the native snapshot can announce a real match.

func _dismiss()->void:
	hide();dismissed.emit()

func _unhandled_input(event:InputEvent)->void:
	if visible and event is InputEventKey and event.pressed and event.keycode==KEY_ESCAPE:
		_dismiss();get_viewport().set_input_as_handled()
