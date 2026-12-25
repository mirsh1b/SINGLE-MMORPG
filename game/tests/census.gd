extends SceneTree
const Names=preload("res://scripts/resident_names.gd")
func _initialize():
	var sim:=WorldBridge.new()
	var a:=sim.actors();var names:={};var skills:={}
	if a.size()!=2000*18:quit(1);return
	for i in range(1,2000):
		var n:=Names.label(int(a[i*18]));var level:=int(a[i*18+6])
		if n.is_empty() or names.has(n) or level!=1 or int(a[i*18+11])!=0:quit(1);return
		names[n]=true
		var p:=sim.resident_traits(int(a[i*18]))
		if p.leveling_pace<0 or p.leveling_pace>100 or p.break_percent<3 or p.break_percent>82:quit(1);return
		var values:=[p.reaction,p.positioning,p.rotation,p.resources,p.tactics,p.teamwork,p.persistence]
		if values.min()<0 or values.max()>100 or skills.has(str(values)):quit(1);return
		skills[str(values)]=true
	print("Fresh world: 1999/1999 autonomous residents at level 1 and zero XP, 1999 distinct names and skill profiles.")
	quit()
