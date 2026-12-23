extends SceneTree
# Drive a genuine character to a real den; rendering must not create simulation members.
func _initialize()->void:
	call_deferred("_run")
func fail(reason:String)->void:
	push_error(reason)
	quit(1)
func _run()->void:
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	sc.hud._choose(0)
	var goal:=Vector2(772.5,724.5)
	var before:Array=sc.sim.creatures_near(goal,8)
	if before.size()!=3:fail("Expected three actual wolves");return
	if not sc.sim.travel(goal):fail("Den not reachable");return
	for step in 2500:
		sc.sim.advance(.5,Vector2.ZERO,false)
		var a:PackedFloat32Array=sc.sim.actors()
		if Vector2(a[2],a[3]).distance_to(goal)<.25:break
	var data:PackedFloat32Array=sc.sim.actors()
	if Vector2(data[2],data[3]).distance_to(goal)>=.25:fail("Did not arrive");return
	sc._refresh()
	var seen:={}
	for r:Dictionary in sc.sim.creatures_near(goal,8):
		var id:int=r.id
		if not sc.view.foes.has(id) or r.key!="west.grey_wolf" or seen.has(id):fail("Mismatch between native ID and drawable");return
		seen[id]=r.pos
	if seen.size()!=3 or data.size()!=162:fail("Creature/player separation failed");return
	for k in 50:sc.sim.advance(.5,Vector2.ZERO,false)
	sc._refresh()
	var changed:=0
	for r:Dictionary in sc.sim.creatures_near(goal,8):
		if seen.has(r.id) and Vector2(r.pos).distance_to(seen[r.id])>.005:changed+=1
	if changed==0:fail("No physical movement after 25 seconds");return
	print("ENGINE CREATURE PASS: 3 stable wolves drawn in a reachable camp, movement, 9 playerlike actors")
	quit()
