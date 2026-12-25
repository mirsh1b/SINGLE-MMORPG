extends SceneTree
# Optionally pass a real pre-upgrade snapshot path (not a user directory).
var errors:=0
func ck(valid:bool,what:String):
	if not valid:push_error(what);errors+=1
func _initialize():call_deferred("_test")
func _test():
	var a:=WorldBridge.new()
	var old:Dictionary={}
	for p:String in OS.get_cmdline_user_args():
		if p.ends_with(".json"):
			var f:=FileAccess.open(p,FileAccess.READ)
			if f:old=JSON.parse_string(f.get_as_text())
	if not old.is_empty():
		ck(a.restore_snapshot(old),"Preserve old 100-resident marketplace save")
		ck(a.character_slots()[0].name=="Старожил" and a.character_slots()[1].name=="Лис","Keep two true profiles")
		ck(a.enter_slot(0) and a.ticks()==200,"Old clock and active profile")
	else:
		ck(a.create_slot(0,"Странник",1) and a.enter_slot(0),"Fresh realm")
	var people:=a.actors()
	ck(people.size()==2000*18 and a.landmarks().size()==21,"Exact world population and 6 new villages")
	if old.is_empty():
		for i in range(18,people.size(),18):
			ck(people[i+6]==1 and people[i+11]==0,"Every resident starts level 1 / 0 XP")
	var rows:Dictionary=a.snapshot();ck(rows.version==8 and rows.world.begins_with("SINGLE_SHARED 4\n"),"New schema")
	ck(rows.world.contains("\nFOES 633\n"),"Real physical camps")
	var b:=WorldBridge.new();ck(b.restore_snapshot(rows) and b.enter_slot(0),"New exact 1999+633 checkpoint restores")
	ck(b.ticks()==a.ticks() and b.player_name()==a.player_name() and b.actors()==a.actors(),"Positions, inventory caps and actor states persist")
	for id in range(2,2001):
		ck(a.resident_traits(id)==b.resident_traits(id),"Identity and skills survive restore")
	print("PRODUCTION CATALOGUE: actors=",people.size()/18," creatures=633 sites=",a.landmarks().size()," legacy=",not old.is_empty()," errors=",errors)
	quit(1 if errors else 0)
