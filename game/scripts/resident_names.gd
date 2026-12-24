extends RefCounted
# Exact generated mirror of the immutable authored native database. These
# are data records, not randomly assembled names at load time or per frame.
const CHUNKS:=[
	preload("res://scripts/residents/names_01.gd").LABELS,
	preload("res://scripts/residents/names_02.gd").LABELS,
	preload("res://scripts/residents/names_03.gd").LABELS,
	preload("res://scripts/residents/names_04.gd").LABELS,
	preload("res://scripts/residents/names_05.gd").LABELS
]
static func label(id:int)->String:
	if id==1:return "Герой"
	if id<2 or id>2000:return ""
	var n:=id-2
	return CHUNKS[int(n/400.0)][n%400]
