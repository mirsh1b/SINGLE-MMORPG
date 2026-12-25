extends Control
## Thin, real menu only. Slots and actual population are supplied by U's
## persistent world; no made-up online counts or local fake saves.
signal create_requested(slot:int,name:String,job:int)
signal enter_requested(slot:int)
const FrontTheme:=preload("res://scripts/front/front_style.gd")
const LANDSCAPE:=preload("res://art/front/gate_landscape.png")
const BASE:=Vector2(1280,720)
const NAMES:=["Воин","Лучник","Маг","Мечник"]
const ROLES:=["Защита · ближний","Шаг · дистанция","Ресурс · магия","Двуручный урон"]
const HEALTH:=[120,90,70,100]
const ENERGY:=[60,85,120,75]
const HUES:=[Color("#70a6e2"),Color("#98bf72"),Color("#c79ed8"),Color("#e4a178")]
var rows:Array=[]
var population:int=0
var current_slot:int=0
var current_job:int=0
var waiting:=false
var prepared:=false
var stage:Control
var world_page:Control
var slots_page:Control
var slot_list:Panel
var details:Panel
var world_count:Label
var world_slots:Label
var slot_buttons:Array[Button]=[]
var class_buttons:Array[Button]=[]
var class_picks:Array[Label]=[]
var name_input:LineEdit
var error_text:Label
var action:Button
var form_title:Label
var slot_page_active:=false

func setup(slots:Array,count:int)->void:
	population=maxi(0,count)
	if not prepared:
		_build()
	apply_slots(slots)
	_show_world()

func apply_slots(data:Array)->void:
	rows.clear()
	for i in 5:
		if i<data.size() and data[i] is Dictionary:
			var row:Dictionary=data[i]
			rows.append({"occupied":bool(row.get("occupied",false)),"name":str(row.get("name","")),
				"job":clampi(int(row.get("job",0)),0,3),"level":maxi(1,int(row.get("level",1)))})
		else:
			rows.append({"occupied":false,"name":"","job":0,"level":1})
	waiting=false
	if prepared:
		_update_counts()
		_rebuild_slots()
		if slot_page_active:_show_detail()

func show_error(message:String)->void:
	waiting=false
	if is_instance_valid(error_text):
		error_text.text=message
	if is_instance_valid(action):
		action.disabled=false

func _fit()->void:
	if not is_instance_valid(stage):return
	var screen:=size
	if screen.x<1 or screen.y<1:screen=get_viewport_rect().size
	var k:=minf(screen.x/BASE.x,screen.y/BASE.y)
	stage.position=(screen-BASE*k)*.5
	stage.scale=Vector2.ONE*k

func _timerless_page()->Control:
	var page:=Control.new()
	page.size=BASE
	page.mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage.add_child(page)
	return page

