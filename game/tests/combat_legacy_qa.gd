extends SceneTree
## Cross-build compatibility. Write this synthetic fixture ONLY using the
## unmodified v0.1.0-era baseline before changing class IDs/snapshot schema.
## Then verify the SAME immutable file with the candidate native extension.
## No live user profiles involved; an existing fixture is never overwritten.
const NAMES: Array[String] = ["Клинок", "Лис", "Искра"]
func _initialize(): call_deferred("_run")
func fail(what: String):
	push_error(what); quit(1)
func profile(w: WorldBridge) -> Dictionary:
	var info: Dictionary = w.inventory_state()
	var a: PackedFloat32Array = w.actors()
	var rows: Array = []
	var bag: Array = info.get("bag", [])
	var equipped: Dictionary = info.get("equipped", {})
	for item in bag + equipped.values():
		if item is Dictionary:
			rows.append([int(item.instanceId), int(item.definitionId), int(item.qty)])
	rows.sort_custom(func(x, y): return int(x[0]) < int(y[0]))
	return {"job": int(a[1]), "level": int(a[6]), "xp": int(a[11]), "gold": int(a[13]),
		"pos": [a[2], a[3]], "name": w.player_name(), "items": rows}
func same(old: Dictionary, now: Dictionary) -> bool:
	for field in ["job", "level", "xp", "gold"]:
		if int(old[field]) != int(now[field]): return false
	if old.name != now.name or not is_equal_approx(float(old.pos[0]), float(now.pos[0])) or not is_equal_approx(float(old.pos[1]), float(now.pos[1])): return false
	if old.items.size() != now.items.size(): return false
	for i in old.items.size():
		for j in 3:
			if int(old.items[i][j]) != int(now.items[i][j]): return false
	return true
func _run():
	var write_path: String = ""
	var read_path: String = ""
	var require_fourth: bool = false
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--legacy-write="): write_path = arg.trim_prefix("--legacy-write=")
		if arg.begins_with("--legacy-check="): read_path = arg.trim_prefix("--legacy-check=")
		if arg == "--require-fourth": require_fourth = true
	if not write_path.is_empty():
		if not write_path.is_absolute_path() or FileAccess.file_exists(write_path) or not read_path.is_empty():
			fail("Need a new absolute QA fixture path"); return
		var w := WorldBridge.new()
		for job in 3:
			if not w.create_slot(job, NAMES[job], job): fail("Cannot create old class profile"); return
		var profiles: Array = []
		for job in 3:
			if not w.enter_slot(job): fail("Cannot enter old class"); return
			for tick in 15 + job * 5: w.advance(.1, Vector2.RIGHT if tick < 5 else Vector2.ZERO, false)
			profiles.append(profile(w))
			if not w.leave_slot(): fail("Cannot leave old class safely"); return
		var data: Dictionary = w.snapshot()
		if int(data.get("version", 0)) != 8: fail("Expected pre-change snapshot v8"); return
		var f := FileAccess.open(write_path, FileAccess.WRITE)
		if not f: fail("Cannot save synthetic fixture"); return
		f.store_string(JSON.stringify({"snapshot": data, "profiles": profiles, "tick": w.ticks()})); f.close()
		print("BASELINE fixture wrote three actual legacy jobs, tick ", w.ticks()); quit(0); return
	if read_path.is_empty() or not read_path.is_absolute_path(): fail("Missing absolute fixture file"); return
	var f := FileAccess.open(read_path, FileAccess.READ)
	if not f: fail("Cannot open baseline fixture"); return
	var raw: Variant = JSON.parse_string(f.get_as_text()); f.close()
	if not raw is Dictionary: fail("Malformed fixture"); return
	var w := WorldBridge.new()
	if not w.restore_snapshot(raw.snapshot): fail("Candidate rejected actual v8 baseline fixture"); return
	if w.ticks() != int(raw.tick): fail("Legacy shared clock changed"); return
	if w.actors().size() != 2000 * 18 or w.landmarks().size() != 21: fail("Old world lost population or terrain"); return
	for job in 3:
		if not w.enter_slot(job) or not same(raw.profiles[job], profile(w)):
			fail("Legacy slot data changed for job %d" % job); return
		var skills: Array = w.combat_state().get("skills", [])
		if skills.size() < 4: fail("Legacy skills missing"); return
		for i in 4:
			if int(skills[i].id) != (job + 1) * 100 + i + 1: fail("Old stable skill ID changed"); return
		if require_fourth and (skills.size() != 5 or int(skills[4].id) != (job + 1) * 100 + 5):
			fail("Missing new defense ability"); return
		if not w.leave_slot(): fail("Legacy profile switch failed"); return
	if require_fourth:
		if not w.create_slot(3, "Мечник", 3) or not w.enter_slot(3): fail("Fourth class creation failed"); return
		var skills: Array = w.combat_state().get("skills", [])
		if skills.size() != 5: fail("Fourth class skills missing"); return
		for i in 5:
			if int(skills[i].id) != 401 + i: fail("Fourth class stable ID mismatch"); return
		var fourth: Dictionary = profile(w)
		if int(fourth.job) != 3 or fourth.items.is_empty(): fail("Fourth class ownership mismatch"); return
		var roundtrip: Dictionary = w.snapshot()
		var v := WorldBridge.new()
		if not v.restore_snapshot(roundtrip) or not v.enter_slot(3) or not same(fourth, profile(v)):
			fail("New class failed roundtrip after old save upgrade"); return
	print("LEGACY QA: real v8 snapshot, three original profiles+item IDs+XP+position+gold, stable skill IDs; fourth requested=", require_fourth)
	quit(0)
