extends SceneTree
# Presentation smoke: the entire current snapshot is the receipt, so the
# first frame after load and a newly visible cast do not require cast_start.
const Warning=preload("res://scripts/combat/boss_warning.gd")
func _initialize()->void:call_deferred("_test")
func _test()->void:
	var w=Warning.new()
	root.add_child(w)
	var visible:Dictionary={"source_id":7,"source_life":1,"skill":1201,"phase":2,
		"pos":Vector2(12,13),"radius_centi":340,"finish_tick":122,"cast_ticks":22,
		"space":0,"name":"Каменный разлом"}
	var wrong_space=visible.duplicate();wrong_space.space=1;wrong_space.source_id=8
	w.present([visible,visible,wrong_space],110,0)
	assert(w.active_count()==1 and w.warnings[0].center==Vector2(384,416))
	assert(is_equal_approx(w.warnings[0].radius,108.8))
	await process_frame
	w.present([visible],121,0)
	assert(w.active_count()==1)
	w.present([visible],122,0)
	assert(w.active_count()==0)
	w.present([visible],110,0)
	w.present([],111,0) # native cast cancel or source leaves physical visibility
	assert(w.active_count()==0)
	w.present([visible],110,0)
	w.clear();assert(w.active_count()==0)
	print("BOSS WARNING PASS: active snapshot only, exact radius, same space, deduplication and cancellation")
	quit()
