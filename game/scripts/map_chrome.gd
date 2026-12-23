extends RefCounted
## Screen-space chrome for the cartographic layer. Buttons never move with the
## paper; the corresponding hit rectangles are returned to the input controller.
const INK:=Color("#171c1eea")
const RIM:=Color("#676e66")
const CREAM:=Color("#fff6e3")
const GOLD:=Color("#ffce69")
var styles:Dictionary={}
func _box(p:Control,r:Rect2,bg:Color=INK,rim:Color=RIM,thick:int=2,rad:int=10)->void:
	var key:="%s/%s/%s/%s"%[bg,rim,thick,rad]
	if not styles.has(key):
		var s:=StyleBoxFlat.new()
		s.bg_color=bg;s.border_color=rim;s.set_border_width_all(thick);s.set_corner_radius_all(rad)
		s.shadow_color=Color("#041d2399");s.shadow_size=3;s.shadow_offset=Vector2(0,2)
		styles[key]=s
	p.draw_style_box(styles[key],r)
func _text(p:Control,r:Rect2,text:String,font_size:int,col:Color=CREAM,align:int=HORIZONTAL_ALIGNMENT_CENTER)->void:
	var font:=ThemeDB.fallback_font
	var baseline:=r.position+Vector2(0,(r.size.y-font.get_height(font_size))/2+font.get_ascent(font_size))
	p.draw_string_outline(font,baseline,text,align,r.size.x,font_size,2,Color("#152024"))
	p.draw_string(font,baseline,text,align,r.size.x,font_size,col)
func _r(x:float,y:float,w:float,h:float,k:float)->Rect2:
	return Rect2(x*k,y*k,w*k,h*k)
