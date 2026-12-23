extends RefCounted
const Data=preload("res://scripts/map_notes_data.gd")
const GOLD:=Color("#e6bc7e")
const CREAM:=Color("#fff3d4")
const SUB:=Color("#bdcec0")
var info:Callable
var zones:Array=[]
var points:Array=[]
var disputed_cells:Array[PackedVector2Array]=[]
var styles:Dictionary={}
var hot_regions:Array=[]
var pane:Control

func setup(p:Control,query:Callable)->void:
	pane=p;info=query
	zones.clear();points.clear();disputed_cells.clear()
	if not info.is_valid():return
	for spec in Data.ZONE_LABELS:
		var result:Dictionary=info.call(spec.macro*p.world_scale)
		zones.append({"spec":spec,"rule":result})
	for spec in Data.POI:
		var macro:Vector2=p.chart.unproject(spec.at)
		if not macro.is_finite():continue
		var fine:Vector2=macro*p.world_scale
		var rule:Dictionary=info.call(fine)
		var lo:int=rule.get("min_level",0)
		var hi:int=rule.get("max_level",0)
		var level:=roundi(lerpf(lo,hi,spec.fraction))
		points.append({"spec":spec,"position":fine,"rule":rule,"level":level if hi>0 else spec.get("proposed_level",0)})

func _style(bg:Color,rim:Color,radius:int=5)->StyleBoxFlat:
	var key:="%s/%s/%d"%[bg,rim,radius]
	if not styles.has(key):
		var s:=StyleBoxFlat.new();s.bg_color=bg;s.border_color=rim;s.set_corner_radius_all(radius)
		s.set_border_width_all(1);s.shadow_color=Color("#111b1da8");s.shadow_size=2;s.shadow_offset=Vector2(0,1)
		styles[key]=s
	return styles[key]

func _tag(text:String,at:Vector2,ink:Color,font_px:int=12,small:=false)->Rect2:
	var font:=ThemeDB.fallback_font
	var width:=font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,font_px).x+(12 if small else 18)
	var h:=font.get_height(font_px)+5
	var centered:=at-Vector2(width/2,h/2)
	# Keep label edges readable in a cropped regional view.
	centered.x=clampf(centered.x,6,pane.size.x-width-6)
	centered.y=clampf(centered.y,6,pane.size.y-h-6)
	var rect:=Rect2(centered,Vector2(width,h))
	pane.draw_style_box(_style(Color("#142725ed"),ink.darkened(.28)),rect)
	var baseline:=rect.position+Vector2(0,(h-font.get_height(font_px))/2+font.get_ascent(font_px))
	pane.draw_string(font,baseline,text,HORIZONTAL_ALIGNMENT_CENTER,width,font_px,ink)
	return rect

func rule_for(fine:Vector2)->Dictionary:
	return info.call(fine) if info.is_valid() and fine.is_finite() else {}

func range_text(rule:Dictionary)->String:
	var hi:int=rule.get("max_level",0)
	return "%d–%d ур."%[rule.min_level,hi] if hi>0 else ""

func region_title(fine:Vector2)->String:
	var rule:=rule_for(fine)
	var name:String=rule.get("name","Обзор региона")
	var levels:=range_text(rule)
	return name+(" · "+levels if not levels.is_empty() else "")

func draw_normal(detailed:bool)->void:
	hot_regions.clear()
	for z in zones:
		var r:Dictionary=z.rule;var spec:Dictionary=z.spec
		var label:=range_text(r)
		if label.is_empty():continue
		# A zone heading stays compact even at world scale; geographic labels
		# already printed on atlas remain untouched.
		if not spec.name.is_empty():label=spec.name+" · "+label
		var p:Vector2=pane.sheet_point(spec.at)
		if not Rect2(Vector2(8,70),pane.size-Vector2(16,115)).has_point(p):continue
		_tag(label,p,Color(spec.color),15 if detailed else 12,not detailed)
	for poi in points:
		var spec:Dictionary=poi.spec
		var p:Vector2=pane.sheet_point(spec.at)
		if not Rect2(Vector2(8,65),pane.size-Vector2(16,115)).has_point(p):continue
		if detailed and p.y>pane.size.y-185 and (p.x<176 or p.x>pane.size.x-290):continue
		var kind:String=spec.kind
		if kind=="village" and not detailed:continue
		var level:int=poi.level
		var hue:=Color("#c8d6a4") if kind=="village" else Color("#d0b1f8") if kind=="dungeon" else Color("#ffb999")
		var text: String
		if detailed:
			text=spec.name+("  ·  "+str(level) if level>0 and kind!="village" else "")
		else:
			if level<=0:continue
			text=str(level)
		# Dashed/planned icon label uses existing atlas icon; no live monster
		# or building is instantiated by a label. Shift only labels, not POI.
		if spec.name=="Страж Проклятых земель":
			pane.draw_circle(p,6,Color("#1a292b"));pane.draw_arc(p,5,0,TAU,20,hue,2,true)
		var at:=p+Vector2(0,26 if detailed else -19)
		var rect:=_tag(text,at,hue,12 if detailed else 13,true)
		hot_regions.append({"rect":rect.grow(3),"poi":poi.duplicate(true)})
		hot_regions.append({"rect":Rect2(p-Vector2(12,12),Vector2(24,24)),"poi":poi.duplicate(true)})

func planned_at(at:Vector2)->Dictionary:
	for i in range(hot_regions.size()-1,-1,-1):
		if hot_regions[i].rect.has_point(at):return hot_regions[i].poi
	return {}

func _cache_disputes()->void:
	if not disputed_cells.is_empty() or not info.is_valid():return
	# Existing C++ progression has a disputed flag. Cache the exact flagged
	# cells once, not the result of a fictitious guild simulation.
	for y in range(84,108):
		for x in range(130,192):
			var q:Dictionary=info.call((Vector2(x,y)+Vector2(.5,.5))*pane.world_scale)
			if not q.get("disputed",false):continue
			var poly:=PackedVector2Array()
			for offset in [Vector2.ZERO,Vector2.RIGHT,Vector2.ONE,Vector2.DOWN]:
				poly.append(pane.chart.project(Vector2(x,y)+offset))
			disputed_cells.append(poly)

func draw_political()->void:
	hot_regions.clear()
	pane.draw_rect(Rect2(Vector2.ZERO,pane.size),Color("#142d3465"))
	_cache_disputes()
	for cell in disputed_cells:
		var screen:=PackedVector2Array()
		for q in cell:screen.append(pane.sheet_point(q))
		pane.draw_colored_polygon(screen,Color("#dca04651"))
	var at:Vector2=pane.size*.5+Vector2(0,-95)
	_tag("Спорные территории  ·  будущие войны",at,Color("#f8ce81"),16)
	_tag("Владения гильдий пока не созданы",pane.size*.5+Vector2(0,-57),CREAM,15)
