extends Node2D
## Presentation only — native events, no actor per particle, no mutation.
const CAST:=2
const CANCEL:=3
const HIT:=4
const HEAL:=5
const STATUS:=6
const THREAT:=7
const DEATH:=8
const MAX_EFFECTS:=64
const COLORS:={101:"#f5bb72",102:"#8ad6ff",103:"#eac16e",104:"#ffa457",105:"#91c9ef",
	201:"#a3f4ea",202:"#a7e489",203:"#f5ca75",204:"#ffb35a",205:"#b7e5a0",
	301:"#ff953e",302:"#91defa",303:"#d8f8a5",304:"#b4eaff",305:"#f1ecc1",
	401:"#ffcf9c",402:"#ed8c92",403:"#e8b279",404:"#ff9a76",405:"#e8dac7"}
var records:Array[Dictionary]=[]
var receipt:=0
var last_tick:=-1
var last_space:=-1
func _ready()->void:
	z_index=2
	texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
func clear()->void:
	records.clear();receipt=0;last_tick=-1;last_space=-1;queue_redraw()
func _valid(e:Dictionary)->bool:
	return int(e.get("id",0))>0 and e.get("source_pos") is Vector2 and e.get("target_pos") is Vector2 and e.source_pos.is_finite() and e.target_pos.is_finite()
func _source_key(e:Dictionary)->String:
	var id:=int(e.get("source_id",0))
	if id>0:return "%d:%d:%d"%[int(e.get("source_kind",0)),id,int(e.get("source_life",0))]
	return "%d:%s"%[int(e.get("source_kind",0)),str(e.get("source_pos",Vector2.ZERO))]
func _cast_key(e:Dictionary)->String:
	return _source_key(e)+":"+str(int(e.get("serial",e.get("ability",0))))
func _cancel_cast(e:Dictionary)->void:
	var key:=_cast_key(e)
	for i in range(records.size()-1,-1,-1):
		if records[i].kind==CAST and records[i].cast_key==key:records.remove_at(i)
func present(events:Array,now_tick:int=-1,space:int=-1)->void:
	if (space!=-1 and last_space!=-1 and space!=last_space) or (now_tick!=-1 and last_tick!=-1 and now_tick<last_tick):clear()
	last_tick=now_tick;last_space=space
	for raw in events:
		if not raw is Dictionary:continue
		var e:Dictionary=raw
		if not _valid(e):continue
		var id:=int(e.id)
		if id<=receipt:continue
		receipt=id
		var k:=int(e.get("kind",-1))
		if k not in [CAST,CANCEL,HIT,HEAL,STATUS,THREAT,DEATH]:continue
		if space>=0 and int(e.get("space",space))!=space:continue
		if k!=CAST:_cancel_cast(e)
		if k==CANCEL:continue
		var age:=maxf(0.0,float(now_tick-int(e.get("tick",now_tick)))*.1) if now_tick>=0 else 0.0
		var a:=int(e.get("ability",0));var j:=int(e.get("source_job",255))
		var duration:=_duration(k,a,j,maxi(0,int(e.get("cast_ticks",0))))
		if duration<=0 or age>=duration:continue
		if records.size()>=MAX_EFFECTS:records.pop_front()
		records.append({"id":id,"kind":k,"ability":a,"job":j,"src":Vector2(e.source_pos)*32.0,"dst":Vector2(e.target_pos)*32.0,
			"source_kind":int(e.get("source_kind",0)),"source_id":int(e.get("source_id",0)),"source_life":int(e.get("source_life",0)),
			"cast_key":_cast_key(e),"effect":int(e.get("effect",0)),"amount":int(e.get("amount",0)),"age":age,"duration":duration})
	queue_redraw()
func _duration(k:int,a:int,job:int,cast_ticks:int)->float:
	match k:
		CAST:return float(cast_ticks)*.1
		HIT:return .34 if a in [101,104] or (a==0 and job in [0,3,255]) else .42
		HEAL:return .55
		STATUS:return .66 if a in [102,105,205,302,304,305] else .44
		THREAT:return .52
		DEATH:return .40
	return 0.0
func _process(delta:float)->void:
	if records.is_empty():return
	for i in range(records.size()-1,-1,-1):
		records[i].age+=maxf(delta,0)
		if records[i].age>=records[i].duration:records.remove_at(i)
	queue_redraw()
func animated_count()->int:return records.size()
func _direction(r:Dictionary)->Vector2:
	var v:Vector2=r.dst-r.src
	return Vector2.RIGHT if v.length_squared()<.01 else v.normalized()