func _build()->void:
	prepared=true
	mouse_filter=Control.MOUSE_FILTER_STOP
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	var base:=ColorRect.new()
	base.color=Color("#102125")
	base.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	base.mouse_filter=Control.MOUSE_FILTER_IGNORE
	add_child(base)
	stage=Control.new()
	stage.size=BASE
	stage.mouse_filter=Control.MOUSE_FILTER_IGNORE
	add_child(stage)
	FrontTheme.image(stage,Rect2(Vector2.ZERO,BASE),LANDSCAPE)
	var veil:=ColorRect.new()
	veil.size=BASE
	veil.color=Color(0.02,.08,.08,.17)
	veil.mouse_filter=Control.MOUSE_FILTER_IGNORE
	stage.add_child(veil)
	var top:=FrontTheme.pane(stage,Rect2(35,21,1210,91),Color("#14282ceb"))
	var crest:=FrontTheme.pane(top,Rect2(18,16,58,58),Color("#263f3e"),FrontTheme.GOLD)
	FrontTheme.label(crest,Rect2(0,0,58,58),"◆",31,FrontTheme.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	FrontTheme.label(top,Rect2(89,9,741,51),"SINGLE MMORPG",35,FrontTheme.GOLD)
	FrontTheme.label(top,Rect2(91,58,700,25),"ОДИН ГЕРОЙ · ЖИВОЙ МИР",14,FrontTheme.SOFT)
	var pill:=FrontTheme.pane(top,Rect2(970,22,222,45),Color("#193c35"),Color("#6b986f"))
	FrontTheme.label(pill,Rect2(12,0,198,45),"●  ЛОКАЛЬНЫЙ МИР",16,Color("#abe1a4"),HORIZONTAL_ALIGNMENT_CENTER)
	world_page=_timerless_page()
	slots_page=_timerless_page()
	var footer:=FrontTheme.pane(stage,Rect2(35,663,1210,36),Color("#12292be6"))
	FrontTheme.label(footer,Rect2(14,0,950,36),"Офлайн  •  Сохранения на этом устройстве",14,FrontTheme.SOFT)
	FrontTheme.label(footer,Rect2(975,0,220,36),"SINGLE MMORPG",13,FrontTheme.GOLD,HORIZONTAL_ALIGNMENT_RIGHT)
	_build_world()
	_build_slots()
	resized.connect(_fit)
	call_deferred("_fit")

func _build_world()->void:
	var card:=FrontTheme.pane(world_page,Rect2(47,136,492,501),Color("#14282cf5"),FrontTheme.BORDER)
	FrontTheme.label(card,Rect2(26,23,440,29),"01 / ВЫБОР МИРА",15,FrontTheme.GOLD)
	FrontTheme.label(card,Rect2(26,65,440,48),"Мир SINGLE MMORPG",29,FrontTheme.WHITE)
	FrontTheme.label(card,Rect2(26,116,430,45),"Локальный мир без подключения к сети.",17,FrontTheme.SOFT)
	FrontTheme.line(card,Vector2(27,176),438)
	var state:=FrontTheme.pane(card,Rect2(26,199,440,76),Color("#203c3b"))
	FrontTheme.label(state,Rect2(14,7,410,24),"Участники симуляции",15,FrontTheme.SOFT)
	world_count=FrontTheme.label(state,Rect2(14,28,410,40),"",25,FrontTheme.WHITE)
	var saved:=FrontTheme.pane(card,Rect2(26,290,440,76),Color("#203c3b"))
	FrontTheme.label(saved,Rect2(14,7,410,24),"Ваши герои",15,FrontTheme.SOFT)
	world_slots=FrontTheme.label(saved,Rect2(14,28,410,40),"",25,FrontTheme.WHITE)
	var next:=FrontTheme.button(card,Rect2(26,411,440,58),"ВЫБРАТЬ МИР   →",true)
	next.pressed.connect(_show_slots)
	var caption:=FrontTheme.pane(world_page,Rect2(747,526,485,111),Color("#162d30e8"),FrontTheme.BORDER)
	FrontTheme.label(caption,Rect2(19,13,445,29),"ВАШЕ ПРИКЛЮЧЕНИЕ",19,FrontTheme.GOLD)
	FrontTheme.label(caption,Rect2(19,45,445,48),"Вы управляете одним героем.\nОстальные жители действуют сами.",16,FrontTheme.WHITE)

func _build_slots()->void:
	slot_list=FrontTheme.pane(slots_page,Rect2(47,136,357,501))
	details=FrontTheme.pane(slots_page,Rect2(422,136,811,501),Color("#162c30f8"))
	_rebuild_slots()

func _update_counts()->void:
	var n:=0
	for row in rows:
		if bool(row.occupied):n+=1
	world_count.text="%d · автономный мир"%population
	world_slots.text="%d / 5 слотов занято"%n

func _clear(panel:Control)->void:
	for child in panel.get_children():
		panel.remove_child(child)
		child.queue_free()

func _rebuild_slots()->void:
	if not is_instance_valid(slot_list):return
	_clear(slot_list)
	slot_buttons.clear()
	FrontTheme.label(slot_list,Rect2(15,15,327,35),"02 / ПЕРСОНАЖИ",18,FrontTheme.GOLD)
	var back:=FrontTheme.button(slot_list,Rect2(13,444,331,40),"←   Назад к миру",false)
	back.pressed.connect(_show_world)
	for i in 5:
		var b:=FrontTheme.button(slot_list,Rect2(13,60+i*74,331,66),"",false,i==current_slot)
		slot_buttons.append(b)
		var row:Dictionary=rows[i] if i<rows.size() else {"occupied":false}
		var number:=FrontTheme.pane(b,Rect2(8,9,47,47),Color("#233e3c"),FrontTheme.BORDER)
		if bool(row.occupied):
			FrontTheme.portrait(number,Rect2(3,2,41,43),int(row.job))
			FrontTheme.label(b,Rect2(66,4,247,30),str(row.name),18,FrontTheme.WHITE).clip_text=true
			FrontTheme.label(b,Rect2(66,33,247,28),"%s  ·  ур. %d"%[NAMES[int(row.job)],int(row.level)],14,FrontTheme.SOFT)
		else:
			FrontTheme.label(number,Rect2(0,0,47,47),"+",27,FrontTheme.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
			FrontTheme.label(b,Rect2(66,4,240,30),"Слот %d"%(i+1),18,FrontTheme.WHITE)
			FrontTheme.label(b,Rect2(66,33,240,25),"Создать героя",14,FrontTheme.SOFT)
		b.pressed.connect(func():_select(i))

func _select(index:int)->void:
	if waiting or index<0 or index>=5:return
	current_slot=index
	current_job=0
	for i in slot_buttons.size():FrontTheme.paint_button(slot_buttons[i],false,i==current_slot)
	_show_detail()

func _show_world()->void:
	if waiting:return
	slot_page_active=false
	world_page.show()
	slots_page.hide()

func _show_slots()->void:
	slot_page_active=true
	world_page.hide()
	slots_page.show()
	_rebuild_slots()
	_show_detail()

func _show_detail()->void:
	_clear(details)
	class_buttons.clear()
	class_picks.clear()
	error_text=null
	name_input=null
	action=null
	var row:Dictionary=rows[current_slot] if current_slot<rows.size() else {"occupied":false}
	if bool(row.occupied):
		_existing(row)
	else:
		_create_form()

func _create_form()->void:
	form_title=FrontTheme.label(details,Rect2(25,13,760,49),"Создание героя · слот %d"%(current_slot+1),28,FrontTheme.WHITE)
	FrontTheme.label(details,Rect2(26,69,755,24),"Имя героя (1–20 знаков)",16,FrontTheme.SOFT)
	name_input=LineEdit.new()
	name_input.position=Vector2(25,100)
	name_input.size=Vector2(760,46)
	name_input.max_length=20
	name_input.placeholder_text="Введите имя персонажа"
	name_input.add_theme_font_size_override("font_size",20)
	name_input.add_theme_color_override("font_color",FrontTheme.WHITE)
	name_input.add_theme_color_override("font_placeholder_color",Color("#8da6a0"))
	name_input.add_theme_stylebox_override("normal",FrontTheme.box(Color("#112729"),FrontTheme.BORDER,1,7))
	name_input.add_theme_stylebox_override("focus",FrontTheme.box(Color("#112729"),FrontTheme.GOLD,2,7))
	name_input.text_submitted.connect(func(_value:String):_submit())
	details.add_child(name_input)
	FrontTheme.label(details,Rect2(26,154,760,25),"Класс героя",16,FrontTheme.SOFT)
	for i in 4:
		var b:=FrontTheme.button(details,Rect2(25+i*192,187,184,203),"",false,i==current_job)
		class_buttons.append(b)
		var podium:=FrontTheme.pane(b,Rect2(45,10,94,93),Color("#102b2d"),HUES[i])
		FrontTheme.portrait(podium,Rect2(6,4,82,85),i)
		FrontTheme.label(b,Rect2(7,106,170,30),NAMES[i],21,HUES[i],HORIZONTAL_ALIGNMENT_CENTER)
		FrontTheme.label(b,Rect2(7,138,170,22),ROLES[i],14,FrontTheme.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
		FrontTheme.label(b,Rect2(7,160,170,21),"%d HP · %d ЭН"%[HEALTH[i],ENERGY[i]],14,FrontTheme.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
		class_picks.append(FrontTheme.label(b,Rect2(7,181,170,18),"",12,FrontTheme.GOLD,HORIZONTAL_ALIGNMENT_CENTER))
		b.pressed.connect(func():_pick(i))
	_pick(current_job)
	error_text=FrontTheme.label(details,Rect2(26,398,759,25),"",14,Color("#f49d81"))
	error_text.clip_text=true
	action=FrontTheme.button(details,Rect2(25,433,761,49),"СОЗДАТЬ ГЕРОЯ",true)
	action.pressed.connect(_submit)

func _pick(job:int)->void:
	if waiting:return
	current_job=job
	for i in class_buttons.size():
		FrontTheme.paint_button(class_buttons[i],false,i==job)
		class_picks[i].text="✓  ВЫБРАН" if i==job else "ВЫБРАТЬ"

func _existing(row:Dictionary)->void:
	var job:int=int(row.job)
	var hero_card:=FrontTheme.pane(details,Rect2(25,22,300,374),Color("#173538"),HUES[job])
	FrontTheme.portrait(hero_card,Rect2(52,21,196,234),job)
	FrontTheme.label(hero_card,Rect2(8,270,284,42),NAMES[job],28,HUES[job],HORIZONTAL_ALIGNMENT_CENTER)
	FrontTheme.label(hero_card,Rect2(8,315,284,39),"УР. %d"%int(row.level),20,FrontTheme.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
	FrontTheme.label(details,Rect2(352,33,433,57),str(row.name),35,FrontTheme.WHITE).clip_text=true
	FrontTheme.label(details,Rect2(352,96,433,30),"Персонаж · слот %d"%(current_slot+1),17,FrontTheme.SOFT)
	FrontTheme.line(details,Vector2(352,141),433)
	FrontTheme.label(details,Rect2(352,161,430,48),"Класс: "+NAMES[job],23,HUES[job])
	FrontTheme.label(details,Rect2(352,215,430,36),"Уровень %d"%int(row.level),20,FrontTheme.WHITE)
	FrontTheme.label(details,Rect2(352,285,430,70),"Сохранение найдено.\nПродолжите приключение этим героем.",17,FrontTheme.SOFT)
	error_text=FrontTheme.label(details,Rect2(26,398,759,25),"",14,Color("#f49d81"))
	error_text.clip_text=true
	action=FrontTheme.button(details,Rect2(25,433,761,49),"ВОЙТИ В МИР   →",true)
	action.pressed.connect(_enter)

func _submit()->void:
	if waiting or not is_instance_valid(name_input):return
	var display_name:=name_input.text.strip_edges()
	if display_name.length()<1 or display_name.length()>20:
		show_error("Укажите имя от 1 до 20 знаков.")
		return
	for i in 5:
		if i!=current_slot and bool(rows[i].occupied) and str(rows[i].name).to_lower()==display_name.to_lower():
			show_error("Такое имя уже занято в этом мире.")
			return
	waiting=true
	action.disabled=true
	error_text.text=""
	create_requested.emit(current_slot,display_name,current_job)

func _enter()->void:
	if waiting:return
	if current_slot<0 or current_slot>=rows.size() or not bool(rows[current_slot].occupied):return
	waiting=true
	action.disabled=true
	error_text.text=""
	enter_requested.emit(current_slot)
