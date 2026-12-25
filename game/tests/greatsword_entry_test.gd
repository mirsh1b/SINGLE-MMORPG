extends SceneTree
# Current real entry point + keyboard handler, not a graphical capture.
var errors:=0
func ck(valid:bool,message:String)->bool:
	if not valid:
		push_error(message);errors+=1
	return valid
func _initialize():call_deferred("_test")
func key(s,code:int):
	var e:=InputEventKey.new();e.keycode=code;e.physical_keycode=code;e.pressed=true
	s._unhandled_input(e)
func tick(s,dt:float=.1):
	s.sim.advance(dt,Vector2.ZERO,false)
func player(s)->Vector2:
	var a:PackedFloat32Array=s.sim.actors()
	return Vector2(a[2],a[3])
func _test():
	var s=load("res://scenes/main.tscn").instantiate()
	s.save_folder_override=OS.get_temp_dir().path_join("greatsword-entry-%d-%d"%[OS.get_process_id(),Time.get_ticks_usec()])
	root.add_child(s);await process_frame
	s.set_process(false)
	var gate=s.expedition.gate;gate._show_slots();gate._select(0);gate._pick(3)
	gate.name_input.text="Клинок";gate._submit();gate._enter();s.social.update(0);s._refresh()
	if not ck(s.active and s.sim.actors()[1]==3 and s.sim.player_name()=="Клинок","Actual class gate entry"):quit(1);return
	var items:Dictionary=s.sim.inventory_state()
	var weapon:Dictionary=items.equipped.main_hand
	ck(weapon.requiredClass==3 and weapon.icon=="greatsword" and weapon.instanceId>0,"Real owned two-handed item")
	var skills:Array=s.sim.combat_state().skills
	ck(skills.size()==5 and skills[0].id==401 and skills[4].id==405 and skills[4].unlock_level==25,"Authority provides new class IDs")
	var fresh:=WorldBridge.new()
	ck(fresh.restore_snapshot(s.sim.snapshot()) and fresh.enter_slot(0),"Current actual snapshot reopen")
	ck(fresh.player_name()=="Клинок" and fresh.actors()[1]==3 and fresh.inventory_state().equipped.main_hand.instanceId==weapon.instanceId,"Exact class/item survive save")
	key(s,KEY_Q);tick(s);ck(s.sim.cooldown()>0,"Real class Q technique")
	var seen:={};var selected:=false;var hits:=0
	for attempt in 8:
		var pos:=player(s)
		var near:Array=s.sim.creatures_near(pos,2000)
		near=near.filter(func(x):return x.level<=4 and x.hp>0 and not x.id in seen)
		near.sort_custom(func(a,b):return pos.distance_to(a.pos)<pos.distance_to(b.pos))
		if near.is_empty():break
		var foe:Dictionary=near[0];seen[foe.id]=true
		if not s.sim.travel(foe.pos):continue
		selected=false
		for i in 1500:
			tick(s,.5)
			var choices:Array=s.sim.creatures_near(player(s),8)
			if choices.is_empty():continue
			# The real Tab handler invokes permission- and LOS-gated selection.
			s._refresh();key(s,KEY_TAB);tick(s)
			var target:Dictionary=s.sim.combat_state().get("target",{})
			if target.get("kind")==3 and int(target.get("hp",0))>0:
				selected=true;break
		if not selected:continue
		s._refresh();key(s,KEY_F);tick(s)
		for i in 350:
			var target:Dictionary=s.sim.combat_state().get("target",{})
			if target.is_empty() or int(target.get("hp",0))<=0:break
			if player(s).distance_to(target.pos)<=1.8:break
			tick(s)
		var target:Dictionary=s.sim.combat_state().get("target",{})
		if target.is_empty() or player(s).distance_to(target.pos)>1.8:continue
		s._refresh();key(s,KEY_F);tick(s);tick(s);s._refresh()
		key(s,KEY_1)
		for i in 12:
			tick(s)
			for e:Dictionary in s.sim.combat_state().get("events",[]):
				if e.kind==4 and e.outgoing and e.ability==401 and e.amount>0:hits+=1
			if hits>0:break
		if hits>0:break
	ck(selected and hits>0,"Native 401 outgoing hit from actual game handler")
	print("GREAT SWORD ENTRY: actual class/menu, reloaded item, Q, Tab/F/1, positive native 401 hits=",hits,", failures=",errors)
	quit(0 if errors==0 else 1)