func _c(a:int,job:int)->Color:
	if COLORS.has(a):return Color(COLORS[a])
	return Color("#f8ce90" if job in [0,3,255] else ("#9de9df" if job==1 else "#ddafff"))
func _f(c:Color,alpha:float)->Color:return Color(c.r,c.g,c.b,clampf(alpha,0,1))
func _spark(at:Vector2,c:Color,r:float)->void:
	draw_line(at-Vector2(r,0),at+Vector2(r,0),c,2)
	draw_line(at-Vector2(0,r),at+Vector2(0,r),c,2)
	draw_rect(Rect2(at-Vector2.ONE,Vector2(2,2)),_f(Color.WHITE,c.a))
func _ring(at:Vector2,radius:float,c:Color,width:float=2.0)->void:
	var a:=PackedVector2Array()
	for i in 25:
		var theta:=TAU*float(i)/24
		a.append(at+Vector2(cos(theta)*radius,sin(theta)*radius*.48))
	draw_polyline(a,c,width,false)
func _rays(at:Vector2,c:Color,t:float,n:int=8,r:float=18.0)->void:
	for i in n:
		var theta:=TAU*i/n
		var v:=Vector2(cos(theta),sin(theta)*.79)
		var dist:=r*(.45+t)
		draw_line(at+v*dist,at+v*(dist+4+5*(1-t)),c,2,false)
		draw_rect(Rect2(at+v*(dist+8),Vector2(2,2)),c)
func _arc(at:Vector2,direction:Vector2,r:float,t:float,c:Color,sweep:float=1.6)->void:
	var angle:=direction.angle()-sweep*(1.0-t)
	var a:=PackedVector2Array()
	for i in 13:a.append(at+Vector2.RIGHT.rotated(angle+float(i)/12*sweep)*r)
	draw_polyline(a,_f(c,c.a*.35),7,false)
	draw_polyline(a,c,3,false)
	draw_polyline(a,_f(Color("#fff8cf"),c.a*.85),1,false)
func _arrow(start:Vector2,end:Vector2,c:Color,t:float,thorn:=false)->void:
	var v:Vector2=(end-start).normalized()
	if v.is_zero_approx():v=Vector2.RIGHT
	var side:=Vector2(-v.y,v.x)
	# Hit already resolved by native. Immediate impact, fading projectile streak.
	var a:=start.lerp(end,clampf(t*.9,0,1))
	draw_line(a,end,_f(c,c.a*.32),5,false);draw_line(a,end,c,2,false)
	var tip:=end-v*(5+8*t)
	draw_colored_polygon(PackedVector2Array([tip,tip-v*13+side*4,tip-v*10,tip-v*13-side*4]),c)
	draw_line(tip-v*13,tip-v*31,_f(Color("#f4dfb1"),c.a),2)
	if thorn:
		for i in 4:
			var p:=start.lerp(end,float(i+1)/5)
			draw_line(p-side*6,p+side*5+v*4,c,2)
			draw_colored_polygon(PackedVector2Array([p,p+v*8+side*8,p+v*5+side*2]),c)
func _fire(start:Vector2,end:Vector2,t:float,c:Color)->void:
	var v:=_direction({"src":start,"dst":end});var side:=Vector2(-v.y,v.x)
	draw_colored_polygon(PackedVector2Array([start.lerp(end,t*.6),end-v*24+side*12,end+side*8,end+v*7,end-side*8,end-v*24-side*12]),_f(Color("#e25a27"),c.a*.58))
	draw_line(start.lerp(end,t*.85),end,c,5)
	draw_circle(end,12*(1-t)+3,c);draw_circle(end,6*(1-t)+2,_f(Color("#fff2ac"),c.a));_rays(end,c,t,7,10)
func _shield(at:Vector2,c:Color,t:float,crystal:bool)->void:
	var r:=16+8*t
	var q:=PackedVector2Array([at+Vector2(0,-r),at+Vector2(r,-r*.55),at+Vector2(r*.9,r*.3),at+Vector2(0,r),at+Vector2(-r*.9,r*.3),at+Vector2(-r,-r*.55),at+Vector2(0,-r)])
	draw_colored_polygon(q,_f(c,c.a*.17));draw_polyline(q,c,3,false)
	if crystal:
		draw_line(q[0],q[3],_f(c,c.a*.72),1);draw_line(q[1],q[5],_f(c,c.a*.72),1)
	_spark(q[0],c,3)
