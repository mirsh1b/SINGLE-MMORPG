extends Panel
## Compact tooltip/compare card, using only metadata supplied by snapshot.
const A:=preload("res://scripts/inventory/inventory_art.gd")
const S:=preload("res://scripts/front/front_style.gd")
func _wipe()->void:
	for child in get_children():
		remove_child(child);child.queue_free()
func _line(value:String,y:int,ink:Color=S.WHITE,px:int=14)->Label:
	var t:=S.label(self,Rect2(14,y,248,26),value,px,ink)
	t.clip_text=true
	return t
func _total(item:Dictionary)->Dictionary:
	var values:Dictionary=item.get("stats",{}).duplicate(true)
	for affix in item.get("affixes",[]).slice(0,2):
		if affix is Dictionary and affix.has("stat") and affix.has("value"):
			var key:=str(affix.stat)
			values[key]=float(values.get(key,0))+float(affix.value)
	return values
func display(item:Dictionary,equipped:Dictionary,compare:bool,job:int,level:int)->void:
	_wipe()
	if item.is_empty():
		hide()
		return
	show()
	var style:=S.box(Color("#14282cf7"),A.ink(item),2,9)
	style.shadow_size=8
	style.shadow_color=Color(0,0,0,.4)
	add_theme_stylebox_override("panel",style)
	S.image(self,Rect2(12,10,47,47),A.tex(item))
	var heading:=S.label(self,Rect2(67,9,191,29),str(item.get("name","Предмет")),17,A.ink(item))
	heading.clip_text=true
	S.label(self,Rect2(67,35,191,22),"%s · грейд %s"%[A.QUALITY[A.quality(item)],A.grade(item)],12,S.SOFT)
	var y:=66
	S.line(self,Vector2(14,y),246)
	y+=7
	var kind:=str(item.get("kind",""))
	var category:={"equipment":"Снаряжение","consumable":"Расходник","material":"Материал"}
	_line(str(category.get(kind,kind)),y,S.SOFT)
	y+=23
	var req:=int(item.get("requiredLevel",0))
	if req>0:
		_line("Требуется уровень %d"%req,y,S.WHITE if level>=req else Color("#f29983"));y+=24
	var cls:=int(item.get("requiredClass",-1))
	if cls>=0 and cls<3:
		_line("Класс: "+A.CLASSES[cls],y,S.WHITE if job==cls else Color("#f29983"));y+=24
	var stats:Dictionary=item.get("stats",{})
	if not stats.is_empty():
		y+=4
		for key in stats:
			_line("%s  +%s"%[A.display_stat(str(key)),str(stats[key])],y,S.WHITE)
			y+=24
	for affix in item.get("affixes",[]).slice(0,2):
		var txt:=str(affix)
		if affix is Dictionary:txt="%s  +%s"%[A.display_stat(str(affix.get("stat",""))),str(affix.get("value",0))]
		_line(txt,y,Color("#b7d99a"),13);y+=22
	if compare and not equipped.is_empty():
		S.line(self,Vector2(14,y+3),246);y+=10
		_line("СРАВНЕНИЕ · НАДЕТО",y,S.GOLD,12);y+=24
		_line(str(equipped.get("name","")),y,A.ink(equipped),16);y+=29
		var old:Dictionary=_total(equipped)
		var newer:Dictionary=_total(item)
		var keys:Array=newer.keys()
		for key in old:
			if key not in keys:keys.append(key)
		for key in keys:
			var diff:=float(newer.get(key,0))-float(old.get(key,0))
			var c:=Color("#97dca2") if diff>0 else Color("#f49d81") if diff<0 else S.SOFT
			_line("%s  %s%s"%[A.display_stat(str(key)),"+" if diff>0 else "",str(diff).trim_suffix(".0")],y,c)
			y+=23
	elif A.is_gear(item) and compare:
		S.line(self,Vector2(14,y+3),246);y+=10
		_line("Этот слот сейчас пуст.",y,S.SOFT,13);y+=25
	if item.has("weight"):
		_line("Вес: %s"%str(item.weight),y,S.SOFT,13);y+=23
	if item.has("durability"):
		_line("Износ: %s"%str(item.durability),y,S.SOFT,13);y+=23
	size.y=y+18
