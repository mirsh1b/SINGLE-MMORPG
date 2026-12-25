extends Node2D
## Thin, tick-driven rendering of native active casts only. No per-creature
## nodes, client damage, guessed radii, countdown timers or fabricated targets.
const MAX_WARNINGS:=16
const PIXELS_PER_CENTI:=.32
const COLORS:={1:Color("#e9b65c"),2:Color("#f08e48"),3:Color("#ef5c50")}
var warnings:Array[Dictionary]=[]
var tick:int=0

func _ready()->void:
	z_index=2

func clear()->void:
	if warnings.is_empty():return
	warnings.clear()
	queue_redraw()

func present(active:Array,now_tick:int,space:int)->void:
	var next:Array[Dictionary]=[]
	var seen:Dictionary={}
	for raw in active:
		if not raw is Dictionary:continue
		var e:Dictionary=raw
		var id:=int(e.get("source_id",0))
		var life:=int(e.get("source_life",0))
		var phase:=int(e.get("phase",0))
		var finish:=int(e.get("finish_tick",0))
		var duration:=int(e.get("cast_ticks",0))
		var radius:=int(e.get("radius_centi",0))
		var label:=str(e.get("name",""))
		var pos=e.get("pos")
		if id<=0 or life<=0 or not COLORS.has(phase) or int(e.get("space",-1))!=space:continue
		if not pos is Vector2 or not pos.is_finite() or radius<=0 or radius>100000:continue
		if finish<=now_tick or duration<=0 or finish-now_tick>duration or label.is_empty():continue
		var key:=Vector2i(id,life)
		if seen.has(key):continue
		seen[key]=true
		next.append({"center":Vector2(pos)*32.0,"radius":float(radius)*PIXELS_PER_CENTI,
			"phase":phase,"finish":finish,"duration":duration,"name":label})
		if next.size()>=MAX_WARNINGS:break
	tick=now_tick
	warnings=next
	queue_redraw()

func active_count()->int:return warnings.size()

func _draw()->void:
	for w in warnings:
		var center:Vector2=w.center
		var radius:float=w.radius
		var left:int=w.finish-tick
		var progress:=clampf(1.0-float(left)/float(w.duration),0.0,1.0)
		var c:Color=COLORS[w.phase]
		draw_circle(center,radius,Color(c.r,c.g,c.b,.12+.18*progress))
		draw_arc(center,radius,0.0,TAU,72,Color(c.r,c.g,c.b,.92),3.0,true)
		draw_arc(center,maxf(0.0,radius-4.0),-PI*.5,-PI*.5+TAU*progress,72,Color("#fff6c9"),2.0,true)
		var text:="%s · %.1f с"%[str(w.name),float(left)*.1]
		var font:=ThemeDB.fallback_font
		var size:=15
		var width:=font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,size).x
		var at:=center+Vector2(-width*.5,-radius-10.0)
		draw_rect(Rect2(at+Vector2(-5,-16),Vector2(width+10,23)),Color("#291b16dd"))
		draw_string(font,at,text,HORIZONTAL_ALIGNMENT_LEFT,-1,size,c)
