extends Panel
## All rows originate from real World stats; sorting is presentation only.
signal close_requested
const S:=preload("res://scripts/front/front_style.gd")
const PAGE:=9
const JOBS:=["Воин","Лучник","Маг","Мечник"]
var rows:Array=[]
var mode:="level"
var page:int=0
var actor_id:int=0
var built:=false
var count_lbl:Label
var mode_level:Button
var mode_elo:Button
var mode_gear:Button
var entries:Control
var previous:Button
var next:Button
var page_label:Label
var last_payload:Dictionary={}

func setup()->void:
	if built:return
	built=true
	size=Vector2(790,480)
	mouse_filter=Control.MOUSE_FILTER_STOP
	add_theme_stylebox_override("panel",S.box(Color("#14282cf7"),S.GOLD,1,13))
	S.label(self,Rect2(22,12,630,43),"РЕЙТИНГ МИРА",26,S.GOLD)
	var close:=S.button(self,Rect2(730,16,43,33),"×",false)
	close.pressed.connect(func():close_requested.emit())
	count_lbl=S.label(self,Rect2(22,54,746,23),"",14,S.SOFT)
	mode_level=S.button(self,Rect2(22,84,235,34),"Уровень / опыт",false,true)
	mode_elo=S.button(self,Rect2(267,84,205,34),"Elo",false)
	mode_gear=S.button(self,Rect2(482,84,224,34),"Gear Score",false)
	mode_level.pressed.connect(func():mode="level";page=0;_render())
	mode_elo.pressed.connect(func():mode="elo";page=0;_render())
	mode_gear.pressed.connect(func():mode="gear";page=0;_render())
	S.line(self,Vector2(22,125),746)
	var headers:=["№","Персонаж","Класс","Ур.","Опыт","GS","Elo","Гильдия"]
	var x:=[22,74,281,373,430,503,572,642]
	var w:=[44,200,90,54,70,65,66,126]
	for i in headers.size():S.label(self,Rect2(x[i],129,w[i],25),headers[i],13,S.SOFT)
	entries=Control.new();entries.position=Vector2(22,158);entries.size=Vector2(746,264)
	entries.mouse_filter=Control.MOUSE_FILTER_IGNORE
	add_child(entries)
	previous=S.button(self,Rect2(22,433,120,31),"←  Назад",false)
	next=S.button(self,Rect2(648,433,120,31),"Далее  →",false)
	page_label=S.label(self,Rect2(150,433,490,31),"",14,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	previous.pressed.connect(func():page=maxi(0,page-1);_render())
	next.pressed.connect(func():page+=1;_render())
	_render()

func present(data:Dictionary)->void:
	setup()
	if data==last_payload:return
	last_payload=data.duplicate(true)
	actor_id=int(data.get("playerId",0))
	rows.clear()
	for entry in data.get("leaders",[]):
		if entry is Dictionary and entry.has("id") and entry.has("name") and entry.has("level") and entry.has("xp"):
			rows.append(entry.duplicate(true))
	_render()

func _actual_elo(row:Dictionary)->bool:
	if not row.has("elo"):return false
	if row.has("matches"):return int(row.matches)>0
	if row.has("wins") or row.has("losses") or row.has("draws"):
		return int(row.get("wins",0))+int(row.get("losses",0))+int(row.get("draws",0))>0
	return bool(last_payload.get("elo_available",false))

func _actual_gear(row:Dictionary)->bool:
	return row.has("gearScore") and row.gearScore!=null and (row.gearScore is int or row.gearScore is float) and int(row.gearScore)>=0

func _sorted()->Array:
	var result:Array=[]
	for row in rows:
		if mode=="level" or (mode=="elo" and _actual_elo(row)) or (mode=="gear" and _actual_gear(row)):result.append(row)
	result.sort_custom(func(a:Dictionary,b:Dictionary):
		if mode=="gear":
			if int(a.gearScore)!=int(b.gearScore):return int(a.gearScore)>int(b.gearScore)
			return int(a.id)<int(b.id)
		if mode=="elo" and int(a.elo)!=int(b.elo):return int(a.elo)>int(b.elo)
		if int(a.level)!=int(b.level):return int(a.level)>int(b.level)
		if int(a.xp)!=int(b.xp):return int(a.xp)>int(b.xp)
		return int(a.id)<int(b.id))
	return result

func _render()->void:
	if not built:return
	var has_elo:=false
	var has_gear:=false
	for row in rows:
		if _actual_elo(row):has_elo=true
		if _actual_gear(row):has_gear=true
	mode_elo.disabled=not has_elo
	mode_elo.tooltip_text="Рейтинг после реальных матчей" if not has_elo else "Сортировать по Elo"
	mode_elo.text="Elo" if has_elo else "Elo · нет матчей"
	if mode=="elo" and not has_elo:mode="level"
	if mode=="gear" and not has_gear:mode="level"
	mode_gear.text="Gear Score" if has_gear else "Gear Score · нет данных"
	mode_gear.tooltip_text="Оценка только надетого снаряжения из игрового ядра"
	S.paint_button(mode_level,false,mode=="level")
	S.paint_button(mode_elo,false,mode=="elo")
	S.paint_button(mode_gear,false,mode=="gear")
	mode_elo.disabled=not has_elo
	mode_gear.disabled=not has_gear
	count_lbl.text="Участников в данных: %d · локальный мир"%rows.size()
	for n in entries.get_children():
		entries.remove_child(n);n.queue_free()
	var sorted:=_sorted()
	var max_page:=maxi(0,ceili(float(sorted.size())/PAGE)-1)
	page=clampi(page,0,max_page)
	if sorted.is_empty():
		S.label(entries,Rect2(10,65,726,52),"Нет доступной статистики мира.",18,S.SOFT,HORIZONTAL_ALIGNMENT_CENTER)
	else:
		var subset:=sorted.slice(page*PAGE,mini(sorted.size(),(page+1)*PAGE))
		for i in subset.size():
			var row:Dictionary=subset[i]
			var is_self:=bool(row.get("isPlayer",false)) or (actor_id!=0 and int(row.id)==actor_id)
			var panel:=S.pane(entries,Rect2(0,i*29,746,28),Color("#25463f") if is_self else (Color("#1a3538") if i%2==0 else Color("#182f32")),S.GOLD if is_self else Color("#294747"))
			var job:=int(row.get("job",-1))
			S.label(panel,Rect2(3,0,45,28),str(page*PAGE+i+1),14,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
			if job>=0 and job<4:S.portrait(panel,Rect2(51,0,25,27),job)
			S.label(panel,Rect2(80,0,176,28),str(row.name)+(" · вы" if is_self else ""),15,S.WHITE).clip_text=true
			S.label(panel,Rect2(259,0,90,28),JOBS[job] if job>=0 and job<4 else "—",13,S.SOFT).clip_text=true
			S.label(panel,Rect2(351,0,54,28),str(row.level),15,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
			S.label(panel,Rect2(408,0,70,28),str(row.xp),14,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
			S.label(panel,Rect2(479,0,65,28),str(row.gearScore) if _actual_gear(row) else "—",14,S.GOLD,HORIZONTAL_ALIGNMENT_CENTER)
			S.label(panel,Rect2(549,0,66,28),str(row.elo) if _actual_elo(row) else "—",14,S.WHITE,HORIZONTAL_ALIGNMENT_CENTER)
			var guild:Variant=row.get("guild","")
			var guild_name:=str(guild.get("name","")) if guild is Dictionary else str(guild)
			S.label(panel,Rect2(619,0,126,28),guild_name if not guild_name.is_empty() else "—",13,S.SOFT).clip_text=true
	page_label.text="%d / %d · %d участников"%( [page+1,max_page+1,sorted.size()] )
	previous.disabled=page<=0
	next.disabled=page>=max_page