func paint(p:Control)->Dictionary:
	var k:float=clampf(minf(p.size.x/1672.0,p.size.y/941.0),0.58,1.35)
	var out:Dictionary={}
	var header:=_r(7,8,508,62,k)
	out.world=_r(251,10,114,55,k)
	out.region=_r(368,10,139,55,k)
	if not p.fixed_chrome() or p.regional or p.political:
		_box(p,header,Color("#1a1f20f4"),RIM,2,12)
		_text(p,_r(17,10,211,53,k),"Карта мира",maxi(17,roundi(26*k)))
		p.draw_line(Vector2(232,19)*k,Vector2(232,57)*k,RIM,1.5,true)
		for tab in ["world","region"]:
			var on:bool=not p.political and (tab=="region")==p.regional
			_box(p,out[tab],Color("#684918") if on else Color("#252624"),GOLD if on else RIM,2,8)
			_text(p,out[tab],"Регион" if tab=="region" else "Мир",maxi(14,roundi(23*k)),GOLD if on else CREAM)
	out.politics=_r(519,10,151,55,k)
	_box(p,out.politics,Color("#684918") if p.political else Color("#1a1f20f5"),GOLD if p.political else RIM,2,9)
	_text(p,out.politics,"Политика",maxi(14,roundi(22*k)),GOLD if p.political else CREAM)
	var stat:=Rect2(Vector2(p.size.x-243*k,8*k),Vector2(236,53)*k)
	_box(p,stat,Color("#1a1f20"),RIM,2,18)
	var dot:=stat.position+Vector2(25,25)*k
	p.draw_circle(dot,10*k,Color("#081d19"))
	p.draw_circle(dot,7*k,Color("#3ce56b"))
	_text(p,Rect2(stat.position+Vector2(39*k,0),stat.size-Vector2(46*k,0)),"В мире   %d"%p.online_count,maxi(14,roundi(22*k)))
	var legend:=Rect2(Vector2(8*k,p.size.y-185*k),Vector2(211,171)*k)
	if not p.fixed_chrome():
		_box(p,legend,Color("#191e20f3"),RIM,2,10)
		for j in 4:
			var dy:=legend.position.y+(10+38*j)*k
			p.draw_texture_rect_region(p.Atlas,Rect2(legend.position.x+17*k,dy,41*k,33*k),Rect2(29,766+j*38,41,33))
			var label_r:=Rect2(Vector2(legend.position.x+70*k,dy),Vector2(135,33)*k)
			_text(p,label_r,["Город","Рейд","Босс","Крепость"][j],maxi(12,roundi(19*k)),CREAM,HORIZONTAL_ALIGNMENT_LEFT)
	var planned:=Rect2(Vector2(legend.position.x,legend.position.y-38*k),Vector2(legend.size.x,34*k))
	_box(p,planned,Color("#182625ef"),Color("#746f55"),1,6)
	_text(p,planned,"Метки уровней · план",maxi(11,roundi(16*k)),Color("#cbdcca"))
	var lh:=39*k
	out.close=Rect2(Vector2(9*k,header.end.y+8*k),Vector2(125*k,lh))
	_box(p,out.close,Color("#162426d6"),Color("#53645b"),1,7)
	_text(p,out.close,"M   Закрыть",maxi(11,roundi(16*k)))
	var scale_r:=Rect2(p.size-Vector2(391,73)*k,Vector2(385,63)*k)
	_box(p,scale_r,Color("#172124"),RIM,2,18)
	out.minus=Rect2(scale_r.position+Vector2(8,7)*k,Vector2(46,46)*k)
	out.plus=Rect2(scale_r.end-Vector2(55,55)*k,Vector2(46,46)*k)
	for rect in [out.minus,out.plus]:
		p.draw_circle(rect.get_center(),22*k,Color("#261f17"))
		p.draw_arc(rect.get_center(),21*k,0,TAU,48,GOLD,maxf(1,2*k),true)
		p.draw_line(rect.get_center()-Vector2(9*k,0),rect.get_center()+Vector2(9*k,0),GOLD,maxf(2,3*k),true)
	p.draw_line(out.plus.get_center()-Vector2(0,9*k),out.plus.get_center()+Vector2(0,9*k),GOLD,maxf(2,3*k),true)
	var b:Vector2=scale_r.position+Vector2(71,43)*k
	var length:=202*k
	p.draw_line(b,b+Vector2(length,0),CREAM,2,true)
	for f in [0.0,0.5,1.0]:
		p.draw_line(b+Vector2(f*length,-6*k),b+Vector2(f*length,3*k),CREAM,2,true)
	var middle:Vector2=p.size/2
	var wl:Vector2=p.chart.unproject(p.screen_point(middle-Vector2(length/2,0)))
	var wr:Vector2=p.chart.unproject(p.screen_point(middle+Vector2(length/2,0)))
	var span:=maxi(1,roundi(wl.distance_to(wr)*p.world_scale))
	_text(p,Rect2(b-Vector2(17,35)*k,Vector2(34,30)*k),"0",maxi(10,roundi(16*k)))
	_text(p,Rect2(b+Vector2(15,-37)*k,Vector2(205,32)*k),"%d клеток"%span,maxi(11,roundi(17*k)))
	if p.selected.is_finite():
		var selection:=Rect2(Vector2((p.size.x-446*k)/2,p.size.y-92*k),Vector2(446,78)*k)
		_box(p,selection)
		_text(p,Rect2(selection.position+Vector2(16,6)*k,Vector2(243,31)*k),p.selected_name,maxi(13,roundi(20*k)),CREAM,HORIZONTAL_ALIGNMENT_LEFT)
		var subtitle:String="Пеший маршрут" if p.selected_ok else "Путь недоступен"
		if not p.planned_selection.is_empty():
			var note:Dictionary=p.planned_selection
			var kind:String={"village":"Деревня","dungeon":"Подземелье","boss":"Рейдовый босс"}[note.spec.kind]
			subtitle=kind+"  ·  "+("ур. %d  ·  "%note.level if note.level>0 else "")+"план"
		if p.selected_ok and p.route_cells>0.0:
			subtitle="Пешком · %d кл."%roundi(p.route_cells)
		_text(p,Rect2(selection.position+Vector2(16,37)*k,Vector2(241,29)*k),subtitle,maxi(10,roundi(16*k)),Color("#c6d6c6"),HORIZONTAL_ALIGNMENT_LEFT)
		out.route=Rect2(selection.position+Vector2(249,16)*k,Vector2(132,46)*k)
		_box(p,out.route,Color("#245349") if p.selected_ok else Color("#313537"),Color("#94b5a1") if p.selected_ok else RIM,1,7)
		_text(p,out.route,"План" if not p.planned_selection.is_empty() else "Идти",maxi(13,roundi(20*k)))
		out.clear=Rect2(selection.position+Vector2(393,16)*k,Vector2(40,46)*k)
		_box(p,out.clear,Color("#2b3333"),RIM,1,7)
		_text(p,out.clear,"×",maxi(14,roundi(24*k)))
	elif p.regional:
		var region:=Rect2(Vector2((p.size.x-350*k)/2,82*k),Vector2(350,48)*k)
		_box(p,region,Color("#162426e8"),Color("#676a51"),1,7)
		_text(p,region,p.annotations.region_title(p.chart.unproject(p.screen_point(p.size/2))*p.world_scale),maxi(12,roundi(20*k)),GOLD)
	return out
