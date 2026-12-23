extends RefCounted
# Presentation only: never feeds targeting, stats, loot or simulation.
const TINTS:=[Color("#b7c2c8"),Color("#98e4a0"),Color("#fff9e9"),Color("#ffe079"),Color("#ffac69"),Color("#ff817e")]
const UPPER:=[-6,-2,1,4,7]
static func tier(monster:int,player:int)->int:
	var delta:=monster-player
	for i:int in UPPER.size():
		if delta<=UPPER[i]:return i
	return 5
static func tint(monster:int,player:int)->Color:
	return TINTS[tier(monster,player)]
