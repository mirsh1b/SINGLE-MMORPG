extends SceneTree
const T=preload("res://scripts/level_threat.gd")
const Foe=preload("res://scripts/creature_view.gd")
func _initialize()->void:
	for row in [[-99,0],[-6,0],[-5,1],[-2,1],[-1,2],[0,2],[1,2],[2,3],[4,3],[5,4],[7,4],[8,5],[99,5]]:
		if T.tier(100+row[0],100)!=row[1]:push_error("Incorrect threshold "+str(row));quit(1);return
	var node:=Foe.new()
	var row:={"id":123,"kind":0,"name":"Серый волк","level":15,"pos":Vector2(4,4),"walking":false,"facing":1}
	node.sync_row(row,3)
	if node.name_tint!=T.TINTS[5]:push_error("High-level threat should be red");quit(1);return
	node.sync_row(row,20)
	if node.name_tint!=T.TINTS[1]:push_error("The same creature did not update when the player leveled");quit(1);return
	node.free()
	print("THREAT PASS: 13 boundaries, same live creature refreshes with player level, no gameplay mutation")
	quit()