func _cast(r:Dictionary,t:float,c:Color)->void:
	var a:int=r.ability;var mid:Vector2=r.src-Vector2(0,23)
	var v:=_direction(r);var hand:=mid+v*(10+6*t);var side:=Vector2(-v.y,v.x)
	var alpha:=.55+.45*t;c=_f(c,alpha)
	if a==104:
		_shield(hand+v*t*5,c,t,false)
		_arc(hand,v,10+5*t,t,c,.9)
	elif a in [101,401,402,403,404,405] or (a==0 and r.job in [0,3,255]):
		_arc(mid,v,13+7*t,t,c,1.3)
		var wv:=v.rotated(-1.7+.9*t)
		var blade:=26 if r.job==3 else 17
		draw_line(hand,hand+wv*blade,_f(Color("#283345"),alpha),5)
		draw_line(hand,hand+wv*(blade+1),c,3)
		draw_line(hand-wv*2-side*4,hand-wv*2+side*4,_f(Color("#e8bf79"),alpha),2)
	elif a in [201,202,203,204] or (a==0 and r.job==1):
		var aim:=v*(5+11*t)
		draw_arc(hand+aim,10,v.angle()-1.6,v.angle()+1.6,12,_f(Color("#ddb47a"),alpha),3,false)
		draw_line(hand+aim+side*10,hand+aim-v*(6+5*t),c,1);draw_line(hand+aim-v*(6+5*t),hand+aim-side*10,c,1)
		draw_line(mid+v*5,mid+v*(19+8*t),c,2)
		if a==202:
			for j in 3:
				var p:=mid+v*(8+j*4)
				draw_line(p-side*3,p+side*3+v*3,c,2)
		elif a==203:
			_ring(hand+aim,7+2*t,c,1)
		elif a==204:
			_spark(mid+v*(19+8*t),c,3+3*t)
	elif a==103:
		_ring(r.src,9+t*16,c);_ring(r.src,6+t*7,_f(c,.44))
	elif a==302:
		_shield(hand,c,t,true);_ring(r.src,10+t*10,_f(c,.55),2)
	elif a==303:
		_ring(r.src,12+t*8,_f(c,.6),2)
		var points:=PackedVector2Array()
		for j in 13:
			var f:=float(j)/12
			points.append(mid.lerp(hand+Vector2(0,-14),f)+side*sin(f*TAU+t*TAU)*5)
		draw_polyline(points,c,2);_spark(hand+Vector2(0,-14),c,4+3*t)
	elif a==305:
		_ring(r.src,9+t*16,c);_ring(hand,5+t*9,_f(c,.6));_spark(hand,c,4+3*t)
	elif a==304:
		_ring(r.src,11+t*10,_f(c,.5),1)
		for j in 3:
			var p:=hand+side*float(j-1)*7
			draw_colored_polygon(PackedVector2Array([p+Vector2(0,-7-5*t),p+Vector2(4,0),p+Vector2(0,4),p+Vector2(-4,0)]),c)
	else:
		_ring(r.src,10+t*11,_f(c,.6),2);draw_circle(hand,4+4*t,_f(c,.7));_spark(hand,_f(Color("#fff7db"),.9),4+t*3)
		for j in 3:
			var theta:=float(j)*TAU/3+t*TAU
			_spark(hand+Vector2.RIGHT.rotated(theta)*(9+4*t),c,2)
