extends SceneTree
# Presentation geometry test only. Native Battle integration is exercised by
# tests/combat/spatial_battle_test.cpp; this test never pretends to deal damage.
const Telegraph=preload("res://scripts/combat/spatial_telegraph.gd")
func _initialize()->void:
	var v=Telegraph.new()
	root.add_child(v)
	var d:Dictionary={"shape":1,"origin":Vector2(10,10),"aim":Vector2(13,10),"range_centi":600,"radius_centi":150,"slope_bp":0,"start_tick":10,"finish_tick":22,"space":0}
	var poly:PackedVector2Array=v.polygon(d)
	if poly.size()!=48 or not poly[0].is_equal_approx(Vector2(13*32+48,10*32)):quit(1);return
	v.present([d],10,0)
	if v.records.size()!=1 or v.records[0].progress!=0.0:quit(2);return
	var original:PackedVector2Array=v.records[0].polygon.duplicate()
	v.present([d],16,0)
	if v.records[0].polygon!=original or not is_equal_approx(v.records[0].progress,.5):quit(3);return
	v.present([d],22,0)
	if not v.records.is_empty():quit(4);return
	v.present([d],15,1)
	if not v.records.is_empty():quit(5);return
	d.shape=2;d.range_centi=500;d.radius_centi=0;d.slope_bp=10000
	poly=v.polygon(d)
	if poly.size()!=34 or not poly[0].is_equal_approx(Vector2(320,320)):quit(6);return
	d.shape=3;d.radius_centi=100;d.slope_bp=0
	poly=v.polygon(d)
	if poly.size()!=4 or not poly[0].is_equal_approx(Vector2(320,352)) or not poly[1].is_equal_approx(Vector2(480,352)):quit(7);return
	v.queue_free()
	print("Spatial native-state projection: circle/cone/corridor, timing and instance filtering PASS.")
	quit()
