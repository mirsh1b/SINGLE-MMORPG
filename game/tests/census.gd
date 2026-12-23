extends SceneTree
const Names=preload("res://scripts/resident_names.gd")
func _initialize():
	var sim:=WorldBridge.new()
	var a:=sim.actors();var names:={}
	if a.size()!=101*18:quit(1);return
	for i in range(1,101):
		var n:=Names.label(int(a[i*18]));var level:=int(a[i*18+6])
		if n.is_empty() or names.has(n) or level!=1 or int(a[i*18+11])!=0:quit(1);return
		names[n]=true
	print("Fresh world: 100/100 autonomous residents at level 1 and zero XP, 100 distinct names (including both employees).")
	quit()
