extends Node2D
## Passive projection of authoritative fixed shapes. No hit tests, damage,
## independent windup timer or target tracking in the view.
const CIRCLE:=1
const CONE:=2
const CORRIDOR:=3
const TILE_PX:=32.0
const EDGE:=Color("#ffb268")
const FILL:=Color("#e85143")
const MAX_VISIBLE:=64
var records:Array[Dictionary]=[]
func _ready()->void:
	z_index=1
func present(rows:Array,now_tick:int,space:int)->void:
	records.clear()
	for raw in rows:
		if not raw is Dictionary:continue
		var d:Dictionary=raw
		var start:=int(d.get("start_tick",0))
		var finish:=int(d.get("finish_tick",0))
		if int(d.get("space",-1))!=space or start>now_tick or finish<=now_tick or start<=0:continue
		var poly:=polygon(d)
		if poly.size()<3:continue
		var progress:=clampf(float(now_tick-start)/float(finish-start),0.0,1.0)
		records.append({"polygon":poly,"progress":progress})
		if records.size()>=MAX_VISIBLE:break
	queue_redraw()
func polygon(d:Dictionary)->PackedVector2Array:
	var out:=PackedVector2Array()
	if not d.get("origin") is Vector2 or not d.get("aim") is Vector2:return out
	var origin:Vector2=d.origin*TILE_PX
	var aim:Vector2=d.aim*TILE_PX
	if not origin.is_finite() or not aim.is_finite():return out
	var reach:=float(d.get("range_centi",0))*.32
	var radius:=float(d.get("radius_centi",0))*.32
	if reach<0 or reach>3200 or radius<0 or radius>3200:return out
	var shape:=int(d.get("shape",0))
	if shape==CIRCLE and radius>0:
		for i in 48:out.append(aim+Vector2.RIGHT.rotated(TAU*float(i)/48)*radius)
		return out
	if reach<=0 or origin.distance_squared_to(aim)<.001:return out
	var direction:Vector2=(aim-origin).normalized()
	if shape==CONE:
		var slope:=float(d.get("slope_bp",0))*.0001
		if slope<=0 or slope>10:return out
		var angle:=atan(slope)
		out.append(origin)
		for i in 33:out.append(origin+direction.rotated(-angle+2*angle*float(i)/32)*reach)
	elif shape==CORRIDOR and radius>0:
		var flank:=Vector2(-direction.y,direction.x)*radius
		var end:=origin+direction*reach
		out=PackedVector2Array([origin+flank,end+flank,end-flank,origin-flank])
	return out
func _draw()->void:
	for d:Dictionary in records:
		var poly:PackedVector2Array=d.polygon
		var progress:float=d.progress
		draw_colored_polygon(poly,Color(FILL,lerpf(.18,.38,progress)))
		var closed:=poly.duplicate();closed.append(poly[0])
		draw_polyline(closed,Color(EDGE,lerpf(.65,1.0,progress)),2.0,true)