func _impact(r:Dictionary,t:float,c:Color)->void:
	var a:int=r.ability;var k:int=r.kind
	var src:Vector2=r.src-Vector2(0,24);var dst:Vector2=r.dst-Vector2(0,23)
	var dir:=_direction(r);var feet:Vector2=r.dst
	if k==DEATH:
		_ring(feet,12+18*t,_f(Color("#ddd2b0"),c.a),2);return
	if k==HEAL:
		var points:=PackedVector2Array()
		for j in 13:
			var f:=float(j)/12
			points.append(src.lerp(dst,f)+Vector2(0,sin(f*TAU+t*TAU)*7*sin(f*PI)))
		draw_polyline(points,_f(c,c.a*.4),5);draw_polyline(points,c,2);_ring(feet,10+12*t,c);_rays(dst,c,t,5,11);return
	if k==THREAT or a==103:
		_ring(feet,10+26*t,c);_ring(r.src,15+24*t,_f(c,c.a*.65),2);return
	if k==STATUS:
		match a:
			102:_shield(dst,c,t,false);_ring(feet,16+6*t,_f(c,c.a*.55))
			105:_shield(dst,c,t,false);_ring(feet,12+11*t,c);draw_line(src,dst,_f(c,.5),2)
			205:
				_ring(feet,10+12*t,c)
				for j in 3:
					draw_line(dst+Vector2(-14+j*6,8),dst+Vector2(-22+j*6,-5),c,2)
			305:_rays(dst,c,t,8,16);_ring(feet,10+16*t,_f(c,.8));_spark(dst,c,6)
			402:_rays(dst,c,t,5,8)
			403:_ring(feet,12+7*t,c);_spark(dst,c,5)
			405:_spark(dst,c,8*(1-t)+2)
			302:_shield(dst,c,t,true);_ring(feet,12+10*t,_f(c,c.a*.6))
			202:_ring(feet,11+3*t,c);_rays(feet,c,t,6,9)
			203:_ring(feet,17+3*t,c);draw_circle(dst,7,c,false,2);_spark(dst,c,3)
			204,104:_spark(dst+Vector2(0,-13),c,10*(1-t)+2)
			304:
				for i in 5:
					var v:=Vector2.RIGHT.rotated(TAU*i/5)
					var p:=feet+v*14
					draw_colored_polygon(PackedVector2Array([p+Vector2(0,-15),p+Vector2(4,0),p+Vector2(0,4),p+Vector2(-4,0)]),c)
				_ring(feet,15,c,2)
			_:_ring(feet,12+8*t,c)
		return
	if r.amount<=0:
		_shield(dst,_f(Color("#c8e1de"),c.a),t,false);return
	match a:
		101:_arc(src,dir,27,t,c,2.1);_rays(dst,c,t,6,11)
		401:_arc(src,dir,37,t,c,2.5);_rays(dst,c,t,8,14)
		402:_arc(src,dir,30,t,c,1.8);_rays(dst,c,t,5,9)
		403:_arc(dst,dir,24,t,c,2.2);_spark(dst,c,7)
		404:_arc(src,dir,39,t,c,2.7);_rays(dst,c,t,10,16)
		405:_arc(src,dir,25,t,c,1.0);_spark(dst,c,8*(1-t)+2)
		104:_shield(src+dir*11,c,t,false);_arc(dst,dir,18,t,c,1.0);_rays(dst,c,t,9,10)
		201:_arrow(src,dst,c,t);_spark(dst,c,7*(1-t)+2)
		202:_arrow(src,dst,c,t,true);_ring(feet,12+8*t,c)
		204:_arrow(src,dst,c,t);_rays(dst,c,t,7,14)
		301:_fire(src,dst,t,c)
		304:_arrow(src,dst,c,t);_rays(feet,c,t,9,15)
		0:
			if r.job==1:_arrow(src,dst,c,t)
			elif r.job==2:_fire(src,dst,t,c)
			else:_arc(src,dir,21,t,c,1.6)
			_spark(dst,c,4+3*(1-t))
		_:_spark(dst,c,6+3*(1-t))
func _draw()->void:
	for r:Dictionary in records:
		var t:=clampf(float(r.age)/float(r.duration),0,1);var c:=_c(r.ability,r.job)
		# Triangulate in source-local pixels. Very large world coordinates destroy
		# precision in the triangulator for small arrowheads at the distant arena.
		draw_set_transform(r.src)
		var local:=r.duplicate()
		local.src=Vector2.ZERO;local.dst=Vector2(r.dst)-Vector2(r.src)
		if r.kind==CAST:_cast(local,t,c)
		else:_impact(local,t,_f(c,1-t))
	draw_set_transform(Vector2.ZERO)
## Optional source sprite adapter. Pure visual motion, no physics transform.
func pose_for(kind:int,id:int,life:int=0)->Dictionary:
	for i in range(records.size()-1,-1,-1):
		var r:Dictionary=records[i]
		if r.source_kind!=kind or r.source_id!=id or (life>0 and r.source_life!=life):continue
		var t:=clampf(float(r.age)/float(r.duration),0,1);var v:=_direction(r)
		if r.kind==CAST:
			var lift:=sin(t*PI)*3.0
			return {"offset":-v*lift,"rotation":-v.x*lift*.018,"scale":Vector2(1.0,1.0+lift*.012)}
		if r.kind==HIT and r.amount>0:
			var impulse:=sin(t*PI)*4.0
			if r.ability in [101,104,401,402,403,404,405] or (r.ability==0 and r.job in [0,3,255]):return {"offset":v*impulse,"rotation":v.x*impulse*.018,"scale":Vector2.ONE}
			return {"offset":-v*impulse*.45,"rotation":-v.x*impulse*.009,"scale":Vector2.ONE}
	return {"offset":Vector2.ZERO,"rotation":0.0,"scale":Vector2.ONE}
