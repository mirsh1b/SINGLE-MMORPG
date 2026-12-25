extends Panel
## No synthesized membership or permissions. Layout can be shown before
## membership services exist, but actions remain disabled.
signal close_requested
signal guild_requested(action:String,payload:Dictionary)
const S:=preload("res://scripts/front/front_style.gd")
const JOBS:=["Воин","Лучник","Маг","Мечник"]
const PAGE:=9
var state:Dictionary={}
var built:=false
var member_page:int=0
var selected_member:int=0
var selected_guild:int=0
var is_member:=false
var title:Label
var status:Label
var roster_heading:Label
var role:Label
var count:Label
var rows:Control
var controls:Control
var previous:Button
var next:Button
var page_text:Label
var name_input:LineEdit
var message:Label
var register:Button
var join:Button
var invite:Button
var leave:Button
var kick:Button
var promote:Button
var candidates:OptionButton
var dialog:ConfirmationDialog
var pending_action:=""
var pending_payload:Dictionary={}

func setup()->void:
	if built:return
	built=true
	size=Vector2(790,480)
	mouse_filter=Control.MOUSE_FILTER_STOP
	add_theme_stylebox_override("panel",S.box(Color("#14282cf7"),S.GOLD,1,13))
	title=S.label(self,Rect2(23,12,650,41),"ГИЛЬДИИ",26,S.GOLD)
	var close:=S.button(self,Rect2(730,16,43,33),"×",false)
	close.pressed.connect(func():close_requested.emit())
	status=S.label(self,Rect2(24,56,745,27),"",14,S.SOFT)
	var l:=S.pane(self,Rect2(17,91,431,343),Color("#193438"))
	var r:=S.pane(self,Rect2(462,91,311,343),Color("#193438"))
	roster_heading=S.label(l,Rect2(13,10,405,30),"СОСТАВ / РЕГИСТР",18,S.GOLD)
	role=S.label(r,Rect2(13,10,285,30),"Роль: —",18,S.GOLD)
	count=S.label(r,Rect2(13,43,285,25),"Участники: —",14,S.SOFT)
	rows=Control.new();rows.position=Vector2(10,48);rows.size=Vector2(410,264);rows.mouse_filter=Control.MOUSE_FILTER_IGNORE
	l.add_child(rows)
	previous=S.button(l,Rect2(13,313,78,23),"←",false)
	next=S.button(l,Rect2(340,313,78,23),"→",false)
	page_text=S.label(l,Rect2(100,311,231,25),"",12,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	previous.pressed.connect(func():member_page=maxi(0,member_page-1);_render_roster())
	next.pressed.connect(func():member_page+=1;_render_roster())
	controls=Control.new();controls.position=Vector2(0,75);controls.size=Vector2(311,268);controls.mouse_filter=Control.MOUSE_FILTER_IGNORE
	r.add_child(controls)
	message=S.label(self,Rect2(24,440,745,32),"",14,S.SOFT)
	message.clip_text=true
	dialog=ConfirmationDialog.new()
	dialog.title="Подтвердите действие"
	add_child(dialog)
	dialog.confirmed.connect(func():if not pending_action.is_empty():guild_requested.emit(pending_action,pending_payload.duplicate(true));pending_action="")
	_render()

func present(data:Dictionary)->void:
	setup()
	if state==data:return
	var previous_id:=int(state.get("id",0))
	var draft:=name_input.text if is_instance_valid(name_input) else ""
	state=data.duplicate(true)
	if previous_id!=int(state.get("id",0)):
		selected_member=0;selected_guild=0;member_page=0
	_render()
	if is_instance_valid(name_input):name_input.text=draft


func _wipe(control:Control)->void:
	for child in control.get_children():
		control.remove_child(child);child.queue_free()

func _render()->void:
	if not built:return
	var available:=bool(state.get("available",false))
	is_member=available and int(state.get("id",0))!=0
	var guild_name:=str(state.get("name",""))
	title.text="ГИЛЬДИИ · "+guild_name if is_member else "ГИЛЬДИИ"
	status.text="Управляйте своим составом" if is_member else ("Регистрация и поиск гильдии" if available else "Сервис гильдий пока недоступен.")
	role.text="Роль: "+str(state.get("role","—")) if is_member else "Роль: —"
	count.text="Участники: %d"%int(state.get("memberCount",0)) if is_member else "Участники: —"
	message.text=str(state.get("message",""))
	if message.text.is_empty() and not available:message.text="Все действия недоступны до подключения игровой логики."
	roster_heading.text="СОСТАВ ГИЛЬДИИ" if is_member else "РЕГИСТР ГИЛЬДИЙ"
	_wipe(controls)
	if is_member:_member_controls()
	else:_registration_controls(available)
	_render_roster()
	_refresh_buttons()

func _registration_controls(available:bool)->void:
	S.label(controls,Rect2(13,0,285,27),"Регистрация гильдии",15,S.WHITE)
	name_input=LineEdit.new()
	name_input.position=Vector2(13,33);name_input.size=Vector2(285,36)
	name_input.max_length=28;name_input.placeholder_text="Название гильдии"
	name_input.editable=available and bool(state.get("canRegister",false))
	name_input.add_theme_stylebox_override("normal",S.box(Color("#112729"),S.BORDER,1,6))
	controls.add_child(name_input)
	register=S.button(controls,Rect2(13,78,285,40),"Зарегистрировать",true)
	register.disabled=not available or not bool(state.get("canRegister",false))
	register.pressed.connect(func():
		if not register.disabled and not name_input.text.strip_edges().is_empty():guild_requested.emit("register",{"name":name_input.text.strip_edges()}))
	S.line(controls,Vector2(13,136),285)
	S.label(controls,Rect2(13,143,285,27),"Вступление / поиск",15,S.WHITE)
	S.label(controls,Rect2(13,170,285,24),"Выберите реальную гильдию слева",12,S.SOFT)
	join=S.button(controls,Rect2(13,204,285,39),"Подать заявку",false)
	join.pressed.connect(func():
		if not join.disabled and selected_guild>0:guild_requested.emit("join",{"guildId":selected_guild}))
	invite=null;leave=null;kick=null;promote=null;candidates=null

func _member_controls()->void:
	S.label(controls,Rect2(13,0,285,27),"Управление",15,S.WHITE)
	candidates=OptionButton.new()
	candidates.position=Vector2(13,32);candidates.size=Vector2(285,34)
	for entry in state.get("inviteCandidates",[]):
		if entry is Dictionary and entry.has("id"):candidates.add_item(str(entry.get("name","")),int(entry.id))
	controls.add_child(candidates)
	if candidates.item_count==0:candidates.disabled=true
	invite=S.button(controls,Rect2(13,75,285,37),"Пригласить",true)
	invite.pressed.connect(func():
		if not invite.disabled and candidates.selected>=0:guild_requested.emit("invite",{"memberId":candidates.get_item_id(candidates.selected)}))
	promote=S.button(controls,Rect2(13,123,285,35),"Повысить участника",false)
	promote.pressed.connect(func():
		if not promote.disabled and selected_member>0:guild_requested.emit("promote",{"memberId":selected_member}))
	kick=S.button(controls,Rect2(13,166,285,35),"Исключить участника",false)
	kick.pressed.connect(func():
		if not kick.disabled and selected_member>0:_confirm("kick",{"memberId":selected_member},"Исключить выбранного участника?"))
	leave=S.button(controls,Rect2(13,209,285,35),"Покинуть гильдию",false)
	leave.pressed.connect(func():
		if not leave.disabled:_confirm("leave",{"guildId":int(state.get("id",0))},"Покинуть эту гильдию?"))
	register=null;join=null;name_input=null

func _confirm(key:String,payload:Dictionary,txt:String)->void:
	pending_action=key
	pending_payload=payload
	dialog.dialog_text=txt
	dialog.popup_centered()

func _refresh_buttons()->void:
	if is_instance_valid(join):join.disabled=not bool(state.get("available",false)) or not bool(state.get("canJoin",false)) or selected_guild<=0
	if is_instance_valid(invite):invite.disabled=not bool(state.get("canInvite",false)) or candidates.item_count==0
	if is_instance_valid(kick):kick.disabled=not bool(state.get("canKick",false)) or selected_member<=0
	if is_instance_valid(promote):promote.disabled=not bool(state.get("canPromote",false)) or selected_member<=0
	if is_instance_valid(leave):leave.disabled=not bool(state.get("canLeave",false))

func _render_roster()->void:
	if not built:return
	_wipe(rows)
	var list:Array=state.get("members",[]) if is_member else state.get("availableGuilds",[])
	var max_page:=maxi(0,ceili(float(list.size())/PAGE)-1)
	member_page=clampi(member_page,0,max_page)
	if list.is_empty():
		var txt:="Нет зарегистрированных гильдий." if bool(state.get("available",false)) else "Данные пока недоступны."
		S.label(rows,Rect2(10,75,390,48),txt,16,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	else:
		var visible_rows:=list.slice(member_page*PAGE,mini(list.size(),(member_page+1)*PAGE))
		for i in visible_rows.size():
			var entry:Dictionary=visible_rows[i]
			var id:=int(entry.get("id",0))
			var chosen:=id==(selected_member if is_member else selected_guild)
			var button:=S.button(rows,Rect2(0,i*29,410,27),"",false,chosen)
			var name:=str(entry.get("name",""))
			S.label(button,Rect2(8,0,243,27),name,14,S.WHITE).clip_text=true
			var detail:=str(entry.get("role",""))+" · ур. "+str(entry.get("level",1)) if is_member else str(entry.get("memberCount",0))+" участников"
			S.label(button,Rect2(251,0,152,27),detail,12,S.SOFT,HORIZONTAL_ALIGNMENT_RIGHT).clip_text=true
			button.pressed.connect(func():
				if is_member:selected_member=id
				else:selected_guild=id
				_render_roster();_refresh_buttons())
	previous.disabled=member_page<=0;next.disabled=member_page>=max_page
	page_text.text="%d / %d"%[member_page+1,max_page+1]
