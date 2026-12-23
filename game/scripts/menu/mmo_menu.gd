extends Control
## Thin permanent toolbar + real-data drawers. Main owns gameplay input.
signal action_requested(key:String)
signal guild_requested(action:String,payload:Dictionary)
signal dismissed
const S:=preload("res://scripts/front/front_style.gd")
const Art:=preload("res://art/menu/menu_icons.png")
const Leaders:=preload("res://scripts/menu/leaderboard_panel.gd")
const Guild:=preload("res://scripts/menu/guild_panel.gd")
const KEYS:=["character","inventory","guild","leaderboard","map","arena"]
const TITLES:=["Герой","Рюкзак","Гильдии","Лидеры","Карта","Арена"]
var snapshot:Dictionary={}
var built:=false
var blocked:=false
var toolbar:Panel
var buttons:Array[Button]=[]
var leaderboard:Panel
var guild:Panel
var opened:=""

func _ready()->void:
	if not built:_build()
func _build()->void:
	built=true
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	toolbar=S.pane(self,Rect2(1099,153,172,119),Color("#14282cf0"))
	for i in 6:
		var b:=S.button(toolbar,Rect2(6+(i%3)*54,6+(i/3)*54,51,51),"",false)
		b.focus_mode=Control.FOCUS_NONE
		var tex:=AtlasTexture.new();tex.atlas=Art;tex.region=Rect2(i*32,0,32,32)
		S.image(b,Rect2(12,2,27,29),tex)
		S.label(b,Rect2(1,31,49,17),TITLES[i],10,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
		b.tooltip_text=TITLES[i]
		b.pressed.connect(func():_request(KEYS[i]))
		buttons.append(b)
	leaderboard=Leaders.new();leaderboard.position=Vector2(245,124);add_child(leaderboard);leaderboard.setup()
	leaderboard.close_requested.connect(close_panel);leaderboard.hide()
	guild=Guild.new();guild.position=Vector2(245,124);add_child(guild);guild.setup()
	guild.close_requested.connect(close_panel);guild.guild_requested.connect(func(a:String,p:Dictionary):guild_requested.emit(a,p))
	guild.hide()
	present(snapshot)

func present(data:Dictionary)->void:
	if not built:_build()
	snapshot=data.duplicate(true)
	var availability:Dictionary=snapshot.get("availability",{})
	for i in 6:
		var key:String=KEYS[i]
		var available:=bool(availability.get(key,key!="arena"))
		# Guild/leaderboard panels may honestly show unavailable state, even
		# if registration or Elo are not implemented yet.
		if key in ["guild","leaderboard"]:available=true
		buttons[i].disabled=not available or blocked
		buttons[i].modulate=Color.WHITE if available else Color(1,1,1,.48)
		buttons[i].tooltip_text=TITLES[i] if available else TITLES[i]+" · пока недоступно"
	if opened=="leaderboard":leaderboard.present(snapshot)
	elif opened=="guild":
		var g:Dictionary=snapshot.get("guild",{})
		guild.present(g)

func _request(key:String)->void:
	if blocked:return
	if key=="leaderboard" or key=="guild":open_panel(key)
	else:
		if not opened.is_empty():close_panel()
	action_requested.emit(key)

func open_panel(key:String)->void:
	if blocked or key not in ["leaderboard","guild"]:return
	opened=key
	leaderboard.visible=key=="leaderboard"
	guild.visible=key=="guild"
	if key=="leaderboard":leaderboard.present(snapshot)
	else:guild.present(snapshot.get("guild",{}))

func close_panel()->void:
	if opened.is_empty():return
	opened=""
	leaderboard.hide();guild.hide();dismissed.emit()

func has_open_panel()->bool:
	return not opened.is_empty()

func set_blocked(value:bool)->void:
	blocked=value
	if not built:return
	toolbar.visible=not value
	if value and has_open_panel():close_panel()
	present(snapshot)

func _unhandled_input(event:InputEvent)->void:
	if has_open_panel() and event is InputEventKey and event.pressed and event.keycode==KEY_ESCAPE:
		close_panel();get_viewport().set_input_as_handled()
